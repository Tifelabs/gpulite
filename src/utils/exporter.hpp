#pragma once
#include <string>

struct ExportData {
  float       gflops;
  float       bandwidth_gb;
  float       score;
  std::string tier;      // short id, e.g. "ELITE" (no display padding)
  std::string gpuName;
};

// Writes gpulite_<timestamp>.json and appends a row to gpulite_results.csv
// in the current directory, and prints the outcome of each.
void exportResults(const ExportData& data);
