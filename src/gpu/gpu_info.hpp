#pragma once
#include <string>

struct GPUInfo {
  std::string name;
  std::string vendor;
  std::string vram;
  std::string metalSupport;
  std::string coreCount;
  std::string deviceID;
};

GPUInfo parseGPUInfo();                 // queries the system (slow: runs system_profiler)
const GPUInfo& cachedGPUInfo();         // queries once, then reuses the result
std::string getGPUName();               // convenience: cachedGPUInfo().name
void viewGPUStatus();
