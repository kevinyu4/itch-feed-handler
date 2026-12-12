#include "itch/framing.hpp"

#include <bit>
#include <cstring>

namespace itch {

static_assert(std::endian::native == std::endian::little,
              "read_frame byte-swaps the big-endian length unconditionally");

std::expected<Frame, FrameError> read_frame(std::span<const std::byte> data,
                                            std::size_t offset) noexcept {
  constexpr std::size_t kLengthSize = sizeof(std::uint16_t);
  const auto remaining = data.subspan(offset);
  if (remaining.size() < kLengthSize) {
    return std::unexpected(FrameError::TruncatedLength);
  }

  std::uint16_t length = 0;
  std::memcpy(&length, remaining.data(), kLengthSize);
  length = std::byteswap(length);

  if (length == 0) {
    return std::unexpected(FrameError::EmptyMessage);
  }
  if (remaining.size() - kLengthSize < length) {
    return std::unexpected(FrameError::TruncatedBody);
  }
  return Frame{
      .payload = remaining.subspan(kLengthSize, length),
      .next_offset = offset + kLengthSize + length,
  };
}

}  // namespace itch
