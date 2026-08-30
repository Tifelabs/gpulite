#include "benchmark.hpp"
#include "metal_bench.hpp"
#include "../ui/color.hpp"
#include "../ui/terminal.hpp"
#include "../ui/banner.hpp"
#include "../utils/exporter.hpp"
#include "../utils/shell.hpp"
#include <iostream>
#include <iomanip>
#include <string>
#include <ctime>

static std::string getGPUName() {
  std::string raw = execCommand("system_profiler SPDisplaysDataType 2>/dev/null");
  size_t pos = raw.find("Chipset Model");
  if (pos == std::string::npos) return "Unknown GPU";
  pos = raw.find(":", pos) + 1;
  size_t end = raw.find("\n", pos);
  std::string val = raw.substr(pos, end - pos);
  size_t s = val.find_first_not_of(" \t");
  size_t e = val.find_last_not_of(" \t\r");
  return (s == std::string::npos) ? "Unknown GPU" : val.substr(s, e - s + 1);
}

static std::string currentTimestamp() {
  std::time_t now = std::time(nullptr);
  char buf[32];
  std::strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%S", std::localtime(&now));
  return std::string(buf);
}

void gpuBenchmark() {
  Term::clearScreen();
  printBanner();
  std::cout << Color::BOLD << Color::YELLOW << "  ● GPU BENCHMARK\n" << Color::RESET;
  Term::printLine('-', 60);
  std::cout << "\n  " << Color::YELLOW
            << "Running Metal benchmark — please wait...\n\n" << Color::RESET;

  // ── COMPUTE ──
  std::cout << "  " << Color::CYAN << "▶ " << Color::RESET
            << std::left << std::setw(26) << "Matrix Multiply (1024x1024)";
  std::cout.flush();

  MetalBenchResult res = runMetalBenchmark();

  if (!res.supported) {
    std::cout << Color::RED << "Metal not available.\n" << Color::RESET;
    std::cin.ignore(); std::cin.get();
    return;
  }

  std::cout << Color::GREEN << Color::BOLD
            << std::fixed << std::setprecision(2)
            << res.gflops << " GFLOPS" << Color::RESET << "\n";

  // ── BANDWIDTH ──
  std::cout << "  " << Color::CYAN << "▶ " << Color::RESET
            << std::left << std::setw(26) << "Memory Bandwidth (256MB)";
  std::cout << Color::GREEN << Color::BOLD
            << std::fixed << std::setprecision(2)
            << res.bandwidth_gb << " GB/s" << Color::RESET << "\n";

  // ── SCORE & TIER ──
  float score = (res.gflops * 0.6f) + (res.bandwidth_gb * 0.4f);

  std::string tier = score > 3000 ? "ELITE     (M4 Pro / M5 class)"  :
                     score > 2000 ? "HIGH END  (M3 Pro / M4 base)"   :
                     score > 1000 ? "MID RANGE (M2 Pro / M3 base)"   :
                     score > 400  ? "BASE      (M1 / M2 base)"        :
                                    "ENTRY     (older hardware)";

  std::cout << "\n";
  Term::printLine('-', 60);
  std::cout << "\n  " << Color::BOLD << Color::MAGENTA
            << "  COMPUTE:    " << std::fixed << std::setprecision(2)
            << res.gflops      << " GFLOPS\n" << Color::RESET;
  std::cout << "  " << Color::BOLD << Color::CYAN
            << "  BANDWIDTH:  " << std::fixed << std::setprecision(2)
            << res.bandwidth_gb << " GB/s\n"  << Color::RESET;
  std::cout << "  " << Color::BOLD << Color::GREEN
            << "  SCORE:      " << std::fixed << std::setprecision(1)
            << score           << "\n"        << Color::RESET;
  std::cout << "  " << Color::DIM  << "  TIER:  " << Color::RESET
            << Color::BOLD << tier << Color::RESET << "\n\n";

  Term::printLine('-', 60);

  // ── EXPORT PROMPT ──
  std::cout << "\n  Export results? "
            << Color::GREEN  << "[J]" << Color::RESET << " JSON+CSV  "
            << Color::YELLOW << "[S]" << Color::RESET << " Skip\n\n"
            << Color::BOLD   << "  ❯ " << Color::RESET;

  char choice;
  std::cin >> choice;

  if (choice == 'J' || choice == 'j') {
    ExportData data;
    data.gflops       = res.gflops;
    data.bandwidth_gb = res.bandwidth_gb;
    data.score        = score;
    data.tier         = tier;
    data.timestamp    = currentTimestamp();
    data.gpuName      = getGPUName();
    exportResults(data);
  }

  std::cout << "\n";
  Term::printLine('-', 60);
  std::cout << Color::DIM << "  Press ENTER to return...\n" << Color::RESET;
  std::cin.ignore();
  std::cin.get();
}