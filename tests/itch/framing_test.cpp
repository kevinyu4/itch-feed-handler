#include "itch/framing.hpp"

#include <gtest/gtest.h>

#include <cstddef>
#include <initializer_list>
#include <vector>

namespace {

using itch::FrameError;
using itch::read_frame;

std::vector<std::byte> bytes(std::initializer_list<int> values) {
  std::vector<std::byte> out;
  for (const int value : values) {
    out.push_back(static_cast<std::byte>(value));
  }
  return out;
}

std::vector<std::byte> system_event_followed_by(
    std::initializer_list<int> tail) {
  auto out = bytes({0x00, 0x0C, 'S'});
  out.resize(14);
  const auto tail_bytes = bytes(tail);
  out.insert(out.end(), tail_bytes.begin(), tail_bytes.end());
  return out;
}

TEST(ReadFrame, WalksConsecutiveMessages) {
  // A length of 256 (01 00) reads as 1 if the byte order is wrong.
  auto data = system_event_followed_by({0x01, 0x00, 'A'});
  data.resize(data.size() + 255);

  const auto first = read_frame(data, 0);
  ASSERT_TRUE(first.has_value());
  EXPECT_EQ(first->payload.data(), data.data() + 2);
  EXPECT_EQ(first->payload.size(), 12U);
  EXPECT_EQ(first->next_offset, 14U);

  const auto second = read_frame(data, first->next_offset);
  ASSERT_TRUE(second.has_value());
  EXPECT_EQ(second->payload.data(), data.data() + 16);
  EXPECT_EQ(second->payload.size(), 256U);
  EXPECT_EQ(second->next_offset, data.size());
}

struct MalformedCase {
  const char* name;
  std::vector<std::byte> data;
  std::size_t offset;
  FrameError expected;
};

TEST(ReadFrame, RejectsMalformedInput) {
  // Truncations sit after a valid frame so a bounds check that ignores the
  // offset fails here instead of passing.
  const std::vector<MalformedCase> cases = {
      {.name = "truncated length",
       .data = system_event_followed_by({0x00}),
       .offset = 14,
       .expected = FrameError::TruncatedLength},
      {.name = "truncated body",
       .data = system_event_followed_by({0x00, 0x0C, 'S', 0, 0, 0, 0}),
       .offset = 14,
       .expected = FrameError::TruncatedBody},
      {.name = "zero length",
       .data = bytes({0x00, 0x00}),
       .offset = 0,
       .expected = FrameError::EmptyMessage},
  };

  for (const auto& c : cases) {
    SCOPED_TRACE(c.name);
    const auto result = read_frame(c.data, c.offset);
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), c.expected);
  }
}

}  // namespace
