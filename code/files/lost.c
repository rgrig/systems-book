// What does this print on a terminal? And in a file?
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int main() {
  printf("one\n");
  write(STDOUT_FILENO, "two\n", 4);
  printf("three\n");
  abort(); // simulate a crash
}
