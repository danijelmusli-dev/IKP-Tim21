#pragma once

namespace pmq::domain {

// Baza za portove: virtuelni destruktor, bez kopiranja i pomeranja.
class Port {
public:
    Port(const Port&) = delete;
    Port& operator=(const Port&) = delete;
    Port(Port&&) = delete;
    Port& operator=(Port&&) = delete;
    virtual ~Port() = default;

protected:
    Port() = default;
};

} // namespace pmq::domain
