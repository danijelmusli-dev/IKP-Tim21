# Use-case-ovi + fasada BrokerService. Sadrzaj stize u A5.
add_library(pmq_application INTERFACE)
add_library(pmq::application ALIAS pmq_application)
target_include_directories(pmq_application INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(pmq_application INTERFACE pmq_domain)
