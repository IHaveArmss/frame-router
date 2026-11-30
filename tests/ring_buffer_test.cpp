#include "frame_router/ring_buffer.hpp"

#include <thread>
#include <vector>

#include <gtest/gtest.h>

namespace frame_router {
namespace {

TEST(RingBufferTest, WrapAroundAndFullRejection) {
  BoundedRingBuffer<int, 4> rb;
  for (int cycle = 0; cycle < 4; ++cycle) {
    for (int i = 0; i < 4; ++i) {
      EXPECT_TRUE(rb.TryPush(cycle * 10 + i));
    }
    EXPECT_FALSE(rb.TryPush(999));
    for (int i = 0; i < 4; ++i) {
      EXPECT_EQ(rb.PopBlocking(), cycle * 10 + i);
    }
  }
}

TEST(RingBufferTest, ConcurrentDrainPreservesAllItems) {
  constexpr int kCount = 10000;
  BoundedRingBuffer<int, 64> rb;
  std::vector<int> out;
  out.reserve(kCount);

  std::jthread consumer([&]() {
    while (auto v = rb.PopBlocking()) {
      out.push_back(*v);
    }
  });
  std::jthread producer([&]() {
    for (int i = 0; i < kCount; ++i) {
      EXPECT_TRUE(rb.PushBlocking(i));
    }
    rb.Close();
  });

  producer.join();
  consumer.join();
  ASSERT_EQ(out.size(), static_cast<std::size_t>(kCount));
  for (int i = 0; i < kCount; ++i) {
    EXPECT_EQ(out[static_cast<std::size_t>(i)], i);
  }
}

}  // namespace
}  // namespace frame_router
