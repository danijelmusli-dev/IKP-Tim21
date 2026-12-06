#pragma once

#include "pmq/domain/ports/in_flight_store.hpp"
#include "pmq/domain/ports/message_queue.hpp"

#include <cstddef>

namespace pmq::application {

// Vraća izvađene IN_FLIGHT poruke u red kao READY (InFlight -> Ready). Poruka čuva seq i
// sentAt, pa u redu zauzima svoje staro mesto. Poziva se kad pozivalac ne drži nijedan lock:
// red zaključava sam, a in-flight mapa je već otključana (nema držanja oba lock-a).
std::size_t requeueBatch(domain::IMessageQueue& queue, domain::MessageBatch batch);

} // namespace pmq::application
