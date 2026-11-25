#include "tools/tool.h"

#include <gtest/gtest.h>

#include <chrono>
#include <stdexcept>
#include <string>

#include "core/json.h"

namespace {

using Json = core::json::Value;
using namespace std::chrono_literals;

// Runs a coroutine to its end on its own event loop. (Not called Run: inside a TEST that name is
// the one of testing::Test.)
template <class T>
T Await(boost::asio::awaitable<T> work) {
  boost::asio::io_context io;
  auto result = boost::asio::co_spawn(io, std::move(work), boost::asio::use_future);
  io.run();
  return result.get();
}

llm::ToolCallBlock Call(const std::string& name, Json arguments) { return {"c1", name, std::move(arguments), "", ""}; }

tools::ToolResult RunTool(tools::ToolSet& tools, const llm::ToolCallBlock& call) { return Await(tools.Run(call)); }

tools::ToolTable Toys() {
  tools::ToolTable table;
  tools::AddToyTools(table);
  return table;
}

std::string Names(const std::vector<llm::ToolDefinition>& definitions) {
  std::string names;
  for (const llm::ToolDefinition& definition : definitions) names += (names.empty() ? "" : ",") + definition.name;
  return names;
}

bool Contains(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

}  // namespace

TEST(ToolTable, TheDefinitionsComeInTheOrderTheToolsWereAdded) {
  tools::ToolTable table;
  const auto nothing = [](const Json&) -> boost::asio::awaitable<tools::ToolResult> { co_return tools::ToolResult{"", false}; };
  table.Add({"second", "d", core::json::Object()}, nothing);
  table.Add({"first", "d", core::json::Object()}, nothing);
  EXPECT_EQ(Names(table.Definitions()), "second,first");
}

TEST(ToolTable, AKnownToolIsRunWithTheArgumentsAndItsResultComesBack) {
  tools::ToolTable table;
  table.Add({"echo", "d", core::json::Object()}, [](const Json& arguments) -> boost::asio::awaitable<tools::ToolResult> {
    co_return tools::ToolResult{"got " + core::json::Dump(arguments), false};
  });
  const tools::ToolResult result = RunTool(table, Call("echo", Json{{"x", 1}}));
  EXPECT_EQ(result.text, "got {\"x\":1}");
  EXPECT_FALSE(result.is_error);
}

TEST(ToolTable, AnUnknownToolIsAnErrorResultThatNamesItAndTheKnownOnes) {
  tools::ToolTable table = Toys();
  const tools::ToolResult result = RunTool(table, Call("nope", core::json::Object()));
  EXPECT_TRUE(result.is_error);
  EXPECT_TRUE(Contains(result.text, "nope"));
  EXPECT_TRUE(Contains(result.text, "add"));
  EXPECT_TRUE(Contains(result.text, "sleep"));
}

TEST(ToolTable, ArgumentsThatWereNotJsonAreAnErrorResultAndTheToolIsNotCalled) {
  bool called = false;
  tools::ToolTable table;
  table.Add({"t", "d", core::json::Object()}, [&called](const Json&) -> boost::asio::awaitable<tools::ToolResult> {
    called = true;
    co_return tools::ToolResult{"", false};
  });
  llm::ToolCallBlock call = Call("t", Json(nullptr));
  call.arguments_text = "{oops";
  const tools::ToolResult result = RunTool(table, call);
  EXPECT_TRUE(result.is_error);
  EXPECT_TRUE(Contains(result.text, "not valid JSON"));
  EXPECT_TRUE(Contains(result.text, "{oops"));
  EXPECT_FALSE(called);
}

TEST(ToolTable, AToolThatThrowsIsAnErrorResultWithTheMessage) {
  tools::ToolTable table;
  table.Add({"boom", "d", core::json::Object()}, [](const Json&) -> boost::asio::awaitable<tools::ToolResult> {
    throw std::runtime_error("it broke");
    co_return tools::ToolResult{};
  });
  const tools::ToolResult result = RunTool(table, Call("boom", core::json::Object()));
  EXPECT_TRUE(result.is_error);
  EXPECT_TRUE(Contains(result.text, "it broke"));
}

TEST(ToolTable, ACancellationIsNotSwallowed) {
  tools::ToolTable table;
  table.Add({"cancelled", "d", core::json::Object()}, [](const Json&) -> boost::asio::awaitable<tools::ToolResult> {
    throw boost::system::system_error(boost::asio::error::operation_aborted);
    co_return tools::ToolResult{};
  });
  const llm::ToolCallBlock call = Call("cancelled", core::json::Object());
  EXPECT_THROW(RunTool(table, call), boost::system::system_error);
}

TEST(ToyTools, AddAddsWholeNumbersAndFractions) {
  tools::ToolTable table = Toys();
  const struct {
    Json arguments;
    const char* expected;
  } cases[] = {{Json{{"a", 2}, {"b", 3}}, "5"},
               {Json{{"a", -4}, {"b", 1}}, "-3"},
               {Json{{"a", 0.5}, {"b", 0.25}}, "0.75"},
               {Json{{"a", 1}, {"b", 0.5}}, "1.5"},
               {Json{{"a", 0}, {"b", 0}}, "0"}};
  for (const auto& test : cases) {
    const tools::ToolResult result = RunTool(table, Call("add", test.arguments));
    EXPECT_FALSE(result.is_error) << core::json::Dump(test.arguments);
    EXPECT_EQ(result.text, test.expected) << core::json::Dump(test.arguments);
  }
}

TEST(ToyTools, AddSaysWhatIsWrongWithItsArguments) {
  tools::ToolTable table = Toys();
  const tools::ToolResult missing = RunTool(table, Call("add", Json{{"a", 1}}));
  EXPECT_TRUE(missing.is_error);
  EXPECT_TRUE(Contains(missing.text, "b"));

  const tools::ToolResult text = RunTool(table, Call("add", Json{{"a", "one"}, {"b", 2}}));
  EXPECT_TRUE(text.is_error);
  EXPECT_TRUE(Contains(text.text, "a"));
  EXPECT_TRUE(Contains(text.text, "number"));

  const tools::ToolResult not_an_object = RunTool(table, Call("add", core::json::Array({1, 2})));
  EXPECT_TRUE(not_an_object.is_error);
  EXPECT_TRUE(Contains(not_an_object.text, "object"));
}

TEST(ToyTools, AddDoesNotOverflow) {
  tools::ToolTable table = Toys();
  const tools::ToolResult result = RunTool(table, Call("add", Json{{"a", 9223372036854775807LL}, {"b", 1}}));
  EXPECT_FALSE(result.is_error);  // a number came back, whatever its last digits
  EXPECT_FALSE(result.text.empty());
}

TEST(ToyTools, AddDoesNotWrapAroundForNumbersAboveTheSignedRange) {
  tools::ToolTable table = Toys();
  const tools::ToolResult result = RunTool(table, Call("add", Json{{"a", 9223372036854775808ULL}, {"b", 0}}));
  EXPECT_FALSE(result.is_error);
  EXPECT_EQ(result.text, "9223372036854775808");  // 2^63, not a negative number
}

TEST(ToyTools, SleepWaitsAndSaysHowLong) {
  tools::ToolTable table = Toys();
  const auto start = std::chrono::steady_clock::now();
  const tools::ToolResult result = RunTool(table, Call("sleep", Json{{"ms", 30}}));
  EXPECT_FALSE(result.is_error);
  EXPECT_EQ(result.text, "slept 30 ms");
  EXPECT_GE(std::chrono::steady_clock::now() - start, 30ms);
}

TEST(ToyTools, SleepRejectsWhatItCannotDo) {
  tools::ToolTable table = Toys();
  for (const Json& arguments : {Json{{"ms", -1}}, Json{{"ms", 60001}}, core::json::Object(), Json{{"ms", "soon"}}, Json{{"ms", 1.5}}}) {
    const tools::ToolResult result = RunTool(table, Call("sleep", arguments));
    EXPECT_TRUE(result.is_error) << core::json::Dump(arguments);
    EXPECT_TRUE(Contains(result.text, "ms")) << result.text;
  }
}

TEST(ToyTools, ASleepThatIsCancelledEndsAtOnce) {
  tools::ToolTable table = Toys();
  boost::asio::io_context io;
  boost::asio::cancellation_signal signal;
  const llm::ToolCallBlock call = Call("sleep", Json{{"ms", 5000}});
  auto result = boost::asio::co_spawn(io, table.Run(call), boost::asio::bind_cancellation_slot(signal.slot(), boost::asio::use_future));
  boost::asio::steady_timer stop(io, 50ms);
  stop.async_wait([&signal](const boost::system::error_code&) { signal.emit(boost::asio::cancellation_type::terminal); });

  const auto start = std::chrono::steady_clock::now();
  io.run();
  EXPECT_LT(std::chrono::steady_clock::now() - start, 2s);
  EXPECT_THROW(result.get(), boost::system::system_error);
}

TEST(ToyTools, TheDefinitionsAreSchemas) {
  tools::ToolTable table = Toys();
  const auto definitions = table.Definitions();
  EXPECT_EQ(Names(definitions), "add,sleep");
  for (const llm::ToolDefinition& definition : definitions) {
    EXPECT_FALSE(definition.description.empty()) << definition.name;
    EXPECT_EQ(definition.parameters["type"], "object") << definition.name;
    EXPECT_TRUE(definition.parameters.contains("properties")) << definition.name;
    EXPECT_TRUE(definition.parameters.contains("required")) << definition.name;
  }
}
