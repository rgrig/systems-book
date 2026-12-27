// How does the operating system share cores between threads that never wait?
// usage: share threads cpu...
//   For two seconds, each thread keeps looking at the clock. If the clock jumps, then the
//   thread was interrupted. Only the listed cpus are used.
#define _GNU_SOURCE
#include <pthread.h>
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static double start; // in ms, like all times here

static double read_clock(clockid_t id) {
  struct timespec t;
  clock_gettime(id, &t);
  return 1e3 * t.tv_sec + 1e-6 * t.tv_nsec;
}

struct result { double runtime; int turns; };

static void * spin(void * p) {
  struct result * r = p;
  const double duration = 2000, jump = 0.5; // short interruptions are not context switches
  double last, t;
  while ((last = read_clock(CLOCK_MONOTONIC)) < start) ;
  r->turns = 1;
  double cpu = read_clock(CLOCK_THREAD_CPUTIME_ID);
  while ((t = read_clock(CLOCK_MONOTONIC)) < start + duration) {
    if (t - last > jump) ++r->turns;
    last = t;
  }
  r->runtime = (read_clock(CLOCK_THREAD_CPUTIME_ID) - cpu) / duration;
  return NULL;
}

int main(int argc, char * argv[]) {
  int n = argc > 2 ? atoi(argv[1]) : 0;
  if (n < 1) { fprintf(stderr, "usage: %s threads cpu...\n", argv[0]); return EXIT_FAILURE; }
  cpu_set_t mask;
  CPU_ZERO(&mask);
  for (int i = 2; i < argc; ++i) CPU_SET(atoi(argv[i]), &mask);
  // The threads we create inherit the affinity.
  if (sched_setaffinity(0, sizeof(mask), &mask) != 0) { perror("affinity"); return EXIT_FAILURE; }
  start = read_clock(CLOCK_MONOTONIC) + 100;
  pthread_t threads[n];
  struct result results[n];
  for (int i = 0; i < n; ++i)
    if (pthread_create(&threads[i], NULL, spin, &results[i]) != 0) return EXIT_FAILURE;
  for (int i = 0; i < n; ++i) {
    pthread_join(threads[i], NULL);
    printf("thread %d: runs %4.1f%% of the time, on average %.1f ms at a time\n",
        i, 100 * results[i].runtime, 2000 * results[i].runtime / results[i].turns);
  }
}
