# The agent loop: Turns and Steps, hooks, the console output and the chat.

add_library(comfystudy_agent STATIC
  agent.cpp chat.cpp console_hook.cpp context_hook.cpp)

# What this module uses. PUBLIC: whatever links this module gets these too.
target_link_libraries(comfystudy_agent PUBLIC
  comfystudy_core comfystudy_network comfystudy_llm comfystudy_tools comfystudy_context comfystudy_asio spdlog::spdlog)
