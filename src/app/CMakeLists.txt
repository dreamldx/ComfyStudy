# The program: the command line, the settings from files and the environment, main().

add_library(comfystudy_app STATIC
  discord_app.cpp greeting.cpp net_probe.cpp options.cpp ${COMFYSTUDY_PLATFORM_SOURCES})

# What this module uses. PUBLIC: whatever links this module gets these too.
target_link_libraries(comfystudy_app PUBLIC
  comfystudy_core comfystudy_network comfystudy_llm comfystudy_tools comfystudy_context comfystudy_agent comfystudy_skills comfystudy_discord comfystudy_asio CURL::libcurl spdlog::spdlog fmt::fmt CLI11::CLI11 ${COMFYSTUDY_PLATFORM_LIBRARIES})

# The program itself.
add_executable(comfystudy main.cpp)
target_link_libraries(comfystudy PRIVATE comfystudy_app)
