// Visit all cache lines of a big array, once each, in several orders.
// The number of cache faults is about the same; is the time also the same?
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <time.h>

#define LINES (1L << 23)     // 512 MiB, if a cache line has 64 bytes
#define LINES_PER_PAGE 64L   // 4 KiB pages

struct line { int data[16]; };

static struct line * arena;

static double now(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return 1e9 * t.tv_sec + t.tv_nsec;
}

// For n a power of two, x -> (5x + 3) mod n goes through all of 0, 1, ..., n-1,
// before it repeats. For better mixing we use other constants, with the same property:
// the multiplier is 1 modulo 4, and the increment is odd.
static long next(long x, long n) { return (x * 1664525 + 1013904223) & (n - 1); }

static void in_order(void) {
  for (long i = 0; i < LINES; ++i) arena[i].data[0] += 3;
}

static void shuffled_in_page(void) {
  for (long page = 0; page < LINES; page += LINES_PER_PAGE)
    for (long i = 0, x = page / LINES_PER_PAGE % LINES_PER_PAGE; i < LINES_PER_PAGE; ++i) {
      arena[page + x].data[0] += 3;
      x = next(x, LINES_PER_PAGE);
    }
}

static void shuffled(void) {
  for (long i = 0, x = 0; i < LINES; ++i) {
    arena[x].data[0] += 3;
    x = next(x, LINES);
  }
}

static void measure(const char * name, void (*visit)(void)) {
  const int repetitions = 5;
  double start = now();
  for (int i = 0; i < repetitions; ++i) visit();
  printf("%-18s %5.1f ns/line\n", name, (now() - start) / repetitions / LINES);
}

int main() {
  arena = mmap(0, LINES * sizeof(struct line), PROT_READ|PROT_WRITE,
      MAP_PRIVATE|MAP_ANONYMOUS, -1, 0);
  if (arena == MAP_FAILED) { perror("mmap"); return EXIT_FAILURE; }
  in_order(); // so that all pages have frames
  measure("in order", in_order);
  measure("shuffled in page", shuffled_in_page);
  measure("shuffled", shuffled);
  for (long i = 0; i < LINES; ++i)
    if (arena[i].data[0] != 3 * 16) { fprintf(stderr, "bug\n"); return EXIT_FAILURE; }
}
