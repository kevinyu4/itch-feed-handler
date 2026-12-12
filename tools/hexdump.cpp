#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cerrno>
#include <charconv>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <optional>
#include <print>
#include <ranges>
#include <span>
#include <string_view>

#include "itch/framing.hpp"

namespace {

std::string_view describe(itch::FrameError error) {
  switch (error) {
    case itch::FrameError::TruncatedLength:
      return "truncated length prefix";
    case itch::FrameError::TruncatedBody:
      return "truncated message body";
    case itch::FrameError::EmptyMessage:
      return "zero-length message";
  }
  return "unknown framing error";
}

void print_message(std::size_t index, std::size_t offset,
                   std::span<const std::byte> payload) {
  std::println("#{}  offset={}  len={}  type={}", index, offset, payload.size(),
               static_cast<char>(payload.front()));
  constexpr std::size_t kBytesPerRow = 16;
  for (const auto row : payload | std::views::chunk(kBytesPerRow)) {
    std::print("   ");
    for (const std::byte byte : row) {
      std::print(" {:02x}", std::to_integer<unsigned>(byte));
    }
    std::println();
  }
}

struct Options {
  const char* path = nullptr;
  std::size_t count = 20;
};

std::optional<Options> parse_options(std::span<char*> args) {
  if (args.size() != 2 && args.size() != 3) {
    std::println(stderr, "usage: hexdump <itch-file> [count]");
    return std::nullopt;
  }
  Options options{.path = args[1]};
  if (args.size() == 3) {
    const std::string_view text = args[2];
    const auto [end, error] =
        std::from_chars(text.data(), text.data() + text.size(), options.count);
    if (error != std::errc{} || end != text.data() + text.size()) {
      std::println(stderr, "hexdump: count must be a number, got {}", text);
      return std::nullopt;
    }
  }
  return options;
}

class FileDescriptor {
 public:
  explicit FileDescriptor(int fd) : fd_(fd) {}
  ~FileDescriptor() {
    if (fd_ >= 0) {
      close(fd_);
    }
  }
  FileDescriptor(const FileDescriptor&) = delete;
  FileDescriptor& operator=(const FileDescriptor&) = delete;

  [[nodiscard]] int get() const { return fd_; }

 private:
  int fd_;
};

// The mapping is never unmapped: it lives until the process exits.
std::optional<std::span<const std::byte>> map_file(const char* path) {
  const FileDescriptor fd(open(path, O_RDONLY));
  struct stat info{};
  if (fd.get() < 0 || fstat(fd.get(), &info) != 0) {
    std::println(stderr, "hexdump: {}: {}", path, std::strerror(errno));
    return std::nullopt;
  }
  const auto size = static_cast<std::size_t>(info.st_size);
  if (size == 0) {
    return std::span<const std::byte>{};
  }
  void* mapping = mmap(nullptr, size, PROT_READ, MAP_PRIVATE, fd.get(), 0);
  if (mapping == MAP_FAILED) {
    std::println(stderr, "hexdump: {}: {}", path, std::strerror(errno));
    return std::nullopt;
  }
  return std::span(static_cast<const std::byte*>(mapping), size);
}

bool dump_messages(std::span<const std::byte> data, std::size_t count) {
  std::size_t offset = 0;
  for (std::size_t index = 1; index <= count && offset < data.size(); ++index) {
    const auto frame = itch::read_frame(data, offset);
    if (!frame) {
      std::println(stderr, "hexdump: {} at offset {}", describe(frame.error()),
                   offset);
      return false;
    }
    print_message(index, offset, frame->payload);
    offset = frame->next_offset;
  }
  return true;
}

}  // namespace

// If writing the output fails, terminating is the right outcome for a
// command-line tool.
// NOLINTNEXTLINE(bugprone-exception-escape)
int main(int argc, char** argv) {
  const auto options =
      parse_options(std::span(argv, static_cast<std::size_t>(argc)));
  if (!options) {
    return 2;
  }
  const auto data = map_file(options->path);
  if (!data) {
    return 1;
  }
  return dump_messages(*data, options->count) ? 0 : 1;
}
