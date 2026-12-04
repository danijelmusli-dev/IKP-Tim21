add_subdirectory(domain)
add_subdirectory(application)
add_subdirectory(structures)

if(PMQ_BUILD_TESTS)
    add_subdirectory(tests)
endif()
