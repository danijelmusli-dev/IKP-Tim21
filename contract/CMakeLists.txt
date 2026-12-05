# Ugovor A <-> B (IBrokerService + tipovi). Sadrzaj stize u PR-00b.
add_library(pmq_contract INTERFACE)
add_library(pmq::contract ALIAS pmq_contract)
target_include_directories(pmq_contract INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(pmq_contract INTERFACE cxx_std_17)
