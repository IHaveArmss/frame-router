# 00 — `frame-router` Architecture & Bazel Module Contract

## 1. Purpose & Dual Role

`frame-router` serves two connected roles:
1. **Reusable C++20 Bazel Bzlmod Library (`@frame_router`)**: Exports zero-allocation concurrency and checksum primitives (`//:ring_buffer`, `//:crc`) consumed by downstream projects such as `telemetry-core` (UTAC 2027 ADAS SIL bench).
2. **Flag-Driven Packet Router CLI (`//:frame_router_cli`)**:
   - `--mode=telecom`: Parses and routes `0xABCD` telecom baseband frames (`protocol_id`, `priority`, `stream_id`, CRC-32) matching the original dual-stack router specification.
   - `--mode=generic`: Exercises the bounded ring buffer and CRC-16/CRC-32 checksum pipeline for standalone verification.

## 2. Architecture

```text
  Downstream Consumers (e.g. telemetry-core via Bazel Bzlmod git_override)
         │
         ├── #include "frame_router/crc.hpp"          (@frame_router//:crc)
         ├── #include "frame_router/ring_buffer.hpp"  (@frame_router//:ring_buffer)
         └── #include "frame_router/telecom_protocol.hpp" (@frame_router//:telecom_protocol)
```

## 3. Repository Layout

```text
frame-router/
├── MODULE.bazel                      # Bzlmod root: module(name = "frame_router")
├── BUILD.bazel                       # Public library & CLI targets
├── .bazelversion / .bazelrc          # Bazel 8.4.2, C++20, --config=asan
├── AGENTS.md / CLAUDE.md             # AI agent workflow rules
├── specs/00-architecture.md          # Architecture & API contract
├── include/frame_router/
│   ├── crc.hpp                       # constexpr CRC-16/CCITT-FALSE & IEEE CRC-32
│   ├── ring_buffer.hpp               # Fixed-capacity thread-safe BoundedRingBuffer<T, N>
│   └── telecom_protocol.hpp          # 0xABCD telecom header + CRC-32 parser
├── src/
│   └── main.cpp                      # Flag-driven CLI (--mode=telecom | --mode=generic)
├── tests/
│   ├── BUILD.bazel
│   ├── crc_test.cpp
│   ├── ring_buffer_test.cpp
│   └── telecom_protocol_test.cpp
└── .github/workflows/ci.yml          # Linux Bazel + ASan/LSan CI
```

## 4. Public API Guarantees

- `frame_router::ComputeCrc16(std::span<const std::byte>)`: CRC-16/CCITT-FALSE (`0x1021`, init `0xFFFF`, `"123456789" == 0x29B1`).
- `frame_router::ComputeCrc32(std::span<const std::byte>)`: IEEE 802.3 CRC-32 (`0xEDB88320`, `"123456789" == 0xCBF43926`).
- `frame_router::BoundedRingBuffer<T, Capacity>`: Fixed-capacity `std::array` ring buffer with `TryPush`, `PushBlocking`, `PopBlocking`, and drain-on-`Close()`.
- `frame_router::ParseTelecomFrame(std::span<const std::byte>)`: Zero-alloc parser for `0xABCD` telecom frames (`10`-byte header + payload + `4`-byte CRC-32).
