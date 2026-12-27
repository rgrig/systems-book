// Compares three ways to manage an array of cells: first fit, best fit, buddy system.
// All the bookkeeping is done inside the array.
// usage: fit memory [seed]    how much of the memory can be used, before malloc fails?
//        fit time [seed]      how long do malloc and free take?
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int * m;       // the array
static int size;      // how many cells it has
static long visited;  // how many free blocks we looked at

struct policy {
  const char * name;
  void (*init)(void);
  int (*alloc)(int n);    // returns 0 on failure
  void (*release)(int j);
  void (*holes)(int * count, int * total, int * biggest);
};

// First fit and best fit. As in p2.c, cells 0 and 1 are the head of the free list, and
// cell 2 is a used block, so that the head is never glued to a real block.

static void list_init(void) {
  m[0] = 2; m[1] = 3; m[2] = 1; m[3] = size - 3; m[4] = size;
}

static int carve(int i, int n) { // uses the free block that comes after i
  int j = m[i + 1];
  m[j + n + 1] = m[j] - n - 1;
  m[j + n + 2] = m[j + 1];
  m[i + 1] = j + n + 1;
  m[j] = n + 1;
  return j + 1;
}

static int first_alloc(int n) {
  for (int i = 0; m[i + 1] < size; i = m[i + 1]) {
    ++visited;
    if (m[m[i + 1]] >= n + 3) return carve(i, n);
  }
  return 0;
}

static int best_alloc(int n) {
  int best = -1;
  for (int i = 0; m[i + 1] < size; i = m[i + 1]) {
    ++visited;
    int s = m[m[i + 1]];
    if (s >= n + 3 && (best == -1 || s < m[m[best + 1]])) best = i;
  }
  return best == -1 ? 0 : carve(best, n);
}

static void list_release(int j) {
  int i = 0;
  --j;
  while (m[i + 1] < j) { ++visited; i = m[i + 1]; }
  int k = m[i + 1];
  m[j + 1] = k;
  m[i + 1] = j;
  if (k < size && j + m[j] == k) { m[j] += m[k]; m[j + 1] = m[k + 1]; }
  if (i + m[i] == j) { m[i] += m[j]; m[i + 1] = m[j + 1]; }
}

static void list_holes(int * count, int * total, int * biggest) {
  *count = *total = *biggest = 0;
  for (int j = m[1]; j < size; j = m[j + 1]) {
    ++*count;
    *total += m[j];
    if (m[j] > *biggest) *biggest = m[j];
  }
}

// The buddy system. The first cell of a used block of order k is k; the first cell of a
// free block of order k is -k. The latter is unambiguous because k is at least 1.

#define ORDERS 31
static int head[ORDERS]; // -1 means empty

static int * find(int k, int j) { // the arrow that points to j, or would point to j
  int * p = &head[k];
  while (*p != -1 && *p < j) { ++visited; p = &m[*p + 1]; }
  return p;
}

static void insert(int k, int j) {
  int * p = find(k, j);
  m[j] = -k;
  m[j + 1] = *p;
  *p = j;
}

static void buddy_init(void) {
  int top = 0;
  while (1 << top < size) ++top;
  assert (1 << top == size);
  for (int k = 0; k < ORDERS; ++k) head[k] = -1;
  insert(top, 0);
}

static int buddy_alloc(int n) {
  int want = 1;
  while (1 << want < n + 1) ++want;
  int k = want;
  while (k < ORDERS && head[k] == -1) ++k;
  if (k == ORDERS) return 0;
  ++visited;
  int j = head[k];
  head[k] = m[j + 1];
  while (k > want) { --k; insert(k, j + (1 << k)); }
  m[j] = want;
  return j + 1;
}

static void buddy_release(int j) {
  int k = m[--j];
  while (1 << k < size && m[j ^ 1 << k] == -k) {
    int buddy = j ^ 1 << k;
    *find(k, buddy) = m[buddy + 1];
    if (buddy < j) j = buddy;
    ++k;
  }
  insert(k, j);
}

static void buddy_holes(int * count, int * total, int * biggest) {
  *count = *total = *biggest = 0;
  for (int k = 0; k < ORDERS; ++k)
    for (int j = head[k]; j != -1; j = m[j + 1]) {
      ++*count;
      *total += 1 << k;
      *biggest = 1 << k;
    }
}

static const struct policy policies[] = {
  {"first fit", list_init, first_alloc, list_release, list_holes},
  {"best fit", list_init, best_alloc, list_release, list_holes},
  {"buddy", buddy_init, buddy_alloc, buddy_release, buddy_holes},
};
#define POLICIES 3

