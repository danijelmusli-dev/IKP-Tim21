add_executable(broker main.cpp)
target_link_libraries(broker PRIVATE pmq_server pmq_transport)
pmq_apply_warnings(broker)
