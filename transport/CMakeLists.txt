# WsaSession, WinSockSocket, TcpServer, ClientSession, ThreadPool (B4).
add_library(pmq_transport INTERFACE)
add_library(pmq::transport ALIAS pmq_transport)
target_include_directories(pmq_transport INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(pmq_transport INTERFACE pmq_protocol)
