# Use-case-ovi (SendMessage, ReceiveMessage, AckMessage, GetQueueStatus, RequeueExpired, ReleaseConsumer) i fasada BrokerService.
add_library(pmq_application STATIC
    src/send_message.cpp
    src/receive_message.cpp
    src/ack_message.cpp
    src/get_queue_status.cpp
    src/requeue_batch.cpp
    src/requeue_expired.cpp
    src/release_consumer.cpp
    src/broker_service.cpp)
add_library(pmq::application ALIAS pmq_application)
target_include_directories(pmq_application PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(pmq_application PUBLIC pmq_domain)
pmq_apply_warnings(pmq_application)
