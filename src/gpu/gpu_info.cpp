#include "gpu_info.hpp"
#include "../utils/shell.hpp"
#include "../ui/color.hpp"
#include "../ui/terminal.hpp"
#include "../ui/banner.hpp"
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <initializer_list>

#ifdef __APPLE__
#include <sys/sysctl.h>
#endif

namespace {

std::string trim(const std::string& s) {
  size_t a = s.find_first_not_of(" \t\r\n");
  if (a == std::string::npos) return "";
  size_t b = s.find_last_not_of(" \t\r\n");
  return s.substr(a, b - a + 1);
}

// Finds a line of the form "<key>: <value>" (leading whitespace ignored) and
// returns the value. Matching whole keys avoids false hits such as finding
// "Metal" inside an unrelated line.
std::string field(const std::string& raw, const std::string& key) {
  const std::string prefix = key + ":";
  std::istringstream in(raw);
  std::string line;
  while (std::getline(in, line)) {
    std::string t = trim(line);
    if (t.compare(0, prefix.size(), prefix) == 0) {
      std::string v = trim(t.substr(prefix.size()));
      if (!v.empty()) return v;
    }
  }
  return "";
}

std::string firstOf(const std::string& raw, std::initializer_list<const char*> keys) {
  for (const char* k : keys) {
    std::string v = field(raw, k);
    if (!v.empty()) return v;
  }
  return "N/A";
}

// Apple Silicon has no dedicated VRAM; the GPU shares system RAM.
std::string unifiedMemoryLabel() {
#ifdef __APPLE__
  int64_t bytes = 0;
  size_t len = sizeof(bytes);
  if (sysctlbyname("hw.memsize", &bytes, &len, nullptr, 0) == 0 && bytes > 0)
    return "Unified (" + std::to_string(bytes / (1024LL * 1024 * 1024)) + " GB shared)";
#endif
  return "N/A";
}

} // namespace

GPUInfo parseGPUInfo() {
  GPUInfo info;
  const std::string raw = execCommand("system_profiler SPDisplaysDataType 2>/dev/null");

  info.name         = firstOf(raw, {"Chipset Model"});
  info.vendor       = firstOf(raw, {"Vendor"});
  info.metalSupport = firstOf(raw, {"Metal Support", "Metal Family"});
  info.coreCount    = firstOf(raw, {"Total Number of Cores"});
  info.deviceID     = firstOf(raw, {"Device ID"});

  info.vram = firstOf(raw, {"VRAM (Total)", "VRAM (Dynamic, Max)", "VRAM"});
  if (info.vram == "N/A") info.vram = unifiedMemoryLabel();

  return info;
}

const GPUInfo& cachedGPUInfo() {
  static const GPUInfo info = parseGPUInfo();
  return info;
}

std::string getGPUName() { return cachedGPUInfo().name; }

void viewGPUStatus() {
  printBanner();
  std::cout << Color::BOLD << Color::GREEN << "  ● GPU STATUS\n" << Color::RESET;
  Term::printLine('-', 60);
  std::cout << Color::DIM << "  Querying hardware...\n" << Color::RESET;
  std::cout.flush();

  const GPUInfo& gpu = cachedGPUInfo();

  printBanner();
  std::cout << Color::BOLD << Color::GREEN << "  ● GPU STATUS\n" << Color::RESET;
  Term::printLine('-', 60);

  auto row = [](const std::string& k, const std::string& v) {
    std::cout << "  " << Color::DIM << std::left << std::setw(20) << k << Color::RESET
              << Color::BOLD << v << Color::RESET << "\n";
  };

  std::cout << "\n";
  row("GPU Name",      gpu.name);
  row("Vendor",        gpu.vendor);
  row("Memory",        gpu.vram);
  row("Metal Support", gpu.metalSupport);
  row("GPU Cores",     gpu.coreCount);
  row("Device ID",     gpu.deviceID);

  std::cout << "\n";
  Term::printLine('-', 60);
  Term::waitForEnter();
}
