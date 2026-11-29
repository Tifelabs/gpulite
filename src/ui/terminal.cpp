#include "terminal.hpp"
#include "color.hpp"
#include <iostream>
#include <sys/ioctl.h>
#include <unistd.h>

namespace Term {

  void clearScreen()   { std::cout << "\033[2J\033[H"; }
  void clearLine()     { std::cout << "\033[2K\r"; }

  void moveCursor(int row, int col) {
    std::cout << "\033[" << row << ";" << col << "H";
  }

  void hideCursor()    { std::cout << "\033[?25l" << std::flush; }
  void showCursor()    { std::cout << "\033[?25h" << std::flush; }
  void saveCursor()    { std::cout << "\033[s"; }
  void restoreCursor() { std::cout << "\033[u"; }

  int getWidth() {
    struct winsize ws;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_col > 0)
      return ws.ws_col;
    return 80;
  }

  std::size_t visibleWidth(const std::string& s) {
    std::size_t n = 0;
    for (unsigned char c : s)
      if ((c & 0xC0) != 0x80) n++;       // skip UTF-8 continuation bytes
    return n;
  }

  void printLine(char c, int width) {
    std::cout << Color::DIM << std::string(width > 0 ? width : 0, c)
              << Color::RESET << "\n";
  }

  void printCentered(const std::string& text, int width) {
    int pad = (width - (int)visibleWidth(text)) / 2;
    if (pad > 0) std::cout << std::string(pad, ' ');
    std::cout << text << "\n";
  }

  bool readLine(std::string& out) {
    if (!std::getline(std::cin, out)) return false;
    if (!out.empty() && out.back() == '\r') out.pop_back();
    return true;
  }

  void waitForEnter(const char* prompt) {
    std::cout << Color::DIM << prompt << Color::RESET << "\n";
    std::cout.flush();
    std::string ignored;
    std::getline(std::cin, ignored);     // returns immediately on EOF
  }

}
