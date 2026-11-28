# The basics every other module uses: settings, JSON values and schemas, error ids.

add_library(comfystudy_core STATIC
  config.cpp error_id.cpp json.cpp schema.cpp)

# Every module includes the headers of the others as "<module>/<file>.h", relative to src/.
target_include_directories(comfystudy_core PUBLIC ${PROJECT_SOURCE_DIR}/src)

# What this module uses. PUBLIC: whatever links this module gets these too.
target_link_libraries(comfystudy_core PUBLIC
  comfystudy_options glaze::glaze)
