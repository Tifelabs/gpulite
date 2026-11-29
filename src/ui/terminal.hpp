#pragma once
#include <cstddef>
#include <string>

namespace Term {
  void clearScreen();
  void clearLine();
  void moveCursor(int row, int col);
  void hideCursor();
  void showCursor();
  void saveCursor();
  void restoreCursor();

  int  getWidth();                       // real terminal width, 80 if unknown

  // Number of terminal columns a UTF-8 string occupies (assumes 1 col/char).
  std::size_t visibleWidth(const std::string& s);

  void printLine(char c = '-', int width = 60);
  void printCentered(const std::string& text, int width = 60);

  // Line-based input. Using getline everywhere (instead of `cin >> char`)
  // means no stray newlines or extra characters are left in the buffer.
  bool readLine(std::string& out);       // false on EOF (Ctrl+D)
  void waitForEnter(const char* prompt = "  Press ENTER to return...");
}
