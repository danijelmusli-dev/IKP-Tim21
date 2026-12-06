# SortedListQueue (A3) i ChainedInFlightMap (A4).
add_library(pmq_structures STATIC src/sorted_list_queue.cpp src/chained_in_flight_map.cpp)
add_library(pmq::structures ALIAS pmq_structures)
target_include_directories(pmq_structures PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(pmq_structures PUBLIC pmq_domain)
pmq_apply_warnings(pmq_structures)
