#pragma once

#include <memory>

#include "tools/native_tools.h"
#include "tools/tool_runtime.h"

// A tool runtime with the toy tools of chapters 1.3 and 1.4 (add, sleep, repeat, shutdown) in it.
inline tools::ToolRuntime ToyRuntime(tools::RuntimeOptions options = {}) {
  tools::ToolRuntime runtime(options);
  auto native = std::make_shared<tools::NativeTools>();
  tools::AddToyTools(*native);
  runtime.AddSource(native);
  return runtime;
}
