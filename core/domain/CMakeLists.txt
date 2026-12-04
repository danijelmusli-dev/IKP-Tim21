# Message, PriorityPolicy, OrderingKey + portovi (IMessageQueue, IInFlightStore, IClock,
# IIdGenerator, ILock). Bez windows.h - gradi se i testira i na Linuxu.
add_library(pmq_domain STATIC
    src/message.cpp
    src/ordering_key.cpp
    src/priority_policy.cpp)
add_library(pmq::domain ALIAS pmq_domain)
target_include_directories(pmq_domain PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(pmq_domain PUBLIC pmq_contract)
pmq_apply_warnings(pmq_domain)
