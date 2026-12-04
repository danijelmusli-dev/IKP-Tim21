# SortedListQueue (A3) i ChainedInFlightMap (A4).
add_library(pmq_structures INTERFACE)
add_library(pmq::structures ALIAS pmq_structures)
target_include_directories(pmq_structures INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(pmq_structures INTERFACE pmq_domain)
