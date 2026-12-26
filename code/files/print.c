// Prints many short lines, using either the high-level or the low-level interface.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

int main(int argc, char * argv[]) {
  const int lines = 1000000;
  if (argc != 2) {
    fprintf(stderr, "usage: %s printf|write >file\n", argv[0]);
    return EXIT_FAILURE;
  }
  struct timespec start, stop;
  clock_gettime(CLOCK_MONOTONIC, &start);
  if (strcmp(argv[1], "printf") == 0) {
    for (int i = 0; i < lines; ++i)
      if (printf("Hello world!\n") < 0) return EXIT_FAILURE;
    if (fflush(stdout) != 0) return EXIT_FAILURE;
  } else {
    for (int i = 0; i < lines; ++i)
      if (write(STDOUT_FILENO, "Hello world!\n", 13) != 13) return EXIT_FAILURE;
  }
  clock_gettime(CLOCK_MONOTONIC, &stop);
  double ns = 1e9 * (stop.tv_sec - start.tv_sec) + (stop.tv_nsec - start.tv_nsec);
  fprintf(stderr, "%s: %.0f ns/line\n", argv[1], ns / lines);
}
