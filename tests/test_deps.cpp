#include <string>

#include <CLI/CLI.hpp>
#include <gtest/gtest.h>

#include "app/net_probe.h"

TEST(Deps, CurlReportsItsVersion) {
  EXPECT_EQ(app::CurlVersion().rfind("libcurl/", 0), 0u);
}

TEST(Deps, JsonRoundTripIsCompact) {
  EXPECT_EQ(app::JsonRoundTrip("{ \"a\" : [1, 2] }"), std::string("{\"a\":[1,2]}"));
}

TEST(Deps, CliParsesAnOption) {
  EXPECT_EQ(app::NameFromArgs({"--name", "Ada"}), "Ada");
  EXPECT_EQ(app::NameFromArgs({}), "");
}

TEST(Deps, CliRejectsAnUnknownOption) {
  EXPECT_THROW(app::NameFromArgs({"--bogus"}), CLI::ParseError);
}
