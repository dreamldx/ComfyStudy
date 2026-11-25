# The agent loop: Turns and Steps, hooks, the console output and the chat.

add_library(comfystudy_agent STATIC
  chat.cpp)

# What this module uses. PUBLIC: whatever links this module gets these too.
target_link_libraries(comfystudy_agent PUBLIC
  comfystudy_core comfystudy_network comfystudy_llm comfystudy_asio spdlog::spdlog)
