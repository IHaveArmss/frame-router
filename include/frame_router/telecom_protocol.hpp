#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "frame_router/crc.hpp"

namespace frame_router {

inline constexpr uint16_t kTelecomMagic = 0xABCDu;
inline constexpr std::size_t kTelecomHeaderBytes = 10;
inline constexpr std::size_t kTelecomCrcBytes = 4;
inline constexpr std::size_t kTelecomMaxPayloadBytes = 256;

enum class TelecomError : uint8_t {
  kNone = 0,
  kTruncatedHeader,
  kInvalidMagic,
  kInvalidPayloadLength,
  kTruncatedFrame,
  kCrcMismatch,
};

struct TelecomFrame {
  uint8_t protocol_id{0};
  uint8_t priority{0};
  uint32_t stream_id{0};
  uint16_t payload_len{0};
  std::array<std::byte, kTelecomMaxPayloadBytes> payload{};
};

struct TelecomParseResult {
  TelecomError error{TelecomError::kNone};
  std::size_t bytes_consumed{0};
  TelecomFrame frame{};

  [[nodiscard]] constexpr bool ok() const noexcept { return error == TelecomError::kNone; }
};

namespace detail {

constexpr uint16_t ReadU16LE(std::span<const std::byte> b, std::size_t off) noexcept {
  return static_cast<uint16_t>(std::to_integer<uint16_t>(b[off]) |
                               (std::to_integer<uint16_t>(b[off + 1]) << 8));
}

constexpr uint32_t ReadU32LE(std::span<const std::byte> b, std::size_t off) noexcept {
  return static_cast<uint32_t>(std::to_integer<uint32_t>(b[off])) |
         (static_cast<uint32_t>(std::to_integer<uint32_t>(b[off + 1])) << 8) |
         (static_cast<uint32_t>(std::to_integer<uint32_t>(b[off + 2])) << 16) |
         (static_cast<uint32_t>(std::to_integer<uint32_t>(b[off + 3])) << 24);
}

}  // namespace detail

// Zero-allocation parser for 0xABCD telecom baseband frames with trailing CRC-32.
[[nodiscard]] inline TelecomParseResult ParseTelecomFrame(
    std::span<const std::byte> buffer) noexcept {
  TelecomParseResult res{};
  if (buffer.size() < kTelecomHeaderBytes + kTelecomCrcBytes) {
    res.error = TelecomError::kTruncatedHeader;
    return res;
  }
  if (detail::ReadU16LE(buffer, 0) != kTelecomMagic) {
    res.error = TelecomError::kInvalidMagic;
    return res;
  }
  const uint16_t payload_len = detail::ReadU16LE(buffer, 8);
  if (payload_len == 0 || payload_len > kTelecomMaxPayloadBytes) {
    res.error = TelecomError::kInvalidPayloadLength;
    return res;
  }
  const std::size_t total_len = kTelecomHeaderBytes + payload_len + kTelecomCrcBytes;
  if (buffer.size() < total_len) {
    res.error = TelecomError::kTruncatedFrame;
    return res;
  }
  const std::size_t crc_off = kTelecomHeaderBytes + payload_len;
  const uint32_t wire_crc = detail::ReadU32LE(buffer, crc_off);
  if (ComputeCrc32(buffer.subspan(0, crc_off)) != wire_crc) {
    res.error = TelecomError::kCrcMismatch;
    return res;
  }

  res.error = TelecomError::kNone;
  res.bytes_consumed = total_len;
  res.frame.protocol_id = std::to_integer<uint8_t>(buffer[2]);
  res.frame.priority = std::to_integer<uint8_t>(buffer[3]);
  res.frame.stream_id = detail::ReadU32LE(buffer, 4);
  res.frame.payload_len = payload_len;
  for (std::size_t i = 0; i < payload_len; ++i) {
    res.frame.payload[i] = buffer[kTelecomHeaderBytes + i];
  }
  return res;
}

}  // namespace frame_router
