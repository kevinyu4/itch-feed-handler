#include "net/framing.hpp"

#include <gtest/gtest.h>

#include <cstddef>
#include <initializer_list>
#include <span>
#include <vector>

namespace {

using net::FrameError;
using net::read_frame;

std::vector<std::byte> bytes(std::initializer_list<int> values) {
  std::vector<std::byte> out;
  for (const int value : values) {
    out.push_back(static_cast<std::byte>(value));
  }
  return out;
}

TEST(ReadFrame, WalksFramesWithBigEndianLengths) {
  auto data = bytes(
      {0x00, 0x0C, 'S', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x01, 0x00, 'A'});
  data.resize(data.size() + 255);
  const std::span<const std::byte> all(data);

  const auto first = read_frame(all);
  ASSERT_TRUE(first.has_value());
  EXPECT_EQ(first->payload.data(), data.data() + 2);
  EXPECT_EQ(first->payload.size(), 12U);
  EXPECT_EQ(first->wire_size, 14U);

  const auto second = read_frame(all.subspan(first->wire_size));
  ASSERT_TRUE(second.has_value());
  EXPECT_EQ(second->payload.data(), data.data() + 16);
  EXPECT_EQ(second->payload.size(), 256U);
  EXPECT_EQ(second->wire_size, 258U);
}

TEST(ReadFrame, RejectsMalformedInput) {
  struct MalformedCase {
    const char* name;
    std::vector<std::byte> data;
    FrameError expected;
  };
  const std::vector<MalformedCase> cases = {
      {.name = "truncated length",
       .data = bytes({0x00}),
       .expected = FrameError::TruncatedLength},
      {.name = "body one byte short",
       .data = bytes({0x00, 0x0C, 'S', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}),
       .expected = FrameError::TruncatedBody},
      {.name = "zero length",
       .data = bytes({0x00, 0x00}),
       .expected = FrameError::EmptyMessage},
  };

  for (const auto& c : cases) {
    SCOPED_TRACE(c.name);
    const auto result = read_frame(c.data);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), c.expected);
  }
}

}  // namespace
