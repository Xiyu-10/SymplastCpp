#include <gtest/gtest.h>
#include <string>
#include <symplast/url.hpp>

TEST(SYMPLAST_URL, parse) {
  std::string urlStr =
      "http://test.localhost:8080/symplast?version=0.1.0#fragment";
  symplast::URL url{urlStr};
  EXPECT_EQ(url.scheme, "http");
  EXPECT_EQ(url.host, "test.localhost");
  EXPECT_EQ(url.port, "8080");
  EXPECT_EQ(url.path, "/symplast");
  EXPECT_EQ(url.query, "version=0.1.0");
  EXPECT_EQ(url.fragment, "fragment");
  EXPECT_EQ(url.toString(), urlStr);
}