#include "sysstats.hpp"

#ifdef __APPLE__

#include "../utils/iokit_compat.hpp"
#include <CoreFoundation/CoreFoundation.h>
#include <mach/mach.h>
#include <sys/sysctl.h>

bool readCpuTicks(CpuTicks& out) {
  host_cpu_load_info_data_t info;
  mach_msg_type_number_t count = HOST_CPU_LOAD_INFO_COUNT;
  if (host_statistics(mach_host_self(), HOST_CPU_LOAD_INFO,
                      (host_info_t)&info, &count) != KERN_SUCCESS)
    return false;
  out.user   = info.cpu_ticks[CPU_STATE_USER] + info.cpu_ticks[CPU_STATE_NICE];
  out.system = info.cpu_ticks[CPU_STATE_SYSTEM];
  out.idle   = info.cpu_ticks[CPU_STATE_IDLE];
  return true;
}

bool readMemory(MemStats& out) {
  int64_t total = 0;
  size_t  len   = sizeof(total);
  if (sysctlbyname("hw.memsize", &total, &len, nullptr, 0) != 0 || total <= 0)
    return false;

  // Do NOT hard-code 4096: Apple Silicon uses 16 KB pages.
  vm_size_t pageSize = 0;
  if (host_page_size(mach_host_self(), &pageSize) != KERN_SUCCESS || pageSize == 0)
    return false;

  vm_statistics64_data_t vm;
  mach_msg_type_number_t count = HOST_VM_INFO64_COUNT;
  if (host_statistics64(mach_host_self(), HOST_VM_INFO64,
                        (host_info64_t)&vm, &count) != KERN_SUCCESS)
    return false;

  uint64_t app = vm.internal_page_count > vm.purgeable_count
                   ? (uint64_t)vm.internal_page_count - vm.purgeable_count : 0;
  uint64_t usedPages = app + vm.wire_count + vm.compressor_page_count;

  out.usedBytes  = usedPages * (uint64_t)pageSize;
  out.totalBytes = (uint64_t)total;
  if (out.usedBytes > out.totalBytes) out.usedBytes = out.totalBytes;
  return true;
}

float readGpuUtilization() {
  CFMutableDictionaryRef match = IOServiceMatching("IOAccelerator");
  io_iterator_t it = IO_OBJECT_NULL;
  if (IOServiceGetMatchingServices(GPULITE_IOKIT_PORT, match, &it) != KERN_SUCCESS)
    return -1.0f;                       // `match` is consumed by the call

  float best = -1.0f;
  io_object_t svc;
  while ((svc = IOIteratorNext(it)) != IO_OBJECT_NULL) {
    CFTypeRef perf = IORegistryEntryCreateCFProperty(
        svc, CFSTR("PerformanceStatistics"), kCFAllocatorDefault, 0);
    if (perf) {
      if (CFGetTypeID(perf) == CFDictionaryGetTypeID()) {
        CFTypeRef v = CFDictionaryGetValue((CFDictionaryRef)perf,
                                           CFSTR("Device Utilization %"));
        if (v && CFGetTypeID(v) == CFNumberGetTypeID()) {
          int n = 0;
          if (CFNumberGetValue((CFNumberRef)v, kCFNumberIntType, &n) && (float)n > best)
            best = (float)n;
        }
      }
      CFRelease(perf);                  // release even if the type was unexpected
    }
    IOObjectRelease(svc);
  }
  IOObjectRelease(it);
  return best;
}

#else  // non-macOS: counters not implemented yet

bool  readCpuTicks(CpuTicks&)  { return false; }
bool  readMemory(MemStats&)    { return false; }
float readGpuUtilization()     { return -1.0f; }

#endif
