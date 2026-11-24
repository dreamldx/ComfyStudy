find_package(GTest CONFIG REQUIRED)
include(GoogleTest)

# Builds tests/<name>.cpp into a program that links one module (the one under test, with the
# modules it uses) and GoogleTest, and registers every TEST in it with CTest (one CTest entry per TEST).
function(add_comfystudy_test name module)
  add_executable(${name} ${name}.cpp)
  target_link_libraries(${name} PRIVATE comfystudy_${module} GTest::gtest_main)
  gtest_discover_tests(${name})
endfunction()

add_comfystudy_test(test_greeting app)
add_comfystudy_test(test_deps app)
add_comfystudy_test(test_logging app)
add_comfystudy_test(test_options app)
add_comfystudy_test(test_config core)
add_comfystudy_test(test_llm_wire llm)
add_comfystudy_test(test_transport network)
add_comfystudy_test(test_http_modes network)
add_comfystudy_test(test_llm_client llm)
# These start a small HTTP server on the loopback interface.
target_link_libraries(test_transport PRIVATE httplib::httplib)
target_link_libraries(test_http_modes PRIVATE httplib::httplib)
target_link_libraries(test_llm_client PRIVATE httplib::httplib)
add_comfystudy_test(test_asio_basics network)
add_comfystudy_test(test_async_http network)
target_link_libraries(test_async_http PRIVATE httplib::httplib)
target_link_libraries(test_asio_basics PRIVATE comfystudy_asio)
# Tests that exist on one system only are registered by the platform file.
comfystudy_platform_tests()
