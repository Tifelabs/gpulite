#include "exporter.hpp"
#include "version.hpp"
#include "../ui/color.hpp"
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <fstream>
#include <iostream>
#include <string>
#include <sys/stat.h>

namespace {

std::string timestamp(const char* fmt) {
  std::time_t now = std::time(nullptr);
  std::tm tmv;
  localtime_r(&now, &tmv);
  char buf[32];
  std::strftime(buf, sizeof(buf), fmt, &tmv);
  return buf;
}

// JSON string escaping (quotes, backslashes, control characters).
std::string jsonEscape(const std::string& s) {
  std::string out;
  for (unsigned char c : s) {
    switch (c) {
      case '"':  out += "\\\""; break;
      case '\\': out += "\\\\"; break;
      case '\n': out += "\\n";  break;
      case '\r': out += "\\r";  break;
      case '\t': out += "\\t";  break;
      default:
        if (c < 0x20) { char b[8]; std::snprintf(b, sizeof(b), "\\u%04x", c); out += b; }
        else out += (char)c;
    }
  }
  return out;
}

// RFC 4180: quote a field if it contains a comma, quote or newline.
std::string csvField(const std::string& s) {
  if (s.find_first_of(",\"\r\n") == std::string::npos) return s;
  std::string out = "\"";
  for (char c : s) { if (c == '"') out += '"'; out += c; }
  return out + "\"";
}

std::string num(float v, int prec) {
  char b[32];
  std::snprintf(b, sizeof(b), "%.*f", prec, v);   // locale-independent enough for '.'
  return b;
}

bool fileIsEmptyOrMissing(const std::string& path) {
  struct stat st;
  return stat(path.c_str(), &st) != 0 || st.st_size == 0;
}

bool writeJSON(const ExportData& d, const std::string& ts, const std::string& path) {
  std::ofstream f(path);
  if (!f) return false;
  f << "{\n"
    << "  \"tool\": \"gpulite\",\n"
    << "  \"version\": \"" GPULITE_VERSION "\",\n"
    << "  \"timestamp\": \"" << ts << "\",\n"
    << "  \"gpu\": \"" << jsonEscape(d.gpuName) << "\",\n"
    << "  \"benchmark\": {\n"
    << "    \"compute_gflops\": " << num(d.gflops, 2) << ",\n"
    << "    \"bandwidth_gbs\": "  << num(d.bandwidth_gb, 2) << ",\n"
    << "    \"score\": "          << num(d.score, 1) << ",\n"
    << "    \"tier\": \""         << jsonEscape(d.tier) << "\"\n"
    << "  }\n"
    << "}\n";
  f.flush();
  return f.good();
}

bool writeCSV(const ExportData& d, const std::string& ts, const std::string& path) {
  const bool needHeader = fileIsEmptyOrMissing(path);
  std::ofstream f(path, std::ios::app);
  if (!f) return false;
  if (needHeader)
    f << "timestamp,gpu,compute_gflops,bandwidth_gbs,score,tier\n";
  f << ts << ',' << csvField(d.gpuName) << ','
    << num(d.gflops, 2) << ',' << num(d.bandwidth_gb, 2) << ','
    << num(d.score, 1) << ',' << csvField(d.tier) << '\n';
  f.flush();
  return f.good();
}

void report(bool ok, const char* kind, const std::string& path, const char* note) {
  std::cout << "  " << (ok ? Color::GREEN : Color::RED) << (ok ? "✔" : "✘")
            << Color::RESET << "  " << kind << " → " << path;
  if (ok && note) std::cout << Color::DIM << " " << note << Color::RESET;
  if (!ok)        std::cout << Color::DIM << " (" << std::strerror(errno) << ")" << Color::RESET;
  std::cout << "\n";
}

} // namespace

void exportResults(const ExportData& data) {
  const std::string iso      = timestamp("%Y-%m-%dT%H:%M:%S");
  const std::string jsonPath = "gpulite_" + timestamp("%Y%m%d_%H%M%S") + ".json";
  const std::string csvPath  = "gpulite_results.csv";

  std::cout << "\n";
  errno = 0; report(writeJSON(data, iso, jsonPath), "JSON ", jsonPath, nullptr);
  errno = 0; report(writeCSV (data, iso, csvPath),  "CSV  ", csvPath,  "(appended)");
}
