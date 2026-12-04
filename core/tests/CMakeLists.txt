pmq_add_gtest(
    NAME pmq_domain_tests
    SOURCES
        domain/priority_policy_test.cpp
        domain/ordering_key_test.cpp
        domain/message_test.cpp
        domain/ports_test.cpp
    LIBS pmq_domain
    LABELS core)

# Svi core testovi; CI posao core-tests gradi samo ovaj cilj (bez B dela).
add_custom_target(pmq_core_tests_all DEPENDS pmq_domain_tests)
