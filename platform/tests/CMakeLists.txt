pmq_add_gtest(
    NAME pmq_platform_tests
    SOURCES
        critical_section_lock_test.cpp
        win32_thread_test.cpp
        tick_clock_test.cpp
        atomic_id_generator_test.cpp
        broker_concurrency_test.cpp
        memory_leak_test.cpp
    LIBS pmq_platform pmq_application pmq_structures pmq_core_testing
    LABELS platform)
