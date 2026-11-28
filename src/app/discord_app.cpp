#include "app/discord_app.h"

#include <spdlog/spdlog.h>

#include <atomic>
#include <csignal>
#include <iostream>
#include <memory>

#include "agent/agent.h"
#include "discord/bot.h"
#include "agent/chat.h"
#include "context/context.h"
#include "network/curl_transport.h"
#include "discord/dpp_gateway.h"
#include "context/history.h"
#include "llm/llm_client.h"
#include "skills/skill_setup.h"
#include "tools/tool_runtime.h"

#if defined(_WIN32)
#include <windows.h>
#endif

namespace app {

namespace {

#if defined(_WIN32)
// Closing the console window ends the process a few seconds after the handler returns: ask the bot to stop and
// give it that time to finish. (Ctrl+C is handled by the signal_set below.)
boost::asio::io_context* g_io = nullptr;
discord::Bot* g_bot = nullptr;
std::atomic<bool> g_finished{false};

BOOL WINAPI OnConsoleEvent(DWORD type) {
  if (type != CTRL_CLOSE_EVENT && type != CTRL_LOGOFF_EVENT && type != CTRL_SHUTDOWN_EVENT) return FALSE;
  if (g_io != nullptr && g_bot != nullptr) boost::asio::post(*g_io, [] { g_bot->RequestStop(); });
  for (int i = 0; i < 45 && !g_finished; ++i) Sleep(100);
  return TRUE;
}
#endif

}  // namespace

int RunDiscord(const app::options::Options& options) {
  try {
    const core::config::Values& values = options.values;
    const auto token = values.find("discord_token");
    if (token == values.end() || token->second.empty()) {
      std::cerr << "error: the setting discord_token is not set: put the token of the bot in the config file "
                   "(discord_token = ...), in the environment variable DISCORD_TOKEN or on the command line\n";
      return 1;
    }
    const std::string provider_name = llm::DefaultProviderName(values);
    const llm::Provider provider = llm::MakeProvider(values, provider_name);  // throws and names the missing setting

    discord::BotOptions settings;
    settings.system = options.system;
    settings.llm = llm::OptionsFromSettings(values);
    settings.limits = agent::LimitsFromSettings(values);
    settings.tools = tools::RuntimeOptionsFromSettings(values);
    settings.budget_tokens = context::ContextBudgetFromSettings(values);

    std::shared_ptr<tools::NativeTools> library;
    skills::SkillCatalog catalog;
    if (options.tools) {
      const skills::SkillSetup setup = skills::LoadSkillSetup(values);
      library = setup.library;
      catalog = setup.catalog;
    }

    agent::UseUtf8Console();
    const auto transport = network::MakeCurlTransport();
    const auto history = std::make_shared<context::MemoryHistory>();

    boost::asio::io_context io;
    discord::DppGateway gateway(token->second, io.get_executor());
    discord::Bot bot(gateway, *transport, provider, history, settings, library, catalog);

    boost::asio::signal_set signals(io, SIGINT, SIGTERM);
    signals.async_wait([&bot](const boost::system::error_code& error, int) {
      if (!error) bot.RequestStop();
    });
#if defined(_WIN32)
    g_io = &io;
    g_bot = &bot;
    SetConsoleCtrlHandler(OnConsoleEvent, TRUE);
#endif

    spdlog::info("the bot is starting (provider {}, model {})", provider.name, provider.model);
    std::exception_ptr failure;
    boost::asio::co_spawn(io, bot.Run(), [&](std::exception_ptr error) {
      failure = error;
      signals.cancel();  // or the io_context would wait for a signal for ever
    });
    io.run();

#if defined(_WIN32)
    SetConsoleCtrlHandler(OnConsoleEvent, FALSE);
    g_finished = true;
    g_io = nullptr;
    g_bot = nullptr;
#endif
    if (failure) std::rethrow_exception(failure);
    if (bot.Failure()) {
      std::cerr << "error: " << *bot.Failure() << '\n';
      return 1;
    }
    spdlog::info("the bot has stopped");
    return 0;
  } catch (const std::exception& e) {
    std::cerr << "error: " << e.what() << '\n';
    return 1;
  }
}

}  // namespace app
