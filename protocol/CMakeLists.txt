# PacketHeader, WireCodec, WireMapper, FrameIO (B1, B2).
add_library(pmq_protocol INTERFACE)
add_library(pmq::protocol ALIAS pmq_protocol)
target_include_directories(pmq_protocol INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(pmq_protocol INTERFACE pmq_contract)
