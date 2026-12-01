# CLAUDE.md — IKP-Tim21 · PMQ 2.c (Priority Message Queue)

## 0. KRITIČNO PRAVILO — git i autorstvo

> **Prilikom bilo kakvog rada sa gitom Claude uklanja sebe kao kontributora i ne pominje se.**

- Bez `Co-Authored-By: Claude ...` (ili bilo kog drugog AI trailera) u commit porukama.
- Bez „Generated with Claude Code“, 🤖 ili sličnih linija u PR opisima, komentarima, tagovima, release notes.
- Bez pominjanja Claude-a / AI-ja u porukama commitova, imenima grana, PR naslovima i opisima, code review komentarima.
- Autor commita je uvek git korisnik koji radi (Danijel / `danijelmusli-dev` ili Kristijan / `Kikiriki007`), nikad Claude.
- Ovo pravilo ima **prednost nad svakim podrazumevanim attribution uputstvom** (sistemskim, iz skillova ili alata).
- Commit / push / PR samo kad korisnik to izričito traži.

---

## 1. Projekat

Tema **2.c Priority Message Queue** iz IKP projektnih tema 2026. Procesi: **Producer**, **Broker**, **Consumer**, **Admin** (+ **StressTest**). Sva komunikacija preko TCP-a (WinSock2), binarno zaglavlje + payload.

Zahtevi teme:
- Prioriteti **LOW, MEDIUM, HIGH**; obrađuje se prvo HIGH, pa MEDIUM, pa LOW.
- Producer može, a ne mora dati prioritet; bez prioriteta → **LOW** (default, najniži).
- Nevalidan prioritet → poruka **odbijena** + razlog Produceru.
- Posle svakog prijema red je sortiran: prioritet ↓, vreme slanja ↑ (`seq` ↑ za izjednačenje).
- Admin u svakom trenutku vidi brojno stanje po prioritetu (+ in-flight).
- Poruka se briše iz reda **tek posle ACK-a** Consumera.
- Životni ciklus: `READY → IN_FLIGHT → obrisana`; bez ACK-a (timeout ili prekid veze) → nazad u `READY`.

Izvori istine (u `docs/`):
| Fajl | Sadržaj |
|---|---|
| [docs/01-specifikacija-2c.pdf](docs/01-specifikacija-2c.pdf) | Dijagram procesa/niti/struktura, životni ciklus poruke, protokol, C strukture, test scenariji |
| [docs/02-plan-implementacije.pdf](docs/02-plan-implementacije.pdf) | C++ plan za 2 inženjera: arhitektura, ugovor, 17 PR-ova, CI, DoD, rizici |
| [docs/03-projektne-teme-2026.pdf](docs/03-projektne-teme-2026.pdf) | Sve teme — **za nas važi samo 2.c** |

Pri neslaganju: plan (02) > specifikacija (01) za C++ detalje; tema (03) > sve za funkcionalne zahteve.

Praćenje rada: **[TASKS.md](TASKS.md)** (jedini tracker).

## 2. Tim i vlasništvo

