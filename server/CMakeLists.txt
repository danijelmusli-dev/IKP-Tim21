# RequestDispatcher + handleri (B3).
add_library(pmq_server INTERFACE)
add_library(pmq::server ALIAS pmq_server)
target_include_directories(pmq_server INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(pmq_server INTERFACE pmq_protocol pmq_contract)
