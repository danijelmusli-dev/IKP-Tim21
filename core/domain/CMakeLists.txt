# Message, PriorityPolicy, OrderingKey + portovi. Sadrzaj stize u A1.
add_library(pmq_domain INTERFACE)
add_library(pmq::domain ALIAS pmq_domain)
target_include_directories(pmq_domain INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(pmq_domain INTERFACE pmq_contract)
