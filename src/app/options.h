#pragma once

#include <filesystem>
#include <optional>
#include <ostream>
#include <string>
#include <vector>

#include "core/config.h"

namespace app::options {

// The command-line arguments after the program name, as UTF-8. On Windows, main() receives them in
// the ANSI code page, which turns Chinese text into something else; there they are read again from
// the wide command line.
std::vector<std::string> Arguments(int argc, char** argv);

#if defined(_WIN32)
std::string WideToUtf8(const std::wstring& text);
#endif

struct Options {
  core::config::Values values;                    // every known key, resolved (see Parse)
  bool verbose = false;                           // -v / --verbose
  std::string prompt;                             // --prompt: ask the model one question and exit
  std::string system;                             // --system: an instruction that goes with it
  bool chat = false;                              // --chat: a conversation on the command line
  bool discord = false;                           // --discord: run the Discord bot (chapter 1.7)
  bool show_context = false;                      // --show-context: with --chat, write down what each request is made of
  bool tools = false;                             // --tools: with --chat, the model may call the tools add and sleep
#if defined(_WIN32)
  bool dependency_check = false;                  // --dependency-check (Windows only)
#endif
  std::optional<std::filesystem::path> config_file;  // the config file that was read, if any
};

struct Result {
  Options options;
  // Set when the program should stop right away: --help (0) or a bad command line or config
  // file (non-zero). The usage or the error message has already been written to out / err.
  std::optional<int> exit_code;
};

// Resolves every known setting from, in increasing priority:
//   built-in default  <  environment variable  <  config file  <  command line
// An empty value counts as "not set" at every level, so an empty `token =` in a config file does
// not hide a token that comes from the environment.
//
// `args` are the command-line arguments after the program name. The config file is the one given
// with --config; without it, the first existing file in `config_candidates` (no merging). It may
// be written as INI or as TOML (a flat list of "name = value" lines). A setting has the same
// name in the file and on the command line: "openai_model = x" is "--openai_model x".
Result Parse(const std::vector<std::string>& args,
             const std::vector<std::filesystem::path>& config_candidates, std::ostream& out,
             std::ostream& err);

}  // namespace app::options
