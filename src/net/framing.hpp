#pragma once

#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <expected>
#include <span>

namespace net {

struct Frame {
  std::span<const std::byte> payload;
  std::size_t wire_size;
};

enum class FrameError : std::uint8_t {
  TruncatedLength,
  TruncatedBody,
  EmptyMessage,
};

static_assert(std::endian::native == std::endian::little,
              "read_frame byte-swaps the big-endian length unconditionally");

// Nasdaq sample files and MoldUDP64 message blocks prefix each message with a
// 2-byte big-endian length.
[[nodiscard]] inline std::expected<Frame, FrameError> read_frame(
    std::span<const std::byte> data) noexcept {
  constexpr std::size_t kLengthSize = sizeof(std::uint16_t);
  if (data.size() < kLengthSize) {
    return std::unexpected(FrameError::TruncatedLength);
  }

  std::uint16_t length = 0;
  std::memcpy(&length, data.data(), kLengthSize);
  length = std::byteswap(length);

  if (length == 0) {
    return std::unexpected(FrameError::EmptyMessage);
  }
  if (data.size() - kLengthSize < length) {
    return std::unexpected(FrameError::TruncatedBody);
  }
  return Frame{
      .payload = data.subspan(kLengthSize, length),
      .wire_size = kLengthSize + length,
  };
}

}  // namespace net
