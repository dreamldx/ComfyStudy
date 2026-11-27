# What a request holds besides the tools: the system sections, the state, the history and the token budget.

add_library(comfystudy_context STATIC
  context.cpp history.cpp)

# What this module uses. PUBLIC: whatever links this module gets these too.
target_link_libraries(comfystudy_context PUBLIC
  comfystudy_core comfystudy_llm)
