pmq_add_gtest(
    NAME pmq_core_tests
    SOURCES build_smoke_test.cpp
    LIBS pmq_domain pmq_application pmq_structures
    LABELS core)

# Svi core testovi; CI posao core-tests gradi samo ovaj cilj (bez B dela).
add_custom_target(pmq_core_tests_all DEPENDS pmq_core_tests)