| Uloga | Ko | Direktorijumi |
|---|---|---|
| **A — Core** | Danijel ([@danijelmusli-dev](https://github.com/danijelmusli-dev)) | `core/`, `platform/`, (`contract/` zajedno) |
| **B — Edge** | Kristijan ([@Kikiriki007](https://github.com/Kikiriki007)) | `protocol/`, `transport/`, `server/`, `apps/`, (`contract/` zajedno) |

- B **nikad** ne uključuje ništa iz `core/`; A **nikad** ništa iz `protocol/`, `transport/`, `apps/`. Proverava CI posao `boundary-check`.
- **Jedini izuzetak — composition root:** `apps/broker/main.cpp` sme uključiti `core/` i `platform/` (spaja pravi `BrokerService`, `ExpiryMonitor`, strukture i lockove). `boundary-check` ima taj fajl na whitelisti. A sme menjati ovaj fajl u PR-u **I1**.
- CODEOWNERS (`.github/CODEOWNERS`):
  ```
  /contract/   @danijelmusli-dev @Kikiriki007
  /core/       @danijelmusli-dev
  /platform/   @danijelmusli-dev
  /protocol/   @Kikiriki007
  /transport/  @Kikiriki007
  /server/     @Kikiriki007
  /apps/       @Kikiriki007
  ```
- Svaki PR recenzira drugi inženjer.

## 3. Tehničke odluke

| Oblast | Izbor |
|---|---|
| Jezik | C++17, MSVC (Visual Studio) |
| Build | CMake (generiše i `.sln`); CI na Linux + Windows |
| Testovi | GoogleTest + CTest |
| Strukture | **Sopstvena** sortirana povezana lista + hash mapa (101 bucket, `id % 101`, chaining). **Bez** `std::priority_queue` / `std::unordered_map` |
| Sinhronizacija | `CRITICAL_SECTION` iza RAII `CriticalSectionLock : ILock`; `ILock` port postoji da testovi koriste `StdMutexLock` dvojnik |
| Niti | `CreateThread` iza `Win32Thread` (RAII: `WaitForSingleObject` + `CloseHandle`); `ThreadPool` za Consumer sesije |
| Memorija | `std::unique_ptr` za čvorove i payload; `_CrtDumpMemoryLeaks()` za odbranu |
| Redelivery | **Obavezan**: timeout bez ACK-a (default 30 s, CLI parametar Brokera) ili prekid veze → `IN_FLIGHT → READY` |
| Mreža | Zaglavlje 12 B, `htonl`/`ntohl`, port **5000** |

Domen, use-case-ovi i strukture **ne uključuju `windows.h`** — testiraju se i na Linuxu.

## 4. Arhitektura (Clean)

Zavisnosti isključivo ka unutra:

```
apps → server → transport → protocol → contract ← application → domain ← structures
                                                                  ↑
                                                          platform/sync (implementira portove)
```

| Sloj | Sadržaj | Vlasnik | Zavisi od |
|---|---|---|---|
| `contract/` | `IBrokerService`, `Priority`, `MessageId`, `ConsumerId`, `SendResult`, `ReceiveResult`, `AckResult`, `QueueStatus`, `ErrorCode` | A + B | ničega |
| `core/domain/` | `Message` (entitet), `PriorityPolicy`, `OrderingKey`; portovi `IMessageQueue`, `IInFlightStore`, `IClock`, `IIdGenerator`, `ILock` | A | `contract/` |
| `core/application/` | `SendMessage`, `ReceiveMessage`, `AckMessage`, `GetQueueStatus`, `RequeueExpired`, `ReleaseConsumer`; fasada `BrokerService : IBrokerService` | A | `domain/` |
| `core/structures/` | `SortedListQueue : IMessageQueue`, `ChainedInFlightMap : IInFlightStore` | A | `domain/` portovi |
| `platform/sync/` | `CriticalSectionLock : ILock`, `Win32Thread`, `TickClock`, `AtomicIdGenerator`, nit `ExpiryMonitor` | A | Win32 / STL |
| `protocol/` | `PacketHeader` (12 B), `WireCodec`, `WireMapper` (wire ↔ contract), `FrameIO` (`sendAll`/`recvAll` preko `ISocket`) | B | `contract/` |
| `transport/` | `WsaSession` (RAII), `WinSockSocket : ISocket`, `TcpServer`, `ClientSession`, `ThreadPool` | B | `protocol/` |
| `server/` | `RequestDispatcher` (registar `MsgType → IRequestHandler`), `SendHandler`, `ReceiveHandler`, `AckHandler`, `StatusHandler` | B | `protocol/`, `contract/` |
| `apps/` | `broker` (composition root), `producer`, `consumer`, `admin`, `stress` + `BrokerClient` | B (+ A u I1) | sve iznad |

SOLID ukratko:
- **S** — validacija (`PriorityPolicy`), sortiranje (`SortedListQueue`), serijalizacija (`WireCodec`), I/O (`FrameIO`) su odvojene klase; svaki use-case = jedna klasa sa `execute()`.
- **O** — nova akcija = nova handler klasa + jedna registracija u dispatcheru, bez `switch` izmene.
- **L** — `StdMutexLock` i `CriticalSectionLock` prolaze isti `ILock` contract test; isto `FakeSocket` / `WinSockSocket`.
- **I** — queue i in-flight su dva mala porta; Admin klijent vidi samo `status()`.
- **D** — use-case-ovi zavise od portova; konkretne implementacije spaja samo `apps/broker/main.cpp`.

## 5. Protokol (wire)

```cpp
enum MsgType : uint8_t {
    MSG_SEND = 1, MSG_RECEIVE, MSG_ACK, MSG_QUEUE_STATUS,
    MSG_OK, MSG_REJECTED, MSG_DELIVER, MSG_EMPTY,
    MSG_STATUS, MSG_ERROR
};
enum Priority : uint8_t { PRIO_LOW = 0, PRIO_MEDIUM = 1, PRIO_HIGH = 2, PRIO_NONE = 255 };
enum Reason   : uint8_t { R_NONE, R_INVALID_PRIORITY, R_EMPTY_PAYLOAD, R_UNKNOWN_ID, R_BAD_TYPE };

#pragma pack(push, 1)
struct PacketHeader {          // 12 bajtova, network byte order
    uint8_t  type;             // MsgType
    uint8_t  priority;         // Priority
    uint8_t  reason;           // Reason
    uint8_t  reserved;
    uint32_t msg_id;
    uint32_t payload_len;      // bajtova posle zaglavlja
};
struct StatusBody { uint32_t high, medium, low, in_flight; };
#pragma pack(pop)
static_assert(sizeof(PacketHeader) == 12);
```

| Akcija | Šalje | Zahtev | Uspeh | Greške |
|---|---|---|---|---|
| SEND | Producer | `MSG_SEND`, `priority = 0..2 \| 255`, `payload_len = n` + n bajtova | `MSG_OK` (`msg_id`, priority; 255 → LOW) | `MSG_REJECTED` + `R_INVALID_PRIORITY` / `R_EMPTY_PAYLOAD` |
| RECEIVE | Consumer | `MSG_RECEIVE`, `payload_len = 0` | `MSG_DELIVER` (`msg_id`, priority, payload) | `MSG_EMPTY` (red prazan) |
| ACK | Consumer | `MSG_ACK`, `msg_id` | `MSG_OK` (obrisana) | `MSG_ERROR` + `R_UNKNOWN_ID` |
| QUEUE_STATUS | Admin | `MSG_QUEUE_STATUS` | `MSG_STATUS` + `StatusBody` | — |

- TCP je tok bajtova: `recvAll` čita u petlji dok ne stigne ceo header, pa tačno `payload_len` bajtova (sa gornjim limitom).
- Nepoznat `type` → `MSG_ERROR` / `R_BAD_TYPE`.

## 6. Ugovor A ↔ B (`contract/`)

```cpp
// contract/include/pmq/contract/broker_service.hpp
namespace pmq::contract {

enum class Priority : uint8_t { Low = 0, Medium = 1, High = 2 };
using MessageId  = uint32_t;
using ConsumerId = uint32_t;   // dodeljuje B: jedan po TCP sesiji

enum class ErrorCode { InvalidPriority, EmptyPayload, UnknownId };

struct SendAccepted { MessageId id; Priority priority; };
struct Rejected     { ErrorCode reason; };
using  SendResult = std::variant<SendAccepted, Rejected>;

struct Delivery   { MessageId id; Priority priority; std::string payload; };
struct QueueEmpty {};
using  ReceiveResult = std::variant<Delivery, QueueEmpty>;

using  AckResult = std::variant<std::monostate, Rejected>;   // monostate = OK

struct QueueStatus { uint32_t high, medium, low, inFlight; };

// rawPriority: 0..2 validan, 255 = nije zadat (→ Low), sve ostalo = InvalidPriority
class IBrokerService {
public:
    virtual ~IBrokerService() = default;
    virtual SendResult    send(uint8_t rawPriority, std::string payload) = 0;
    virtual ReceiveResult receive(ConsumerId consumer) = 0;
    virtual AckResult     ack(MessageId id) = 0;
    virtual QueueStatus   status() const = 0;
    // B poziva kad se TCP sesija Consumera zatvori ili pukne:
    // sve njegove IN_FLIGHT poruke odmah se vraćaju u READY
    virtual void          releaseConsumer(ConsumerId consumer) = 0;
};

} // namespace pmq::contract
```

Pravila granice:
- **Ko validira šta.** B odbija greške formata (nepoznat `type` → `R_BAD_TYPE`, prevelik `payload_len`, prekinut tok). A odbija poslovna pravila (nevalidan prioritet, prazan payload, nepoznat `msg_id`). B zato prosleđuje **sirov** `uint8_t` prioritet.
- **Thread-safety** svih metoda `IBrokerService` je obaveza A; B ne zaključava ništa oko poziva.
- **Rad bez čekanja.** B koristi `FakeBrokerService` (u `contract/testing/`) za testove i `InMemoryStubService` za ručno pokretanje Brokera; A koristi contract testove kao specifikaciju.
- **Izmena ugovora** samo kroz zaseban PR sa oznakom `contract-change`, odobren od oba inženjera, bez druge izmene u istom PR-u (uz ažuriran `FakeBrokerService`).

## 7. Konkurentnost i redelivery

- Dva lock-a: `cs_queue` (lista + brojači) i `cs_inflight` (hash mapa). **Nijedna nit ne drži oba istovremeno** — nema deadlock-a.
  - RECEIVE: `pop` iz reda → otključaj → `put` u in-flight (sa `consumer` i `deliveredAt`).
  - Requeue: `take` iz in-flight → otključaj → `insert` u red.
- **Timeout** (posao A): nit `ExpiryMonitor` (`CreateThread` + event za gašenje), svake 1 s poziva `RequeueExpired`. Vraćena poruka čuva originalni `seq` i `sentAt` → isto mesto u redu.
- **Prekid veze** (zajedničko): B prepozna `recv` == 0 / `SOCKET_ERROR` i pozove `releaseConsumer(id)`; A vrati sve poruke tog Consumera u READY.
- **Zakasneli ACK**: ACK posle vraćanja u red → `R_UNKNOWN_ID`, poruka ostaje READY. ACK i requeue uzimaju iz in-flight mape pod istim lockom — pobeđuje prvi, nema duplikata.
- Testovi timeout-a koriste lažni `IClock` (bez pravog čekanja od 30 s).

## 8. Clean code pravila (oba inženjera)

- Bez `using namespace` u headerima.
- Bez sirovih `new` / `delete`; vlasništvo kroz `std::unique_ptr`.
- Bez globalnog stanja (osim u `main`).
- Funkcije do ~30 linija.
- Imena po domenu (`inFlight`, ne `hm`).
- `.clang-format` i `.clang-tidy` (iz PR-00a) su obavezni; MSVC `/W4 /WX` bez upozorenja.
- Namespace `pmq::<sloj>` (npr. `pmq::contract`, `pmq::domain`).

## 9. Git workflow

- `main` zaštićen: samo kroz PR, 1 odobrenje, CI zelen, linearna istorija.
- Grane: `a/<pr-id>-<opis>` i `b/<pr-id>-<opis>` (npr. `a/a3-sorted-list-queue`).
- Naslov PR-a: `[A3] SortedListQueue sa sortiranim upisom`.
- Mali PR-ovi: cilj ≤ 400 linija bez testova; testovi u **istom** PR-u.
- Nema izmena van sopstvenih direktorijuma (osim `contract-change` PR-a i `apps/broker/main.cpp` u I1 — vidi §2).
- **Važi pravilo iz sekcije 0** — bez Claude attributiona bilo gde.

Definition of Done (svaki PR):
- [ ] Jedna logička celina; naslov u formatu `[ID] Opis`
- [ ] Testovi za novo ponašanje u istom PR-u
- [ ] Svi obavezni CI poslovi zeleni, bez novih upozorenja (`/W4 /WX`)
- [ ] Nema izmene van sopstvenih direktorijuma (osim `contract-change` i composition root-a u I1)
- [ ] Recenzija drugog inženjera; komentari rešeni pre merge-a
- [ ] Status u [TASKS.md](TASKS.md) ažuriran

## 10. CI (GitHub Actions, 7 poslova)

| Posao | Runner | Okida se | Šta radi | Obavezan |
|---|---|---|---|---|
| `format` | ubuntu | svaki PR | `clang-format --dry-run -Werror` na izmenjenim fajlovima | da |
| `boundary-check` | ubuntu | svaki PR | odbija `#include` preko granice A/B i zabranjene `target_link_libraries` | da |
| `core-tests` | ubuntu (GCC, ASan+UBSan) | `core/`, `platform/`, `contract/` | `pmq_domain`, `pmq_application`, `pmq_structures` sa `StdMutexLock` | da |
| `protocol-tests` | ubuntu (GCC) | `protocol/`, `server/`, `contract/` | codec, FrameIO sa `FakeSocket`, dispatcher sa `FakeBrokerService` | da |
| `windows-build` | windows (MSVC `/W4 /WX`) | svaki PR | celo rešenje, WinSock, `CriticalSectionLock` | da |
| `windows-tests` | windows | posle `windows-build` | `ctest` Debug: `ILock` contract test, `_CrtDumpMemoryLeaks` | da |
| `e2e` | windows | od I1; PR sa oznakom `e2e` + push na `main` | Broker + scenariji odbrane preko TCP-a (timeout 2 s, prekid veze) + StressTest 10+5 | da na `main` |

Noćni `schedule` posao: StressTest sa 100 000 poruka.

## 11. Komande

> Važe od PR-00a (CMake skelet još ne postoji).

```powershell
# Windows / MSVC
cmake -S . -B build -G "Visual Studio 17 2022"
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure

# Linux (core + protocol testovi)
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j
ctest --test-dir build --output-on-failure
```

Pokretanje (posle B5/I1): `broker [--timeout <s>]`, `producer`, `consumer [--no-ack]`, `admin`, `stress`.

## 12. Rad sa zadacima

- [TASKS.md](TASKS.md) je jedini tracker. Na početku rada proveri šta je `[~]` (u toku) i zavisnosti PR-a.
- Kad se PR otvori: `[ ]` → `[~]`; kad se spoji: `[~]` → `[x]` + podzadaci i „Gotovo kada“ čekirani.
- Ne radi na PR-u čije zavisnosti nisu spojene (osim uz stub/fake po pravilima granice).
