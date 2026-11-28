# The Discord bot: a lane for each channel, the Gateway interface and its DPP implementation.

add_library(comfystudy_discord STATIC
  bot.cpp dpp_convert.cpp dpp_gateway.cpp message_split.cpp)

# What this module uses. PUBLIC: whatever links this module gets these too.
target_link_libraries(comfystudy_discord PUBLIC
  comfystudy_core comfystudy_network comfystudy_llm comfystudy_tools comfystudy_context comfystudy_agent comfystudy_skills comfystudy_asio spdlog::spdlog dpp::dpp)
