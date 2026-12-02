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
# Tests that exist on one system only are registered by the platform file.
comfystudy_platform_tests()
