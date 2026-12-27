// Several threads increment one counter. Is it better to have them on many cores, or on one?
// usage: affinity threads cpu...
#define _GNU_SOURCE
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

enum { total = 1 << 24 };
static atomic_int counter;
static int thread_count;

static void * thread_main(void * unused) {
  (void) unused;
  // A local copy, because thread_count may be on the same cache line as counter.
  const int increments = total / thread_count;
  for (int i = 0; i < increments; ++i) ++counter;
  return NULL;
}

static double now(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return 1e9 * t.tv_sec + t.tv_nsec;
}

int main(int argc, char * argv[]) {
  thread_count = argc > 2 ? atoi(argv[1]) : 0;
  if (thread_count < 1) {
    fprintf(stderr, "usage: %s threads cpu...\n", argv[0]);
    return EXIT_FAILURE;
  }
  cpu_set_t cpu_mask;
  CPU_ZERO(&cpu_mask);
  for (int i = 2; i < argc; ++i) CPU_SET(atoi(argv[i]), &cpu_mask);
  // The threads we create inherit the affinity.
  if (sched_setaffinity(0, sizeof(cpu_set_t), &cpu_mask) != 0) {
    perror("sched_setaffinity");
    return EXIT_FAILURE;
  }
  pthread_t threads[thread_count];
  double start = now();
  for (int i = 0; i < thread_count; ++i)
    if (pthread_create(&threads[i], NULL, thread_main, NULL) != 0) return EXIT_FAILURE;
  for (int i = 0; i < thread_count; ++i) pthread_join(threads[i], NULL);
  printf("%.1f ns/increment\n", (now() - start) / counter);
}
