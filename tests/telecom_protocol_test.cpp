#include "frame_router/telecom_protocol.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

namespace frame_router {
namespace {

std::vector<std::byte> BuildTelecomWireFrame(uint8_t protocol_id,
                                             uint8_t priority,
                                             uint32_t stream_id,
                                             std::span<const std::byte> payload) {
  std::vector<std::byte> out;
  auto push_u16 = [&](uint16_t v) {
    out.push_back(static_cast<std::byte>(v & 0xFFu));
    out.push_back(static_cast<std::byte>((v >> 8) & 0xFFu));
  };
  auto push_u32 = [&](uint32_t v) {
    for (int i = 0; i < 4; ++i) {
      out.push_back(static_cast<std::byte>((v >> (i * 8)) & 0xFFu));
    }
  };
  push_u16(kTelecomMagic);
  out.push_back(static_cast<std::byte>(protocol_id));
  out.push_back(static_cast<std::byte>(priority));
  push_u32(stream_id);
  push_u16(static_cast<uint16_t>(payload.size()));
  out.insert(out.end(), payload.begin(), payload.end());
  push_u32(ComputeCrc32(out));
  return out;
}

TEST(TelecomProtocolTest, ParsesValidFrameAndRejectsCorruption) {
  const std::array<std::byte, 4> payload{
      std::byte{0x11}, std::byte{0x22}, std::byte{0x33}, std::byte{0x44}};
  auto wire = BuildTelecomWireFrame(3, 1, 0x12345678u, payload);

  const auto ok = ParseTelecomFrame(wire);
  ASSERT_TRUE(ok.ok());
  EXPECT_EQ(ok.frame.protocol_id, 3u);
  EXPECT_EQ(ok.frame.priority, 1u);
  EXPECT_EQ(ok.frame.stream_id, 0x12345678u);
  EXPECT_EQ(ok.frame.payload_len, 4u);

  wire[11] ^= std::byte{0x01};
  EXPECT_EQ(ParseTelecomFrame(wire).error, TelecomError::kCrcMismatch);

  wire[0] = std::byte{0x00};
  EXPECT_EQ(ParseTelecomFrame(wire).error, TelecomError::kInvalidMagic);
}

}  // namespace
}  // namespace frame_router
