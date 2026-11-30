#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace frame_router {

namespace detail {

constexpr std::array<uint16_t, 256> BuildCrc16CcittTable() noexcept {
  std::array<uint16_t, 256> table{};
  constexpr uint16_t kPoly = 0x1021u;
  for (uint16_t i = 0; i < 256; ++i) {
    uint16_t crc = static_cast<uint16_t>(i << 8);
    for (int bit = 0; bit < 8; ++bit) {
      if ((crc & 0x8000u) != 0u) {
        crc = static_cast<uint16_t>((crc << 1) ^ kPoly);
      } else {
        crc = static_cast<uint16_t>(crc << 1);
      }
    }
    table[i] = crc;
  }
  return table;
}

constexpr std::array<uint32_t, 256> BuildCrc32IeeeTable() noexcept {
  std::array<uint32_t, 256> table{};
  constexpr uint32_t kPoly = 0xEDB88320u;
  for (uint32_t i = 0; i < 256; ++i) {
    uint32_t crc = i;
    for (int bit = 0; bit < 8; ++bit) {
      if ((crc & 1u) != 0u) {
        crc = (crc >> 1) ^ kPoly;
      } else {
        crc >>= 1;
      }
    }
    table[i] = crc;
  }
  return table;
}

inline constexpr std::array<uint16_t, 256> kCrc16Table = BuildCrc16CcittTable();
inline constexpr std::array<uint32_t, 256> kCrc32Table = BuildCrc32IeeeTable();

}  // namespace detail

// CRC-16/CCITT-FALSE: poly=0x1021, init=0xFFFF, check("123456789") == 0x29B1.
constexpr uint16_t ComputeCrc16(std::span<const std::byte> data) noexcept {
  uint16_t crc = 0xFFFFu;
  for (const std::byte b : data) {
    const auto idx = static_cast<uint8_t>((crc >> 8) ^ std::to_integer<uint8_t>(b));
    crc = static_cast<uint16_t>((crc << 8) ^ detail::kCrc16Table[idx]);
  }
  return crc;
}

// IEEE 802.3 CRC-32: poly=0xEDB88320, init=0xFFFFFFFF, xorout=0xFFFFFFFF,
// check("123456789") == 0xCBF43926.
constexpr uint32_t ComputeCrc32(std::span<const std::byte> data) noexcept {
  uint32_t crc = 0xFFFFFFFFu;
  for (const std::byte b : data) {
    const auto idx = static_cast<uint8_t>((crc ^ std::to_integer<uint8_t>(b)) & 0xFFu);
    crc = (crc >> 8) ^ detail::kCrc32Table[idx];
  }
  return ~crc;
}

}  // namespace frame_router
