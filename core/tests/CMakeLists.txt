find_package(Threads REQUIRED)

# Test podrška jezgra: StdMutexLock i ILock contract test (koristi ga i platform/tests).
add_library(pmq_core_testing INTERFACE)
add_library(pmq::core_testing ALIAS pmq_core_testing)
target_include_directories(pmq_core_testing INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/support/include)
target_link_libraries(pmq_core_testing INTERFACE pmq_domain GTest::gtest Threads::Threads)

pmq_add_gtest(
    NAME pmq_domain_tests
    SOURCES
        domain/priority_policy_test.cpp
        domain/ordering_key_test.cpp
        domain/message_test.cpp
        domain/ports_test.cpp
        domain/scoped_lock_test.cpp
    LIBS pmq_domain
    LABELS core)

pmq_add_gtest(
    NAME pmq_sync_tests
    SOURCES sync/std_mutex_lock_test.cpp
    LIBS pmq_core_testing
    LABELS core)

pmq_add_gtest(
    NAME pmq_application_tests
    SOURCES
        application/use_cases_test.cpp
        application/broker_service_test.cpp
        application/broker_concurrency_test.cpp
    LIBS pmq_application pmq_structures pmq_core_testing
    LABELS core)

pmq_add_gtest(
    NAME pmq_structures_tests
    SOURCES
        structures/sorted_list_queue_test.cpp
        structures/chained_in_flight_map_test.cpp
    LIBS pmq_structures pmq_core_testing
    LABELS core)

# Svi core testovi; CI posao core-tests gradi samo ovaj cilj (bez B dela).
add_custom_target(pmq_core_tests_all DEPENDS pmq_domain_tests pmq_sync_tests pmq_application_tests
    pmq_structures_tests)
