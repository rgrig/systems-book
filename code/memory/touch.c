// How much does it cost to touch a page for the first time?
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <time.h>
#include <unistd.h>

static double now() {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return t.tv_sec + 1e-9 * t.tv_nsec;
}

static long faults() {
  struct rusage u;
  getrusage(RUSAGE_SELF, &u);
  return u.ru_minflt + u.ru_majflt;
}

int main() {
  const long pages = 1 << 17;
  const long page_size = sysconf(_SC_PAGESIZE);
  volatile char * arena;
  char sum = 0;

  // <body> does something with p, which points to the beginning of a page.
#define PASS(name, body) { \
    long f = faults(); \
    double start = now(); \
    for (long i = 0; i < pages; ++i) { volatile char * p = arena + i * page_size; body; } \
    double stop = now(); \
    printf("%-13s %6.0f ns/page %5.2f faults/page\n", \
      name, 1e9 * (stop - start) / pages, 1.0 * (faults() - f) / pages); }

#define FRESH \
  arena = mmap(0, pages * page_size, PROT_READ|PROT_WRITE, MAP_PRIVATE|MAP_ANONYMOUS, -1, 0); \
  if (arena == MAP_FAILED) { perror("mmap"); return EXIT_FAILURE; } \
  madvise((void *) arena, pages * page_size, MADV_NOHUGEPAGE);

  FRESH
  PASS("first write", *p = 1)
  PASS("second write", *p = 2)
  munmap((void *) arena, pages * page_size);

  FRESH
  PASS("first read", sum += *p)
  PASS("second read", sum += *p)
  PASS("first write", *p = 1)
  PASS("second write", *p = 2)
  munmap((void *) arena, pages * page_size);
  return sum; // always 0
}
