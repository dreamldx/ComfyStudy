# Tools: their definition, the runtime that checks, times and cuts every call, and the native tools.

add_library(comfystudy_tools STATIC
  native_tools.cpp tool.cpp tool_runtime.cpp)

# What this module uses. PUBLIC: whatever links this module gets these too.
target_link_libraries(comfystudy_tools PUBLIC
  comfystudy_core comfystudy_llm comfystudy_asio glaze::glaze spdlog::spdlog)
