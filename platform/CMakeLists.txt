# CriticalSectionLock, Win32Thread, TickClock, AtomicIdGenerator (A2); ExpiryMonitor (A7).
add_library(pmq_platform STATIC
    src/critical_section_lock.cpp
    src/win32_thread.cpp
    src/expiry_monitor.cpp
    src/tick_clock.cpp
    src/atomic_id_generator.cpp)
add_library(pmq::platform ALIAS pmq_platform)
target_include_directories(pmq_platform PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(pmq_platform PUBLIC pmq_domain)
pmq_apply_warnings(pmq_platform)

if(PMQ_BUILD_TESTS)
    add_subdirectory(tests)
endif()
