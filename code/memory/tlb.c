// What does it cost to translate addresses?
// We visit n cache lines in random order, again and again. In all three experiments the
// number of cache lines is the same; what differs is the number of pages they are on.
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <time.h>

enum { line = 64, page = 1 << 12, huge_page = 1 << 21, most = 1 << 17 };

static double now(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return 1e9 * t.tv_sec + t.tv_nsec;
}

static char * map(size_t size, int advice) {
  char * p = mmap(0, size + huge_page, PROT_READ|PROT_WRITE, MAP_PRIVATE|MAP_ANONYMOUS, -1, 0);
  if (p == MAP_FAILED) { perror("mmap"); exit(EXIT_FAILURE); }
  p += huge_page - (size_t) p % huge_page; // align, so that huge pages are possible
  if (madvise(p, size, advice) != 0) { perror("madvise"); exit(EXIT_FAILURE); }
  return p;
}

static char * packed(char * arena, long i) { return arena + i * line; }

// The line within the page is chosen in an irregular way. Otherwise, many lines would compete
// for the same few places in the cache, and we would measure that instead.
static char * spread(char * arena, long i) {
  long k = (unsigned) i * 2654435769u >> 26; // from 0 to 63
  return arena + i * page + k * line;
}

static double measure(char * arena, char * place(char *, long), long n) {
  static long order[most];
  for (long i = 0; i < n; ++i) order[i] = i;
  for (long i = n - 1; i > 0; --i) {
    long j = random() % (i + 1), t = order[i];
    order[i] = order[j]; order[j] = t;
  }
  // Each line contains the address of the next one, so the processor can't work ahead.
  for (long i = 0; i < n; ++i)
    *(char **) place(arena, order[i]) = place(arena, order[(i + 1) % n]);
  const long steps = 1 << 21;
  char * volatile p = place(arena, order[0]);
  char * q = p;
  for (long i = 0; i < n; ++i) q = *(char **) q; // warm up
  double start = now();
  for (long i = 0; i < steps; ++i) q = *(char **) q;
  double stop = now();
  p = q; // so that the compiler keeps the loop
  return (stop - start) / steps;
}

int main() {
  char * small = map((size_t) most * page, MADV_NOHUGEPAGE);
  char * huge = map((size_t) most * page, MADV_HUGEPAGE);
  printf("%8s %8s %8s %8s   (ns/access)\n", "lines", "packed", "spread", "huge");
  for (long n = 16; n <= most; n *= 2)
    printf("%8ld %8.1f %8.1f %8.1f\n", n, measure(small, packed, n),
        measure(small, spread, n), measure(huge, spread, n));
}