// Workloads

static unsigned long initial_seed = 20261227, seed;
static int below(int n) { // xorshift
  seed ^= seed << 13; seed ^= seed >> 7; seed ^= seed << 17;
  return seed % n;
}
static int uniform(void) { return 1 + below(100); }
static int skewed(void) { return 1 + below(1 << below(11)); } // small ones are common

struct block { int address, n; };

// Allocate until the memory is full; then, free random blocks until there is space; repeat.
static void measure_memory(const struct policy * p, const char * name, int (*draw)(void)) {
  const int operations = 300000;
  struct block * live = malloc(size * sizeof(struct block));
  if (live == NULL) exit(EXIT_FAILURE);
  int count = 0, samples = 0;
  long requested = 0;
  double requested_share = 0, free_share = 0, external = 0, ratio = 0;
  seed = initial_seed;
  p->init();
  for (int t = 0; t < operations; ++t) {
    int n = draw(), a;
    while ((a = p->alloc(n)) == 0) {
      if (t > operations / 3) { // by now, the initial state should be forgotten
        int holes, total, biggest;
        p->holes(&holes, &total, &biggest);
        ++samples;
        requested_share += 100.0 * requested / size;
        free_share += 100.0 * total / size;
        if (total > 0) external += 1 - (double) biggest / total;
        ratio += (double) holes / count;
      }
      int i = below(count);
      p->release(live[i].address);
      requested -= live[i].n;
      live[i] = live[--count];
    }
    live[count++] = (struct block) {a, n};
    requested += n;
  }
  requested_share /= samples; free_share /= samples;
  printf("%-8s %-10s requested %4.1f%%  overhead %4.1f%%  free %4.1f%%"
      "  external fragmentation %.2f  free/used blocks %.2f\n",
      name, p->name, requested_share, 100 - requested_share - free_share, free_share,
      external / samples, ratio / samples);
  free(live);
}

static double now(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return 1e9 * t.tv_sec + t.tv_nsec;
}

// Keep the number of blocks constant: free a random one, allocate another one.
// If p is NULL, then use the standard library.
static void measure_time(const struct policy * p, int count) {
  const int warmup = 10 * count, operations = 100000;
  void ** block = malloc(count * sizeof(void *));
  int * address = malloc(count * sizeof(int));
  if (block == NULL || address == NULL) exit(EXIT_FAILURE);
  double start = 0;
  seed = initial_seed;
  if (p != NULL) p->init();
  for (int t = -count - warmup; t < operations; ++t) {
    if (t == 0) { start = now(); visited = 0; }
    bool fill = t < -warmup;
    int i = fill ? t + count + warmup : below(count), n = uniform();
    if (p != NULL) {
      if (!fill) p->release(address[i]);
      if ((address[i] = p->alloc(n)) == 0) { fprintf(stderr, "full\n"); exit(EXIT_FAILURE); }
    } else {
      if (!fill) free(block[i]);
      if ((block[i] = malloc(n * sizeof(int))) == NULL) exit(EXIT_FAILURE);
      *(int *) block[i] = n; // like the others, touch the memory
    }
  }
  printf("%6d blocks  %-10s %8.0f ns", count, p ? p->name : "glibc", (now() - start) / operations);
  if (p != NULL) printf("  %7.1f free blocks visited", (double) visited / operations);
  printf("\n");
  if (p == NULL) for (int i = 0; i < count; ++i) free(block[i]);
  free(block);
  free(address);
}

int main(int argc, char * argv[]) {
  bool time = argc >= 2 && strcmp(argv[1], "time") == 0;
  if (argc == 3) initial_seed = strtoul(argv[2], NULL, 10);
  if (argc < 2 || argc > 3 || initial_seed == 0 || (!time && strcmp(argv[1], "memory") != 0)) {
    fprintf(stderr, "usage: %s memory|time [seed]\n", argv[0]);
    return EXIT_FAILURE;
  }
  size = time ? 1 << 20 : 1 << 16;
  m = malloc(size * sizeof(int));
  if (m == NULL) return EXIT_FAILURE;
  if (time) {
    for (int count = 100; count <= 10000; count *= 10) {
      for (int i = 0; i < POLICIES; ++i) measure_time(&policies[i], count);
      measure_time(NULL, count);
    }
  } else {
    for (int i = 0; i < POLICIES; ++i) measure_memory(&policies[i], "uniform", uniform);
    for (int i = 0; i < POLICIES; ++i) measure_memory(&policies[i], "skewed", skewed);
  }
  free(m);
}
