#pragma once
#include <cstdint>
#include <string>

struct MetalBenchResult {
  float        gflops       = 0;      // compute throughput
  float        bandwidth_gb = 0;      // memory bandwidth in GB/s
  bool         supported    = false;  // true only if the whole benchmark ran
  std::string  error;                 // why it failed, when supported == false
  uint32_t     matrixDim    = 0;      // N of the NxN matrix multiply that was run
  uint32_t     bufferMB     = 0;      // size of each buffer in the bandwidth test
};

MetalBenchResult runMetalBenchmark();
