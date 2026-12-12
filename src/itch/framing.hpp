#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>

namespace itch {

struct Frame {
  std::span<const std::byte> payload;
  std::size_t next_offset;
};

enum class FrameError : std::uint8_t {
  TruncatedLength,
  TruncatedBody,
  EmptyMessage,
};

// Nasdaq sample files and MoldUDP64 message blocks prefix each message with a
// 2-byte big-endian length.
// Precondition: offset < data.size().
[[nodiscard]] std::expected<Frame, FrameError> read_frame(
    std::span<const std::byte> data, std::size_t offset) noexcept;

}  // namespace itch
