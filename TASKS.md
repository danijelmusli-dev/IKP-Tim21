# TASKS.md — PMQ 2.c

Zajednički tracker za Inženjera A i Inženjera B. Izvor: [docs/02-plan-implementacije.pdf](docs/02-plan-implementacije.pdf). Pravila i arhitektura: [CLAUDE.md](CLAUDE.md).

**Uloge:** **A — Core** = Danijel ([danijelmusli-dev](https://github.com/danijelmusli-dev)) · **B — Edge** = Kristijan ([Kikiriki007](https://github.com/Kikiriki007))

**Status:** `[ ]` nije početo · `[~]` u toku (PR otvoren) · `[x]` spojeno u `main`

**Pravila:**
- PR se otvara tek kad su mu zavisnosti spojene (B sme raditi uz `FakeBrokerService` / `InMemoryStubService`, A uz contract testove).
- Kad otvoriš PR: promeni `[ ]` u `[~]` i upiši link. Kad se spoji: `[x]` + čekiraj podzadatke i „Gotovo kada“.
- Definition of Done za svaki PR: jedna logička celina · testovi u istom PR-u · CI zelen bez upozorenja (`/W4 /WX`) · bez izmena van svojih direktorijuma (osim `contract-change`) · recenzija drugog inženjera · ovaj fajl ažuriran.
- Bez Claude attributiona u commitovima i PR-ovima (vidi [CLAUDE.md §0](CLAUDE.md)).

---

## Pregled

| Faza | A (Core) — Danijel | B (Edge) — Kristijan | Uslov za sledeću fazu |
|---|---|---|---|
| 0 – Temelj | PR-00a skelet + CI | PR-00b ugovor | Oba spojena; CI zelen na praznom projektu |
| 1 – Osnove | A1 domen | B1 protokol | — |
| 2 – Strukture / I/O | A2 lock, niti, sat, id · A3 sortirani red | B2 socket + FrameIO | — |
| 3 – Logika | A4 in-flight mapa · A5 use-case-ovi + `BrokerService` | B3 dispatcher + handleri | A5 i B3 spojeni |
| 4 – Rubovi | A6 konkurentnost + curenje · A7 redelivery | B4 TCP server + ThreadPool + prekid veze · B5 klijenti | A7 i B4 spojeni |
| 5 – Integracija | I1 composition root + E2E | B6 StressTest · I2 gašenje + README | Svi scenariji za odbranu zeleni (uklj. timeout i prekid veze) |

Redosled spajanja (iz plana): `00a, 00b, A1, B1, A2, A3, B2, A4, B3, A5, B4, A6, A7, B5, I1, B6, I2` — stvarna blokada je samo kolona „Zavisi od“.

| PR | Vlasnik | Zavisi od | Status |
|---|---|---|---|
| PR-00a | A | — | [~] [#2](https://github.com/danijelmusli-dev/IKP-Tim21/pull/2) |
| PR-00b | B | 00a | [ ] |
| A1 | A | 00b | [~] [#3](https://github.com/danijelmusli-dev/IKP-Tim21/pull/3) (draft, stacked) |
| B1 | B | 00b | [ ] |
| A2 | A | A1 | [~] [#4](https://github.com/danijelmusli-dev/IKP-Tim21/pull/4) (draft, stacked) |
| A3 | A | A2 | [~] [#5](https://github.com/danijelmusli-dev/IKP-Tim21/pull/5) (draft, stacked) |
| B2 | B | B1 | [ ] |
| A4 | A | A2 | [~] [#6](https://github.com/danijelmusli-dev/IKP-Tim21/pull/6) (draft, stacked) |
| B3 | B | B2 | [ ] |
| A5 | A | A3, A4 | [~] [#7](https://github.com/danijelmusli-dev/IKP-Tim21/pull/7) (draft, stacked) |
| B4 | B | B3 | [ ] |
| A6 | A | A5 | [~] [#8](https://github.com/danijelmusli-dev/IKP-Tim21/pull/8) (draft, stacked) |
| A7 | A | A5 | [ ] |
| B5 | B | B4 | [ ] |
| I1 | A | A6, A7, B4 | [ ] |
| B6 | B | I1, B5 | [ ] |
| I2 | B | I1 | [ ] |

---

## Faza 0 — Temelj

### [~] PR-00a — CMake skelet + CI
- **Vlasnik:** A · **Recenzent:** B · **Zavisi od:** — · **Grana:** `a/00a-skeleton-ci` · **PR:** [#2](https://github.com/danijelmusli-dev/IKP-Tim21/pull/2)
- [ ] CMake skelet: svi ciljevi kao prazne biblioteke (`pmq_contract`, `pmq_domain`, `pmq_application`, `pmq_structures`, `pmq_platform`, `pmq_protocol`, `pmq_transport`, `pmq_server`) + prazni `apps/` izvršni fajlovi
- [ ] GoogleTest (FetchContent) + CTest
- [ ] `.clang-format`, `.clang-tidy`
- [ ] `.github/CODEOWNERS` po [CLAUDE.md §2](CLAUDE.md) (`danijelmusli-dev` = A, `Kikiriki007` = B)
- [ ] CI poslovi (GitHub Actions) `format` i `build-linux` (`build-linux` je osnova za `core-tests` / `protocol-tests`)
- [ ] CI posao `boundary-check` (skripta za `#include` i `target_link_libraries`; **izuzetak:** `apps/broker/main.cpp` sme uključiti `core/` i `platform/` — vidi [CLAUDE.md §2](CLAUDE.md))
- [ ] CI posao `windows-build` (MSVC `/W4 /WX`)
- [ ] Path filteri: `core/`/`platform/` → poslovi A, `protocol/`/`transport/`/`server/`/`apps/` → poslovi B, `contract/` → svi
- [ ] `.gitignore` (build/, out/, .vs/)
- **Gotovo kada:**
  - [ ] Prazan projekat se gradi na Linux i Windows

### [ ] PR-00b — Ugovor `contract/`
- **Vlasnik:** B · **Recenzent:** A · **Zavisi od:** 00a · **Grana:** `b/00b-contract` · **Oznaka:** `contract-change`
- [ ] `contract/include/pmq/contract/broker_service.hpp` tačno po [CLAUDE.md §6](CLAUDE.md) (sa `ConsumerId` i `releaseConsumer`)
- [ ] `contract/testing/FakeBrokerService` (programabilni odgovori za testove B)
- [ ] `InMemoryStubService` (za ručno pokretanje Brokera pre integracije)
- **Gotovo kada:**
  - [ ] Kompajlira se
  - [ ] A i B odobrili → ugovor zamrznut

---

## Faza 1 — Osnove

### [~] A1 — Domen
- **Vlasnik:** A · **Recenzent:** B · **Zavisi od:** 00b · **Grana:** `a/a1-domain`
- [ ] `Message` entitet: RAII payload, `id`, `priority`, `seq`, `sentAt`, `deliveredAt`, `consumer`, stanje `READY`/`IN_FLIGHT`
- [ ] `PriorityPolicy::parse(uint8_t)`: 0..2 → prioritet, 255 → Low, ostalo → `InvalidPriority`
- [ ] `OrderingKey` (prioritet ↓, `sentAt` ↑, `seq` ↑)
- [ ] Portovi: `IMessageQueue`, `IInFlightStore`, `IClock`, `IIdGenerator`, `ILock`
- [ ] CI posao `core-tests` (ubuntu, GCC; ASan/UBSan se uključuje najkasnije u A6)
- **Gotovo kada:**
  - [ ] Test: 255 → Low
  - [ ] Test: 7 → InvalidPriority
  - [ ] Test: poredak ključeva (prioritet, pa vreme, pa seq)

### [ ] B1 — Protokol
- **Vlasnik:** B · **Recenzent:** A · **Zavisi od:** 00b · **Grana:** `b/b1-protocol`
- [ ] `PacketHeader` (`#pragma pack(1)`, `static_assert(sizeof == 12)`)
- [ ] `MsgType`, `Reason` enum-i (vrednosti iz specifikacije)
- [ ] `WireCodec` (encode/decode, `htonl`/`ntohl`), `StatusBody`
- [ ] `WireMapper` wire ↔ contract
- [ ] CI posao `protocol-tests` (ubuntu, GCC)
- **Gotovo kada:**
  - [ ] Round-trip testovi za sve tipove poruka
  - [ ] Bajtovi zaglavlja u network byte order-u (test na nivou bajtova)

---

## Faza 2 — Strukture / I/O

### [~] A2 — Lock, niti, sat, id
- **Vlasnik:** A · **Recenzent:** B · **Zavisi od:** A1 · **Grana:** `a/a2-platform-sync`
- [ ] `CriticalSectionLock : ILock` (RAII nad `CRITICAL_SECTION`, `DeleteCriticalSection` u destruktoru)
- [ ] `ScopedLock` (RAII guard nad `ILock`)
- [ ] `Win32Thread` (`CreateThread` + `WaitForSingleObject` + `CloseHandle`)
- [ ] `TickClock : IClock` (`GetTickCount64`)
- [ ] `AtomicIdGenerator : IIdGenerator`
- [ ] Test dvojnik `StdMutexLock` (u `tests/`)
- [ ] CI posao `windows-tests` (`ctest` Debug posle `windows-build`; `ILock` contract test za `CriticalSectionLock`)
- **Gotovo kada:**
  - [ ] Zajednički `ILock` contract test prolazi za `StdMutexLock` (Linux) i `CriticalSectionLock` (Windows)

### [~] A3 — `SortedListQueue`
- **Vlasnik:** A · **Recenzent:** B · **Zavisi od:** A2 · **Grana:** `a/a3-sorted-list-queue`
- [ ] Sortiran upis u `unique_ptr` povezanu listu (bez `std::priority_queue`)
- [ ] `pop()` glave O(1)
- [ ] `count[3]` po prioritetu
- [ ] `ILock` injektovan kroz konstruktor
- **Gotovo kada:**
  - [ ] LOW, HIGH, MEDIUM → `pop` daje HIGH, MEDIUM, LOW
  - [ ] Dva HIGH → prvi izlazi onaj sa manjim `seq`

### [ ] B2 — Socket + FrameIO
- **Vlasnik:** B · **Recenzent:** A · **Zavisi od:** B1 · **Grana:** `b/b2-socket-frameio`
- [ ] `ISocket` port
- [ ] `FakeSocket` (deli bajtove na proizvoljne delove)
- [ ] `FrameIO::sendAll` / `recvAll` u petlji
- [ ] `readFrame()` sa limitom `payload_len`
- **Gotovo kada:**
  - [ ] Parcijalni `recv` od 1 bajta i dalje sklapa ceo okvir
  - [ ] Zaglavlje u 3 dela → ispravno parsirano
  - [ ] Prevelik `payload_len` → odbijen

---

## Faza 3 — Logika

### [~] A4 — `ChainedInFlightMap`
- **Vlasnik:** A · **Recenzent:** B · **Zavisi od:** A2 · **Grana:** `a/a4-inflight-map`
- [ ] 101 bucket, indeks `id % 101`, chaining (bez `std::unordered_map`)
- [ ] `put`, `take(id)`, `takeExpired(now, timeout)`, `takeByConsumer(id)`, `count()`
- [ ] `ILock` injektovan kroz konstruktor
- **Gotovo kada:**
  - [ ] Kolizije u istom bucketu rade ispravno
  - [ ] `take` nepostojećeg id-a vraća prazno
  - [ ] `takeExpired` vraća samo istekle

### [ ] B3 — Dispatcher + handleri
- **Vlasnik:** B · **Recenzent:** A · **Zavisi od:** B2 · **Grana:** `b/b3-dispatcher`
- [ ] `IRequestHandler`
- [ ] `RequestDispatcher` (registar `MsgType → IRequestHandler`, bez `switch`)
- [ ] `SendHandler`, `ReceiveHandler`, `AckHandler`, `StatusHandler` (pozivaju `IBrokerService`, pakuju odgovor)
- **Gotovo kada:**
  - [ ] Testovi sa `FakeBrokerService` za sve 4 akcije
  - [ ] Nepoznat `type` → `MSG_ERROR` / `R_BAD_TYPE`

### [~] A5 — Use-case-ovi + `BrokerService`
- **Vlasnik:** A · **Recenzent:** B · **Zavisi od:** A3, A4 · **Grana:** `a/a5-use-cases`
- [ ] `SendMessage` (validacija preko `PriorityPolicy`, prazan payload → `EmptyPayload`, dodela `id`/`seq`/`sentAt`)
- [ ] `ReceiveMessage` (pop → otključaj → `put` sa `consumer` i `deliveredAt`; prazan → `QueueEmpty`)
- [ ] `AckMessage` (`take` iz in-flight; nepoznat → `UnknownId`)
- [ ] `GetQueueStatus` (READY po prioritetu + in-flight)
- [ ] Fasada `BrokerService : IBrokerService`
- **Gotovo kada:**
  - [ ] Svih 8 poslovnih scenarija bez redelivery-ja prolazi kroz `IBrokerService` bez mreže (bez prioriteta, nevalidan, prazan payload, redosled, FIFO u prioritetu, brisanje tek posle ACK, pogrešan ACK, prazan red)

---

## Faza 4 — Rubovi

### [ ] B4 — TCP server + ThreadPool + prekid veze
- **Vlasnik:** B · **Recenzent:** A · **Zavisi od:** B3 · **Grana:** `b/b4-tcp-server`
- [ ] `WsaSession` (RAII `WSAStartup`/`WSACleanup`)
- [ ] `WinSockSocket : ISocket`
- [ ] `TcpServer` (bind/listen/accept na `:5000`)
- [ ] `ClientSession` po konekciji sa dodeljenim `ConsumerId`
- [ ] `ThreadPool` za sesije
- [ ] Poziv `releaseConsumer()` pri prekidu (`recv` == 0 ili `SOCKET_ERROR`)
- [ ] `apps/broker` sa `InMemoryStubService`
- **Gotovo kada:**
  - [ ] Broker prima konekciju i odgovara stub vrednostima
  - [ ] Zatvaranje klijenta poziva `releaseConsumer` (provereno na stubu)

### [~] A6 — Konkurentnost + curenje memorije
- **Vlasnik:** A · **Recenzent:** B · **Zavisi od:** A5 · **Grana:** `a/a6-concurrency`
- [ ] Konkurentni testovi u procesu (10 pisaca + 5 čitača)
- [ ] ASan/UBSan na Linuxu (CI `core-tests`)
- [ ] `_CrtDumpMemoryLeaks()` u Windows Debug testu
- **Gotovo kada:**
  - [ ] Nijedna poruka izgubljena ni duplirana
  - [ ] 0 curenja

### [ ] A7 — Redelivery
- **Vlasnik:** A · **Recenzent:** B · **Zavisi od:** A5 · **Grana:** `a/a7-redelivery`
- [ ] Use-case `RequeueExpired` (`takeExpired` → otključaj → `insert`)
- [ ] Use-case `ReleaseConsumer` (`takeByConsumer` → otključaj → `insert`)
- [ ] Nit `ExpiryMonitor` (`CreateThread`, period 1 s, event za gašenje)
- [ ] Timeout kao parametar (default 30 s)
- [ ] Vraćanje čuva `seq` i `sentAt`
- **Gotovo kada:**
  - [ ] Sa lažnim satom: posle timeout-a poruka je ponovo READY na istom mestu
  - [ ] Zakasneli ACK → `UnknownId`, poruka ostaje READY
  - [ ] Trka ACK/timeout bez duplikata

### [ ] B5 — Klijenti
- **Vlasnik:** B · **Recenzent:** A · **Zavisi od:** B4 · **Grana:** `b/b5-clients`
- [ ] `BrokerClient` biblioteka (Admin vidi samo `status()`)
- [ ] CLI `producer` (unos prioriteta — opciono — i teksta → SEND)
- [ ] CLI `consumer` (RECEIVE → ispis → ACK; opcija `--no-ack` za demonstraciju timeout-a)
- [ ] CLI `admin` (QUEUE_STATUS na zahtev)
- **Gotovo kada:**
  - [ ] Ručni test sa stub Brokerom

---

## Faza 5 — Integracija

### [ ] I1 — Composition root + E2E
- **Vlasnik:** A · **Recenzent:** B · **Zavisi od:** A6, A7, B4 · **Grana:** `a/i1-integration`
- [ ] `apps/broker/main.cpp` spaja pravi `BrokerService` i `ExpiryMonitor` (umesto stuba) — dozvoljeno po izuzetku za composition root ([CLAUDE.md §2](CLAUDE.md))
- [ ] CLI parametar `--timeout`
- [ ] E2E testovi preko TCP-a za sve scenarije iz matrice
- [ ] CI posao `e2e` (Windows, timeout 2 s)
- **Gotovo kada:**
  - [ ] Svi scenariji iz matrice odbrane zeleni na Windows CI

### [ ] B6 — StressTest
- **Vlasnik:** B · **Recenzent:** A · **Zavisi od:** I1, B5 · **Grana:** `b/b6-stress`
- [ ] `apps/stress`: N producera + M consumera
- [ ] Deo consumera namerno puca usred obrade
- [ ] Provera po `msg_id`: nema gubitka ni duplikata
- [ ] Noćni CI posao sa 100 000 poruka
- **Gotovo kada:**
  - [ ] 10 + 5 klijenata, 10 000 poruka, 0 izgubljenih, svaka ACK-ovana tačno jednom

### [ ] I2 — Gašenje + README
- **Vlasnik:** B · **Recenzent:** A · **Zavisi od:** I1 · **Grana:** `b/i2-shutdown-readme`
- [ ] Ctrl+C → zaustavi `ExpiryMonitor`, zatvori listener, sačekaj sesije
- [ ] `DeleteCriticalSection`, `closesocket`, `WSACleanup`
- [ ] README sa uputstvom za odbranu (build, pokretanje, demonstracija scenarija)
- **Gotovo kada:**
  - [ ] Nema curenja posle gašenja

---

## Matrica scenarija za odbranu

| # | Scenario | Očekivano | Unit (PR) | E2E (PR) | Zeleno |
|---|---|---|---|---|---|
| 1 | Bez prioriteta | `priority = 255` → OK, upisan kao LOW | A1, A5 | I1 | [ ] |
| 2 | Nevalidan prioritet | `priority = 7` → `MSG_REJECTED` / `R_INVALID_PRIORITY` | A1, A5 | I1 | [ ] |
| 3 | Prazan payload | `payload_len = 0` → `MSG_REJECTED` / `R_EMPTY_PAYLOAD` | A5 | I1 | [ ] |
| 4 | Redosled | LOW, HIGH, MEDIUM → RECEIVE vraća HIGH, MEDIUM, LOW | A3 | I1 | [ ] |
| 5 | FIFO u prioritetu | dva HIGH → prvi stiže onaj sa manjim `seq` | A3 | I1 | [ ] |
| 6 | Brisanje tek posle ACK | RECEIVE bez ACK → `in_flight = 1` | A5 | I1 | [ ] |
| 7 | Pogrešan ACK | nepostojeći `msg_id` → `MSG_ERROR` / `R_UNKNOWN_ID`, red netaknut | A4, A5 | I1 | [ ] |
| 8 | Prazan red | RECEIVE → `MSG_EMPTY` | A5 | I1 | [ ] |
| 9 | Timeout bez ACK | posle timeout-a `in_flight` −1, READY +1; sledeći RECEIVE dobija istu poruku | A7 | I1 | [ ] |
| 10 | Prekid veze Consumera | Consumer zatvoren posle RECEIVE → poruka odmah ponovo READY | A7, B4 | I1 | [ ] |
| 11 | Zakasneli ACK | ACK posle vraćanja u red → `R_UNKNOWN_ID`, poruka ostaje READY | A7 | I1 | [ ] |
| 12 | Nepoznat type | → `MSG_ERROR` / `R_BAD_TYPE` | B3 | I1 | [ ] |
| 13 | Parcijalni TCP tok | zaglavlje stigne u 3 dela → ispravno parsirano | B2 | — | [ ] |
| 14 | Konkurentnost | 10 producera + 5 consumera (deo puca), nijedna poruka izgubljena ni duplirana | A6 | B6 | [ ] |
| 15 | Memorija | 0 curenja posle ACK-a i posle gašenja | A6 | I2 | [ ] |

---

## Rizici (referenca)

| Rizik | Odgovor |
|---|---|
| Ugovor se menja usred faze 3 | Zamrznut posle PR-00b; izmena samo kroz `contract-change` PR koji piše onaj ko traži, uz ažuriran `FakeBrokerService` |
| Deadlock reda i in-flight mape | Pravilo „nikad dva lock-a“ za RECEIVE, ACK i requeue; proverava se u A6 i B6 |
| Trka ACK-a i timeout-a | Oba uzimaju iz in-flight mape pod istim lockom; poseban test u A7 |
| Spori/nestabilni timeout testovi | Lažni `IClock`; pravih 30 s samo na odbrani |
| Spor Windows CI (~5–8 min) | Linux poslovi pokrivaju jezgro i protokol; Windows i e2e paralelno i samo kad su relevantni |
| Jedan inženjer kasni | B radi sa `InMemoryStubService`, A kroz `IBrokerService` testove; niko ne blokira do faze 5 |
