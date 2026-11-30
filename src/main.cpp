#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#include "frame_router/crc.hpp"
#include "frame_router/ring_buffer.hpp"
#include "frame_router/telecom_protocol.hpp"

namespace {

void PrintUsage() {
  std::cerr << "Usage: frame_router_cli --mode=<telecom|generic> [--input <file.bin>]\n";
}

int RunTelecomMode(const std::string& input_path) {
  std::ifstream in(input_path, std::ios::binary | std::ios::ate);
  if (!in) {
    std::cerr << "Error: cannot open " << input_path << "\n";
    return 1;
  }
  const std::streamsize sz = in.tellg();
  in.seekg(0, std::ios::beg);
  std::vector<std::byte> data(static_cast<std::size_t>(sz > 0 ? sz : 0));
  if (sz > 0 && !in.read(reinterpret_cast<char*>(data.data()), sz)) {
    return 1;
  }

  frame_router::BoundedRingBuffer<frame_router::TelecomFrame, 64> queue;
  uint64_t routed = 0;
  uint64_t rejected = 0;

  std::jthread worker([&]() {
    while (auto frame = queue.PopBlocking()) {
      std::cout << "{\"protocol_id\":" << static_cast<unsigned>(frame->protocol_id)
                << ",\"priority\":" << static_cast<unsigned>(frame->priority)
                << ",\"stream_id\":" << frame->stream_id
                << ",\"payload_len\":" << frame->payload_len << "}\n";
      ++routed;
    }
  });

  std::size_t off = 0;
  while (off < data.size()) {
    const auto res = frame_router::ParseTelecomFrame(std::span<const std::byte>(data).subspan(off));
    if (res.ok()) {
      queue.PushBlocking(res.frame);
      off += res.bytes_consumed;
    } else if (res.error == frame_router::TelecomError::kTruncatedHeader ||
               res.error == frame_router::TelecomError::kTruncatedFrame) {
      ++rejected;
      break;
    } else {
      ++rejected;
      ++off;
    }
  }
  queue.Close();
  worker.join();

  std::cerr << "{\"mode\":\"telecom\",\"routed\":" << routed << ",\"rejected\":" << rejected
            << "}\n";
  return 0;
}

int RunGenericSelfCheck() {
  constexpr std::string_view kVec = "123456789";
  const auto span = std::as_bytes(std::span<const char>(kVec.data(), kVec.size()));
  std::cout << "{\"mode\":\"generic\",\"crc16\":" << frame_router::ComputeCrc16(span)
            << ",\"crc32\":" << frame_router::ComputeCrc32(span) << "}\n";
  return 0;
}

}  // namespace

int main(int argc, char** argv) {
  std::string mode;
  std::string input_path;

  for (int i = 1; i < argc; ++i) {
    const std::string_view arg(argv[i]);
    if (arg == "--mode=telecom") {
      mode = "telecom";
    } else if (arg == "--mode=generic") {
      mode = "generic";
    } else if (arg == "--input" && i + 1 < argc) {
      input_path = argv[++i];
    } else {
      PrintUsage();
      return 2;
    }
  }

  if (mode == "generic") {
    return RunGenericSelfCheck();
  }
  if (mode == "telecom" && !input_path.empty()) {
    return RunTelecomMode(input_path);
  }
  PrintUsage();
  return 2;
}
