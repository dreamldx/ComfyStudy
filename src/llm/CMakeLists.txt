# What is sent to the model services and what comes back: conversations, the Providers and the three protocols.

add_library(comfystudy_llm STATIC
  conversation.cpp llm_client.cpp llm_wire.cpp provider.cpp)

# What this module uses. PUBLIC: whatever links this module gets these too.
target_link_libraries(comfystudy_llm PUBLIC
  comfystudy_core comfystudy_network comfystudy_asio spdlog::spdlog)
