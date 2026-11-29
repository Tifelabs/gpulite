#include "process.hpp"
#include "../ui/color.hpp"
#include "../ui/terminal.hpp"
#include "../ui/banner.hpp"
#include <algorithm>
#include <cstdio>
#include <iomanip>
#include <iostream>
#include <map>
#include <string>
#include <vector>

#ifdef __APPLE__
#include "../utils/iokit_compat.hpp"
#include <CoreFoundation/CoreFoundation.h>
#include <libproc.h>
#include <mach/mach_time.h>
#endif

namespace {

struct GpuProc {
  int         pid     = 0;
  std::string name;
  int         clients = 0;        // number of GPU user-clients the process holds
  bool        haveStats = false;  // false when the OS denies access (other users / system daemons)
  double      memMB   = 0;
  double      cpuSec  = 0;
};

#ifdef __APPLE__

// Every process that opens the GPU creates user-client objects underneath the
// IOAccelerator service. Each carries an "IOUserClientCreator" string such as
// "pid 463, WindowServer". (The accelerator itself has no PID property.)
std::map<int, GpuProc> discoverGpuProcesses() {
  std::map<int, GpuProc> found;

  CFMutableDictionaryRef match = IOServiceMatching("IOAccelerator");
  io_iterator_t accIt = IO_OBJECT_NULL;
  if (IOServiceGetMatchingServices(GPULITE_IOKIT_PORT, match, &accIt) != KERN_SUCCESS)
    return found;

  io_object_t acc;
  while ((acc = IOIteratorNext(accIt)) != IO_OBJECT_NULL) {
    io_iterator_t childIt = IO_OBJECT_NULL;
    if (IORegistryEntryCreateIterator(acc, kIOServicePlane, kIORegistryIterateRecursively,
                                      &childIt) == KERN_SUCCESS) {
      io_object_t child;
      while ((child = IOIteratorNext(childIt)) != IO_OBJECT_NULL) {
        CFTypeRef creator = IORegistryEntryCreateCFProperty(
            child, CFSTR("IOUserClientCreator"), kCFAllocatorDefault, 0);
        if (creator) {
          char buf[256];
          if (CFGetTypeID(creator) == CFStringGetTypeID() &&
              CFStringGetCString((CFStringRef)creator, buf, sizeof(buf), kCFStringEncodingUTF8)) {
            int  pid = 0;
            char nm[200] = "";
            if (std::sscanf(buf, "pid %d, %199[^\n]", &pid, nm) >= 1 && pid > 0) {
              GpuProc& p = found[pid];
              p.pid = pid;
              if (p.name.empty()) p.name = nm;
              p.clients++;
            }
          }
          CFRelease(creator);         // always release, whatever the type was
        }
        IOObjectRelease(child);
      }
      IOObjectRelease(childIt);
    }
    IOObjectRelease(acc);
  }
  IOObjectRelease(accIt);
  return found;
}

// pti_total_* are in mach absolute-time units, not nanoseconds. On Apple
// Silicon one tick is 125/3 ns, so the timebase conversion is required.
double machToSeconds(uint64_t ticks) {
  static mach_timebase_info_data_t tb = {0, 0};
  if (tb.denom == 0) mach_timebase_info(&tb);
  return (double)ticks * tb.numer / tb.denom / 1e9;
}

void fillStats(GpuProc& p) {
  char nm[PROC_PIDPATHINFO_MAXSIZE];
  if (proc_name(p.pid, nm, sizeof(nm)) > 0) p.name = nm;
  if (p.name.empty()) p.name = "unknown";

  struct proc_taskinfo ti;
  int ret = proc_pidinfo(p.pid, PROC_PIDTASKINFO, 0, &ti, sizeof(ti));
  if (ret == (int)sizeof(ti)) {       // fails for processes we are not allowed to inspect
    p.haveStats = true;
    p.memMB  = (double)ti.pti_resident_size / (1024.0 * 1024.0);
    p.cpuSec = machToSeconds(ti.pti_total_user + ti.pti_total_system);
  }
}

#else
std::map<int, GpuProc> discoverGpuProcesses() { return {}; }
void fillStats(GpuProc&) {}
#endif

} // namespace

void gpuProcess() {
  printBanner();
  std::cout << Color::BOLD << Color::BLUE << "  ● GPU PROCESSES\n" << Color::RESET;
  Term::printLine('-', 60);
  std::cout << Color::DIM << "  Querying IOKit for GPU clients...\n" << Color::RESET;
  std::cout.flush();

  std::vector<GpuProc> procs;
  for (auto& kv : discoverGpuProcesses()) {
    fillStats(kv.second);
    procs.push_back(kv.second);
  }

  // Processes we can read stats for first (by memory), then the rest by PID.
  std::sort(procs.begin(), procs.end(), [](const GpuProc& a, const GpuProc& b) {
    if (a.haveStats != b.haveStats) return a.haveStats;
    if (a.haveStats && a.memMB != b.memMB) return a.memMB > b.memMB;
    return a.pid < b.pid;
  });

  printBanner();
  std::cout << Color::BOLD << Color::BLUE << "  ● GPU PROCESSES\n" << Color::RESET;
  Term::printLine('-', 60);

  std::cout << "\n  " << Color::DIM
            << std::left << std::setw(8) << "PID"
            << std::setw(28) << "PROCESS"
            << std::setw(12) << "MEM (MB)"
            << "CPU TIME" << Color::RESET << "\n";
  Term::printLine('-', 60);

  if (procs.empty()) {
    std::cout << "\n  " << Color::DIM << "No active GPU clients found.\n" << Color::RESET;
  } else {
    int shown = 0;
    for (const GpuProc& p : procs) {
      if (shown++ >= 15) break;

      std::string name = p.name;
      if (Term::visibleWidth(name) > 26) name = name.substr(0, 25) + "~";

      const char* memColor = !p.haveStats ? Color::DIM
                           : p.memMB > 500 ? Color::RED
                           : p.memMB > 100 ? Color::YELLOW : Color::GREEN;

      char mem[24], cpu[24];
      if (p.haveStats) {
        std::snprintf(mem, sizeof(mem), "%.1f", p.memMB);
        std::snprintf(cpu, sizeof(cpu), "%.2fs", p.cpuSec);
      } else {
        std::snprintf(mem, sizeof(mem), "-");
        std::snprintf(cpu, sizeof(cpu), "-");
      }

      std::cout << "  " << Color::CYAN << std::left << std::setw(8) << p.pid << Color::RESET
                << std::setw(28) << name
                << memColor << std::setw(12) << mem << Color::RESET
                << Color::DIM << cpu << Color::RESET << "\n";
    }
    std::cout << "\n  " << Color::DIM << "Total active GPU clients: " << procs.size()
              << "  ('-' = system process, stats need elevated access)" << Color::RESET << "\n";
  }

  std::cout << "\n";
  Term::printLine('-', 60);
  Term::waitForEnter();
}
