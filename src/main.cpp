#include <iostream>

int main(int argc, char **argv) {
  std::cout << "sarl2py: toolchain scaffold OK (no grammar wired in yet)\n";
  if (argc < 2) {
    std::cout << "usage: sarl2py <input.sarl> [-o <output.py>]\n";
  }
  return 0;
}