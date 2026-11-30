# AGENTS.md — Engineering Rules for `frame-router`

`frame-router` is a reusable Modern C++20 zero-allocation framing, checksum, and bounded ring-buffer **Bazel Bzlmod module** (`@frame_router`), plus a flag-driven CLI supporting both generic stream routing and the original telecom (`0xABCD` + CRC-32) packet plane.

## Non-Negotiable Invariants
1. **Zero Heap Allocations on Hot Paths**: `std::span<const std::byte>` views and fixed-capacity `std::array` ring buffers only.
2. **Cross-Platform C++20**: Compiles cleanly on macOS and Linux with `-std=c++20 -Wall -Wextra -Wpedantic -Werror`.
3. **ASan Clean**: All targets must pass `bazel test --config=asan //...` (and `--config=asan-linux` on CI).
4. **Stable Public Module API**: Downstream Bazel consumers (such as `telemetry-core`) depend on `@frame_router//:crc` and `@frame_router//:ring_buffer`. Never break header paths (`frame_router/crc.hpp`, `frame_router/ring_buffer.hpp`) without updating `specs/00-architecture.md`.
