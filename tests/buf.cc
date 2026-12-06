#include "gtest/gtest.h"
#include <iostream>
#include <symplast/base64.hpp>
#include <symplast/symbuf/symbuf.hpp>

TEST(SYMPLAST_BUF, encodeCall) {
  auto encoded = symplast::symbuf::encodeCall(
      "hello", {1, "test", "中文", symplast::symbuf::Value::Array{1, 2, 3},
                symplast::symbuf::Value::Object{{"key", "value"}}});
  auto s = symplast::base64::encode(encoded.data);
  auto ws = symplast::base64::encode_w(encoded.data);
  GTEST_LOG_(INFO) << "result:" << s;
  std::wcout << L"wstring result:" << ws << std::endl;
  GTEST_LOG_(INFO) << "callID:" << encoded.uniqueId;
}

TEST(SYMPLAST_BUF, decodeCall) {
  auto raw = symplast::base64::decode(
      "ABQAAAAtNzM0NDY5ODkyODY0MzcwMjc4NAUAAABoZWxsbwUAAAADAAAAAAAA8D8EBAAAAHRl"
      "c3QEBgAAAOS4reaWhwYDAAAAAwAAAAAAAPA/"
      "AwAAAAAAAABAAwAAAAAAAAhABwEAAAADAAAAa2V5BAUAAAB2YWx1ZQ==");
  auto decoded = symplast::symbuf::decode(raw.data(), raw.size());
  if (decoded.index() == 0) {
    auto info = std::get<symplast::symbuf::CallInfo>(decoded);
    // EXPECT_EQ(info.id, -7344852258976169984);
    EXPECT_EQ(info.funcName, "hello");
  }
}