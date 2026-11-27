#include "agent/chat.h"

#include <boost/asio.hpp>

#include <csignal>
#include <iostream>
#include <memory>

#include "agent/console_hook.h"

#if defined(_WIN32)
#include <windows.h>
#endif

namespace agent {
namespace {

using agent::Trimmed;

std::string Names(const std::vector<llm::Provider>& providers) {
  std::string names;
  for (const llm::Provider& provider : providers) names += (names.empty() ? "" : ", ") + provider.name;
  return names;
}

const llm::Provider* Find(const std::vector<llm::Provider>& providers, const std::string& name) {
  for (const llm::Provider& provider : providers) {
    if (provider.name == name) return &provider;
  }
  return nullptr;
}

}  // namespace

void RunChat(network::Transport& transport, const std::vector<llm::Provider>& providers, const std::string& start_name,
             const llm::Options& options, const std::string& system, tools::ToolSet* tools, const agent::TurnLimits& limits,
             std::istream& in, std::ostream& out, std::ostream& err, const agent::Hooks& extra_hooks) {
  const llm::Provider* current = Find(providers, start_name);
  if (current == nullptr) {
    throw llm::Error("there is no provider called \"" + start_name + "\"; available: " + Names(providers));
  }

  llm::Conversation conversation;
  conversation.system = system;
  boost::asio::io_context io;
  agent::Hooks hooks = {std::make_shared<agent::ConsoleHook>(out, err, limits)};
  hooks.insert(hooks.end(), extra_hooks.begin(), extra_hooks.end());

  std::string line;
  while (out << "> " << std::flush, std::getline(in, line)) {
    line = Trimmed(line);
    if (line.empty()) continue;

    if (line.front() == '/') {
      const std::size_t space = line.find(' ');
      const std::string command = line.substr(0, space);
      const std::string argument = space == std::string::npos ? "" : Trimmed(line.substr(space + 1));
      if (command == "/exit") break;
      if (command == "/reset") {
        conversation.messages.clear();
        if (tools != nullptr) tools->StartOver();
        out << "history cleared\n";
      } else if (command == "/help") {
        out << "/use <name>  switch to another provider (" << Names(providers) << ")\n"
            << "/reset       forget the history\n"
            << "/exit        end the chat\n"
            << "/help        show this list\n";
      } else if (command == "/use") {
        const llm::Provider* chosen = argument.empty() ? nullptr : Find(providers, argument);
        if (chosen == nullptr) {
          err << (argument.empty() ? "usage: /use <name>" : "provider \"" + argument + "\" is not available")
              << "; available: " << Names(providers) << '\n';
        } else {
          current = chosen;
          out << "now using " << current->name << '\n';
          const std::size_t foreign = llm::CountForeignReasoning(conversation, current->protocol);
          if (foreign > 0) {
            out << foreign << " reasoning block(s) in the history come from another protocol and will not be sent\n";
          }
        }
      } else {
        err << "unknown command \"" << command << "\"; /help lists the commands\n";
      }
      continue;
    }

    // One Turn. The user's message goes in; whatever happens, a Turn that does not end with an answer
    // is taken out again by RunTurn, so the history only holds questions that were answered.
    const std::size_t before = conversation.messages.size();
    conversation.messages.push_back({llm::Role::kUser, {llm::TextBlock{line}}});
    try {
      agent::TurnControl control;
      boost::asio::signal_set signals(io, SIGINT);  // Ctrl+C stops this Turn, only while it runs
      signals.async_wait([&control](const boost::system::error_code& error, int /*signal*/) {
        if (!error) control.Cancel();
      });
      io.restart();
      auto outcome = boost::asio::co_spawn(
          io,
          [&]() -> boost::asio::awaitable<agent::TurnOutcome> {
            const agent::TurnOutcome result =
                co_await agent::RunTurn(transport, *current, conversation, options, tools, hooks, limits, nullptr);
            signals.cancel();  // or the io_context would wait for Ctrl+C for ever
            co_return result;
          },
          boost::asio::bind_cancellation_slot(control.slot(), boost::asio::use_future));
      io.run();
      outcome.get();  // the hooks have said everything there is to say
    } catch (const std::exception& e) {
      err << "error: " << e.what() << '\n';
      conversation.messages.erase(conversation.messages.begin() + static_cast<std::ptrdiff_t>(before), conversation.messages.end());
    }
  }
}

void UseUtf8Console() {
#if defined(_WIN32)
  DWORD mode = 0;
  if (GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), &mode)) SetConsoleCP(CP_UTF8);
  if (GetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE), &mode)) SetConsoleOutputCP(CP_UTF8);
#endif
}

}  // namespace agent
