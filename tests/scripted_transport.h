#pragma once

#include <boost/asio.hpp>

#include <mutex>
#include <stdexcept>
#include <string>
#include <vector>

#include "core/json.h"

#include "llm/conversation.h"
#include "network/transport.h"

// A Transport for tests of the code that talks to a model: it answers the requests one after the
// other with the responses it was given, and remembers the requests it received. When the script
// has run out and one more request comes, it throws std::logic_error (the code sent a request it
// should not have sent).
class ScriptedTransport final : public network::Transport {
 public:
  explicit ScriptedTransport(std::vector<network::Response> script) : script_(std::move(script)) {}

  boost::asio::awaitable<network::Response> Post(network::PostRequest request) override {
    const std::lock_guard<std::mutex> lock(mutex_);
    seen_.push_back(std::move(request));
    if (next_ >= script_.size()) throw std::logic_error("the script has no answer left for this request");
    co_return script_[next_++];
  }

  std::vector<network::PostRequest> seen() const {
    const std::lock_guard<std::mutex> lock(mutex_);
    return seen_;
  }

 private:
  mutable std::mutex mutex_;
  std::vector<network::Response> script_;
  std::size_t next_ = 0;
  std::vector<network::PostRequest> seen_;
};

// --- What a service would answer for a given Reply, in each protocol's format --------------------
// Reasoning blocks are only rendered by the protocol they came from (Chat Completions has none).

inline core::json::Value TokenCounts(const llm::Reply& reply, const char* input, const char* output) {
  core::json::Value usage = core::json::Object();
  if (reply.input_tokens) usage[input] = *reply.input_tokens;
  if (reply.output_tokens) usage[output] = *reply.output_tokens;
  return usage;
}

inline std::string ChatBody(const llm::Reply& reply) {
  const std::string text = reply.Text();
  core::json::Value message = {{"role", "assistant"}, {"content", text.empty() ? core::json::Value{} : core::json::Value(text)}};
  core::json::Value calls = core::json::Array();
  for (const llm::ToolCallBlock* call : reply.ToolCalls()) {
    const std::string arguments = call->arguments_text.empty() ? core::json::Dump(call->arguments) : call->arguments_text;
    core::json::Push(calls, {{"id", call->id}, {"type", "function"}, {"function", {{"name", call->name}, {"arguments", arguments}}}});
  }
  if (!calls.get_array().empty()) message["tool_calls"] = calls;
  return core::json::Dump(core::json::Value{{"choices", core::json::Array({{{"message", message}, {"finish_reason", reply.stop_reason}}})},
              {"usage", TokenCounts(reply, "prompt_tokens", "completion_tokens")}});
}

inline std::string ResponsesBody(const llm::Reply& reply) {
  core::json::Value output = core::json::Array();
  for (const llm::Block& block : reply.message.blocks) {
    if (const auto* reasoning = std::get_if<llm::ReasoningBlock>(&block)) {
      if (reasoning->origin == llm::Protocol::kOpenAIResponses) core::json::Push(output, reasoning->payload);
    } else if (const auto* text = std::get_if<llm::TextBlock>(&block)) {
      core::json::Push(output, {{"type", "message"},
                        {"role", "assistant"},
                        {"content", core::json::Array({{{"type", "output_text"}, {"text", text->text}}})}});
    } else if (const auto* call = std::get_if<llm::ToolCallBlock>(&block)) {
      const std::string arguments = call->arguments_text.empty() ? core::json::Dump(call->arguments) : call->arguments_text;
      core::json::Push(output, {{"type", "function_call"},
                        {"id", call->item_id.empty() ? "fc_" + call->id : call->item_id},
                        {"call_id", call->id},
                        {"name", call->name},
                        {"arguments", arguments}});
    }
  }
  core::json::Value body = {{"output", output}, {"usage", TokenCounts(reply, "input_tokens", "output_tokens")}};
  if (reply.stop_reason == "completed") {
    body["status"] = "completed";
  } else {
    body["status"] = "incomplete";
    body["incomplete_details"] = {{"reason", reply.stop_reason}};
  }
  return core::json::Dump(body);
}

inline std::string AnthropicBody(const llm::Reply& reply) {
  core::json::Value content = core::json::Array();
  for (const llm::Block& block : reply.message.blocks) {
    if (const auto* reasoning = std::get_if<llm::ReasoningBlock>(&block)) {
      if (reasoning->origin == llm::Protocol::kAnthropic) core::json::Push(content, reasoning->payload);
    } else if (const auto* text = std::get_if<llm::TextBlock>(&block)) {
      core::json::Push(content, {{"type", "text"}, {"text", text->text}});
    } else if (const auto* call = std::get_if<llm::ToolCallBlock>(&block)) {
      core::json::Push(content, {{"type", "tool_use"}, {"id", call->id}, {"name", call->name}, {"input", call->arguments}});
    }
  }
  return core::json::Dump(core::json::Value{{"type", "message"},
              {"role", "assistant"},
              {"content", content},
              {"stop_reason", reply.stop_reason},
              {"usage", TokenCounts(reply, "input_tokens", "output_tokens")}});
}
