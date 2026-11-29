#include <chrono>
#include <iostream>
#include <string>
#include <thread>

#include "src/ui/color.hpp"
#include "src/ui/terminal.hpp"
#include "src/ui/banner.hpp"
#include "src/gpu/gpu_info.hpp"
#include "src/gpu/benchmark.hpp"
#include "src/gpu/process.hpp"
#include "src/gpu/monitor.hpp"

static std::string trim(const std::string& s) {
  size_t a = s.find_first_not_of(" \t");
  if (a == std::string::npos) return "";
  size_t b = s.find_last_not_of(" \t");
  return s.substr(a, b - a + 1);
}

int main() {
  std::string line;

  while (true) {
    printBanner();
    printMenu();

    // Read a whole line: leftover characters can never be mistaken for the
    // next menu choice, and EOF (Ctrl+D) ends the program instead of looping.
    if (!Term::readLine(line)) {
      std::cout << "\n";
      return 0;
    }

    const std::string input = trim(line);
    if (input.empty()) continue;            // just redraw on a bare ENTER

    const char choice = (input.size() == 1) ? input[0] : '\0';

    switch (choice) {
      case '1': viewGPUStatus(); break;
      case '2': gpuBenchmark();  break;
      case '3': gpuProcess();    break;
      case '4': liveMonitor();   break;
      case 'Q':
      case 'q':
        Term::clearScreen();
        std::cout << "\n  " << Color::CYAN << Color::BOLD
                  << "gpulite — goodbye.\n\n" << Color::RESET;
        return 0;
      default:
        std::cout << "\n  " << Color::RED
                  << "Invalid option." << Color::RESET << "\n" << std::flush;
        std::this_thread::sleep_for(std::chrono::milliseconds(800));
    }
  }
}
