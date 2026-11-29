#include "benchmark.hpp"
#include "metal_bench.hpp"
#include "gpu_info.hpp"
#include "../ui/color.hpp"
#include "../ui/terminal.hpp"
#include "../ui/banner.hpp"
#include "../utils/exporter.hpp"
#include <cstdio>
#include <iomanip>
#include <iostream>
#include <string>

namespace {

struct Tier {
  const char* id;        // short name used in exports
  const char* display;   // shown on screen
};

Tier tierFor(float score) {
  if (score > 3000) return {"ELITE",     "ELITE     (M4 Pro / M5 class)"};
  if (score > 2000) return {"HIGH END",  "HIGH END  (M3 Pro / M4 base)"};
  if (score > 1000) return {"MID RANGE", "MID RANGE (M2 Pro / M3 base)"};
  if (score > 400)  return {"BASE",      "BASE      (M1 / M2 base)"};
  return                   {"ENTRY",     "ENTRY     (older hardware)"};
}

constexpr int kLabelCol = 32;   // wide enough for the longest label, so values line up

void printResultRow(const std::string& label, const char* value, const char* unit) {
  std::cout << "  " << Color::CYAN << "▶ " << Color::RESET
            << std::left << std::setw(kLabelCol) << label
            << Color::GREEN << Color::BOLD << value << " " << unit << Color::RESET << "\n";
}

std::string fmt(float v, int prec) {
  char b[32];
  std::snprintf(b, sizeof(b), "%.*f", prec, v);
  return b;
}

} // namespace

void gpuBenchmark() {
  printBanner();
  std::cout << Color::BOLD << Color::YELLOW << "  ● GPU BENCHMARK\n" << Color::RESET;
  Term::printLine('-', 60);
  std::cout << "\n  " << Color::YELLOW
            << "Running Metal benchmark — please wait...\n\n" << Color::RESET;
  std::cout.flush();

  MetalBenchResult res = runMetalBenchmark();

  if (!res.supported) {
    std::cout << "  " << Color::RED << "Benchmark failed: "
              << (res.error.empty() ? "Metal not available" : res.error)
              << Color::RESET << "\n\n";
    Term::printLine('-', 60);
    Term::waitForEnter();
    return;
  }

  const std::string matLabel = "Matrix Multiply (" + std::to_string(res.matrixDim) + "x" +
                               std::to_string(res.matrixDim) + ")";
  const std::string memLabel = "Memory Bandwidth (" + std::to_string(res.bufferMB) + "MB)";
  printResultRow(matLabel, fmt(res.gflops, 2).c_str(),       "GFLOPS");
  printResultRow(memLabel, fmt(res.bandwidth_gb, 2).c_str(), "GB/s");

  const float score = res.gflops * 0.6f + res.bandwidth_gb * 0.4f;
  const Tier  tier  = tierFor(score);

  std::cout << "\n";
  Term::printLine('-', 60);
  std::cout << "\n  " << Color::BOLD << Color::MAGENTA
            << "  COMPUTE:    " << fmt(res.gflops, 2) << " GFLOPS\n" << Color::RESET;
  std::cout << "  " << Color::BOLD << Color::CYAN
            << "  BANDWIDTH:  " << fmt(res.bandwidth_gb, 2) << " GB/s\n" << Color::RESET;
  std::cout << "  " << Color::BOLD << Color::GREEN
            << "  SCORE:      " << fmt(score, 1) << "\n" << Color::RESET;
  std::cout << "  " << Color::DIM << "  TIER:  " << Color::RESET
            << Color::BOLD << tier.display << Color::RESET << "\n\n";
  Term::printLine('-', 60);

  // ── Export prompt ──
  std::cout << "\n  Export results? "
            << Color::GREEN  << "[J]" << Color::RESET << " JSON+CSV  "
            << Color::YELLOW << "[S]" << Color::RESET << " Skip\n\n"
            << Color::BOLD   << "  ❯ " << Color::RESET;
  std::cout.flush();

  std::string answer;
  Term::readLine(answer);
  if (!answer.empty() && (answer[0] == 'J' || answer[0] == 'j')) {
    ExportData data;
    data.gflops       = res.gflops;
    data.bandwidth_gb = res.bandwidth_gb;
    data.score        = score;
    data.tier         = tier.id;
    data.gpuName      = getGPUName();
    exportResults(data);
  }

  std::cout << "\n";
  Term::printLine('-', 60);
  Term::waitForEnter();
}
