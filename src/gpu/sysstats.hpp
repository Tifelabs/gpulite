#pragma once
#include <cstdint>

// Raw system counters used by the live monitor. All functions return false /
// a negative value when the data is unavailable (e.g. on non-macOS builds).

struct CpuTicks {                 // cumulative since boot; take deltas between samples
  uint32_t user   = 0;
  uint32_t system = 0;
  uint32_t idle   = 0;
};
bool readCpuTicks(CpuTicks& out);

struct MemStats {
  uint64_t usedBytes  = 0;        // App memory + wired + compressed (as Activity Monitor)
  uint64_t totalBytes = 0;
};
bool readMemory(MemStats& out);

// Real GPU utilisation (0-100) from the IOAccelerator "Device Utilization %"
// statistic, or -1 if the driver does not publish it.
float readGpuUtilization();
