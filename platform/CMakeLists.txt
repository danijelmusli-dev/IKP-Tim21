# CriticalSectionLock, Win32Thread, TickClock, AtomicIdGenerator, ExpiryMonitor (A2, A7).
add_library(pmq_platform INTERFACE)
add_library(pmq::platform ALIAS pmq_platform)
target_include_directories(pmq_platform INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(pmq_platform INTERFACE pmq_domain)
