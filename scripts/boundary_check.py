#!/usr/bin/env python3
"""Provera granica slojeva (CI posao boundary-check).

Odbija #include i target_link_libraries koji prelaze granicu Clean arhitekture
ili granicu vlasnistva A (core/, platform/) <-> B (protocol/, transport/,
server/, apps/). Pravila: CLAUDE.md §2 i §4.

Upotreba: python3 scripts/boundary_check.py [koren_repoa]
Izlaz: 0 = sve u redu, 1 = pronadjen prekrsaj.
"""

from __future__ import annotations

import re
import sys
from pathlib import Path

# Za svaki sloj: od kojih slojeva sme da zavisi (ukljucujuci sebe).
ALLOWED: dict[str, set[str]] = {
    "contract": {"contract"},
    "domain": {"contract", "domain"},
    "application": {"contract", "domain", "application"},
    "structures": {"contract", "domain", "structures"},
    "core_tests": {"contract", "domain", "application", "structures", "core", "core_tests"},
    "platform": {"contract", "domain", "platform"},
    # platform/tests koristi ILock contract test iz core/tests/support (oba su deo A) i sa
    # pravim CriticalSectionLock-om pokrece BrokerService nad pravim strukturama.
    "platform_tests": {"contract", "domain", "application", "structures", "platform",
                       "core_tests", "platform_tests"},
    "protocol": {"contract", "protocol"},
    "transport": {"contract", "protocol", "transport"},
    "server": {"contract", "protocol", "server"},
    "apps": {"contract", "protocol", "transport", "server", "apps"},
}

# Imena koja pripadaju sloju pod drugim imenom (include pmq/<ime>/, cilj pmq_<ime>).
ALIASES = {"core_testing": "core_tests"}

CORE_FAMILY = {"domain", "application", "structures", "core_tests"}

# Composition root (I1) sme da spoji core/ i platform/ sa ostatkom.
WHITELIST = {"apps/broker/main.cpp", "apps/broker/CMakeLists.txt"}

TOP_LEVEL = {"contract", "platform", "protocol", "transport", "server", "apps"}
CORE_SUB = {"domain": "domain", "application": "application",
            "structures": "structures", "tests": "core_tests"}

SOURCE_SUFFIXES = {".h", ".hpp", ".cpp", ".cc", ".cxx", ".ipp"}
SKIP_DIRS = {".git", "build", "out", "_deps", ".vs", ".cache", "docs"}

INCLUDE_RE = re.compile(r'^\s*#\s*include\s*[<"]([^>"]+)[>"]')
PMQ_INCLUDE_RE = re.compile(r"(?:^|/)pmq/([a-z_]+)/")
LINK_BLOCK_RE = re.compile(r"\b(target_link_libraries|pmq_add_gtest)\s*\(([^)]*)\)", re.S)
PMQ_TARGET_RE = re.compile(r"\bpmq(?:_|::)([a-z_]+)\b")


def layer_of_path(parts: tuple[str, ...]) -> str | None:
    """Sloj kome pripada fajl, po prvim segmentima putanje."""
    if not parts:
        return None
    if parts[0] == "core":
        return CORE_SUB.get(parts[1]) if len(parts) > 1 else "core"
    if parts[0] == "platform" and len(parts) > 1 and parts[1] == "tests":
        return "platform_tests"
    return parts[0] if parts[0] in TOP_LEVEL else None


def layer_of_include(include: str) -> str | None:
    """Sloj na koji include pokazuje (pmq/<sloj>/ ili segment putanje)."""
    match = PMQ_INCLUDE_RE.search(include)
    if match:
        name = ALIASES.get(match.group(1), match.group(1))
        if name in ALLOWED:
            return name
    dirs = [p for p in include.replace("\\", "/").split("/")[:-1] if p not in ("", ".", "..")]
    for i, segment in enumerate(dirs):
        if segment == "core":
            nxt = dirs[i + 1] if i + 1 < len(dirs) else ""
            return CORE_SUB.get(nxt, "core")
        if segment in TOP_LEVEL:
            return segment
    return None


def is_allowed(source: str, target: str) -> bool:
    if target == "core":
        return source in CORE_FAMILY
    return target in ALLOWED.get(source, set())


def check_includes(path: Path, rel: str, layer: str) -> list[str]:
    errors = []
    text = path.read_text(encoding="utf-8", errors="replace")
    for lineno, line in enumerate(text.splitlines(), start=1):
        match = INCLUDE_RE.match(line)
        if not match:
            continue
        target = layer_of_include(match.group(1))
        if target and not is_allowed(layer, target):
            errors.append(f"{rel}:{lineno}: {layer} ne sme zavisiti od {target}"
                          f' (#include "{match.group(1)}")')
    return errors


def check_links(path: Path, rel: str, layer: str) -> list[str]:
    errors = []
    text = path.read_text(encoding="utf-8", errors="replace")
    for block in LINK_BLOCK_RE.finditer(text):
        for target_match in PMQ_TARGET_RE.finditer(block.group(2)):
            target = ALIASES.get(target_match.group(1), target_match.group(1))
            if target not in ALLOWED or is_allowed(layer, target):
                continue
            lineno = text.count("\n", 0, block.start(2) + target_match.start()) + 1
            errors.append(f"{rel}:{lineno}: {layer} ne sme linkovati pmq_{target}")
    return errors


def walk(root: Path):
    for path in sorted(root.rglob("*")):
        rel_parts = path.relative_to(root).parts
        if any(part in SKIP_DIRS or part.startswith("build") for part in rel_parts[:-1]):
            continue
        if path.is_file():
            yield path, rel_parts


def main() -> int:
    root = Path(sys.argv[1] if len(sys.argv) > 1 else ".").resolve()
    errors: list[str] = []
    checked = 0
    for path, rel_parts in walk(root):
        rel = "/".join(rel_parts)
        layer = layer_of_path(rel_parts)
        if layer is None or layer == "core" or rel in WHITELIST:
            continue
        if path.suffix in SOURCE_SUFFIXES:
            errors += check_includes(path, rel, layer)
            checked += 1
        elif path.name == "CMakeLists.txt":
            errors += check_links(path, rel, layer)
            checked += 1

    for error in errors:
        print(error)
    if errors:
        print(f"boundary-check: {len(errors)} prekrsaj(a)")
        return 1
    print(f"boundary-check: OK ({checked} fajlova)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
