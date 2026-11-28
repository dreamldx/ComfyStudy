# Skills: the catalog the model sees, and loading a Skill brings its tools into the runtime.

add_library(comfystudy_skills STATIC
  skill.cpp skill_setup.cpp skill_tools.cpp)

# What this module uses. PUBLIC: whatever links this module gets these too.
target_link_libraries(comfystudy_skills PUBLIC
  comfystudy_core comfystudy_tools comfystudy_agent spdlog::spdlog)
