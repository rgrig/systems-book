#include <unistd.h>

int main() {
  const char * buf = "Hello world!\n";
  int written = 0;
  while (written < 13) {
    ssize_t w = write(STDOUT_FILENO, buf + written, 13 - written);
    if (w == -1) return 1;
    written += w;
  }
}
