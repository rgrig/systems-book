// How big is the page table? We touch the same number of pages, arranged in different ways.
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>

static long table_size(void) { // in KiB, according to the kernel
  FILE * f = fopen("/proc/self/status", "r");
  if (f == NULL) { perror("fopen"); exit(EXIT_FAILURE); }
  char text[256];
  long result = -1;
  while (fgets(text, sizeof(text), f) != NULL) sscanf(text, "VmPTE: %ld", &result);
  fclose(f);
  return result;
}

int main() {
  const long page = 1 << 12, count = 1 << 12;
  const struct { const char * name; long distance; } experiments[] = {
    {"next to each other", page}, {"one in 2 MiB", 1L << 21}, {"one in 1 GiB", 1L << 30}};
  for (int i = 0; i < 3; ++i) {
    long distance = experiments[i].distance;
    char * p = mmap(0, count * distance, PROT_READ|PROT_WRITE,
        MAP_PRIVATE|MAP_ANONYMOUS|MAP_NORESERVE, -1, 0);
    if (p == MAP_FAILED) { perror("mmap"); return EXIT_FAILURE; }
    madvise(p, count * distance, MADV_NOHUGEPAGE);
    long before = table_size();
    for (long j = 0; j < count; ++j) p[j * distance] = 1;
    printf("%ld pages, %-19s page table grows by %6ld KiB\n",
        count, experiments[i].name, table_size() - before);
    munmap(p, count * distance);
  }
}
