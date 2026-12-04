pmq_add_gtest(
    NAME pmq_core_tests
    SOURCES build_smoke_test.cpp
    LIBS pmq_domain pmq_application pmq_structures)
