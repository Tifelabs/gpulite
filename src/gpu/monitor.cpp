#include "monitor.hpp"
#include "sysstats.hpp"
#include "../ui/color.hpp"
#include "../ui/terminal.hpp"
#include "../ui/banner.hpp"
#include <chrono>
#include <csignal>
#include <cstdio>
#include <ctime>
#include <iostream>
#include <string>
#include <thread>

namespace {

volatile sig_atomic_t g_running = 1;
void onSigInt(int) { g_running = 0; }

constexpr int kBarWidth   = 30;
constexpr int kLabelWidth = 18;
constexpr int kBarCol     = 2 + kLabelWidth + 1 + 1;  // indent + label + gap, 1-based
constexpr int kNumBars    = 4;

// Rows between the first bar row and the cursor after the frame is drawn:
//   kNumBars bar rows + blank row + separator row + "Updated" row.
constexpr int kRowsBelowFirstBar = kNumBars + 3;

std::string pad(const std::string& s, int width) {
  std::size_t w = Term::visibleWidth(s);
  return s + std::string(w < (std::size_t)width ? width - w : 0, ' ');
}

// "[████░░░░] 42.0%" — or an "n/a" placeholder of identical width, so a
// redraw never leaves stray characters behind.
std::string barText(float pct, bool available) {
  std::string s = "[";
  if (!available) {
    s += Color::DIM;
    for (int i = 0; i < kBarWidth; i++) s += "░";
    s += Color::RESET;
    s += "]   n/a ";
    return s;
  }
  if (pct < 0)   pct = 0;
  if (pct > 100) pct = 100;
  int filled = (int)(pct / 100.0f * kBarWidth + 0.5f);
  const char* color = pct > 80 ? Color::RED : pct > 50 ? Color::YELLOW : Color::GREEN;
  s += color;
  for (int i = 0; i < kBarWidth; i++) s += (i < filled ? "█" : "░");
  s += Color::RESET;
  char num[16];
  std::snprintf(num, sizeof(num), "] %5.1f%%", pct);   // fixed width, right-aligned
  s += Color::BOLD;
  s += num;
  s += Color::RESET;
  return s;
}

std::string nowString() {
  std::time_t t = std::time(nullptr);
  std::tm tmv;
  localtime_r(&t, &tmv);
  char buf[32];
  std::strftime(buf, sizeof(buf), "%a %b %d %H:%M:%S %Y", &tmv);
  return buf;
}

// Sleep in short slices so Ctrl+C is honoured immediately.
void interruptibleSleep(int ms) {
  for (int waited = 0; waited < ms && g_running; waited += 50)
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
}

float percentOf(uint32_t part, uint32_t total) {
  return total ? 100.0f * (float)part / (float)total : 0.0f;
}

} // namespace

void liveMonitor() {
  g_running = 1;
  auto prevHandler = std::signal(SIGINT, onSigInt);
  Term::hideCursor();

  // ── Static frame: drawn once, never cleared again ──
  const char* labels[kNumBars] = {"GPU Load", "Memory Used", "CPU User", "CPU System"};

  printBanner();
  std::cout << Color::BOLD << Color::CYAN << "  ● LIVE MONITOR   " << Color::DIM
            << "[Press Ctrl+C to exit]\n" << Color::RESET;
  Term::printLine('-', 60);
  std::cout << "\n";
  for (int i = 0; i < kNumBars; i++)
    std::cout << "  " << Color::CYAN << pad(labels[i], kLabelWidth) << Color::RESET << "\n";
  std::cout << "\n";
  Term::printLine('-', 60);
  std::cout << Color::DIM << "  Updated: " << nowString() << Color::RESET << "\n";
  std::cout.flush();
  // Cursor now sits kRowsBelowFirstBar rows below the first bar row.

  CpuTicks prev;
  bool havePrev = readCpuTicks(prev);
  int waitMs = 300;                       // first refresh is quick

  while (g_running) {
    interruptibleSleep(waitMs);
    waitMs = 1000;
    if (!g_running) break;

    // ── Sample ──
    float userPct = 0, sysPct = 0;
    bool  cpuOk = false;
    CpuTicks cur;
    if (readCpuTicks(cur)) {
      if (havePrev) {
        uint32_t dU = cur.user - prev.user, dS = cur.system - prev.system,
                 dI = cur.idle - prev.idle;                  // unsigned: wrap-safe
        uint32_t total = dU + dS + dI;
        if (total) { userPct = percentOf(dU, total); sysPct = percentOf(dS, total); cpuOk = true; }
      }
      prev = cur;
      havePrev = true;
    }

    MemStats mem;
    bool  memOk  = readMemory(mem) && mem.totalBytes > 0;
    float memPct = memOk ? 100.0f * (float)mem.usedBytes / (float)mem.totalBytes : 0.0f;

    float gpu   = readGpuUtilization();
    bool  gpuOk = gpu >= 0.0f;

    // ── Redraw only the bars, using relative cursor moves ──
    // (no absolute row numbers, so banner height / scrolling can't misalign us)
    std::cout << "\033[" << kRowsBelowFirstBar << "A";        // up to the first bar row
    const std::string bars[kNumBars] = {
      barText(gpu,     gpuOk),
      barText(memPct,  memOk),
      barText(userPct, cpuOk),
      barText(sysPct,  cpuOk),
    };
    for (int i = 0; i < kNumBars; i++)
      std::cout << "\033[" << kBarCol << "G" << bars[i] << "\033[K\n";

    std::cout << "\033[2B\r" << Color::DIM << "  Updated: " << nowString()
              << Color::RESET << "\033[K\n";
    std::cout.flush();
  }

  Term::showCursor();
  std::cout << std::flush;
  std::signal(SIGINT, prevHandler);
}
