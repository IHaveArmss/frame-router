#include "frame_router/crc.hpp"

#include <array>
#include <cstring>
#include <string_view>

#include <gtest/gtest.h>

namespace frame_router {
namespace {

TEST(CrcTest, Crc16MatchesCanonicalCheckVector) {
  constexpr std::string_view kInput = "123456789";
  std::array<std::byte, 9> bytes{};
  std::memcpy(bytes.data(), kInput.data(), bytes.size());
  EXPECT_EQ(ComputeCrc16(bytes), 0x29B1u);
}

TEST(CrcTest, Crc32MatchesIeeeCheckVector) {
  constexpr std::string_view kInput = "123456789";
  std::array<std::byte, 9> bytes{};
  std::memcpy(bytes.data(), kInput.data(), bytes.size());
  EXPECT_EQ(ComputeCrc32(bytes), 0xCBF43926u);
}

}  // namespace
}  // namespace frame_router
