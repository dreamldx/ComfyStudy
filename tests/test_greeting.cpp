#include <string>

#include <gtest/gtest.h>

#include "app/greeting.h"
#include "app/version.h"

TEST(Greeting, ContainsNameAndVersion) {
  EXPECT_EQ(app::Greeting(), std::string("ComfyStudy ") + COMFYSTUDY_VERSION);
}

TEST(Greeting, IsNotEmpty) {
  EXPECT_FALSE(app::Greeting().empty());
}