// How long does a context switch take?
// Two threads (or processes) pass a byte back and forth, through pipes. If they are on the
// same core, then each pass forces a context switch.
// usage: switch alone|threads|processes cpu1 cpu2 [kilobytes]
//   Between passes, each reads that many kilobytes of its own memory.
//   With "alone", one thread does the same work, but passes the byte to itself.
#define _GNU_SOURCE
#include <pthread.h>
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

enum { rounds = 20000, warmup = 1000 };

static int there[2], back[2];
static int cpu[2];
static size_t bytes;

static void check(int ok, const char * what) {
  if (!ok) { perror(what); exit(EXIT_FAILURE); }
}

static void stay_on(int c) {
  cpu_set_t mask;
  CPU_ZERO(&mask);
  CPU_SET(c, &mask);
  check(sched_setaffinity(0, sizeof(mask), &mask) == 0, "sched_setaffinity");
}

static double now(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return 1e9 * t.tv_sec + t.tv_nsec;
}

static char * working_set(void) {
  char * p = malloc(bytes + 1);
  check(p != NULL, "malloc");
  return memset(p, 1, bytes + 1); // so that it has frames of its own
}

static void work(const char * p) {
  for (size_t i = 0; i < bytes; i += 64) (void) *(volatile const char *) (p + i);
}

static void send(int fd) { check(write(fd, "x", 1) == 1, "write"); }
static void receive(int fd) { char c; check(read(fd, &c, 1) == 1, "read"); }

static void * partner(void * unused) {
  (void) unused;
  stay_on(cpu[1]);
  char * p = working_set();
  for (int i = 0; i < warmup + rounds; ++i) { receive(there[0]); work(p); send(back[1]); }
  free(p);
  return NULL;
}

int main(int argc, char * argv[]) {
  if (argc != 4 && argc != 5) {
    fprintf(stderr, "usage: %s alone|threads|processes cpu1 cpu2 [kilobytes]\n", argv[0]);
    return EXIT_FAILURE;
  }
  int alone = strcmp(argv[1], "alone") == 0, threads = strcmp(argv[1], "threads") == 0;
  cpu[0] = atoi(argv[2]); cpu[1] = atoi(argv[3]);
  bytes = argc == 5 ? 1024 * strtoul(argv[4], NULL, 10) : 0;
  check(pipe(there) == 0 && pipe(back) == 0, "pipe");
  pthread_t thread;
  if (threads) {
    check(pthread_create(&thread, NULL, partner, NULL) == 0, "pthread_create");
  } else if (!alone) {
    pid_t child = fork();
    check(child != -1, "fork");
    if (child == 0) { partner(NULL); _exit(EXIT_SUCCESS); }
  }
  stay_on(cpu[0]);
  char * p = working_set();
  double start = 0;
  for (int i = 0; i < warmup + rounds; ++i) {
    if (i == warmup) start = now();
    work(p);
    send(there[1]);
    receive(alone ? there[0] : back[0]);
  }
  // In a round, two bytes are passed; except if we are alone.
  printf("%.0f ns/pass\n", (now() - start) / rounds / (alone ? 1 : 2));
  if (threads) pthread_join(thread, NULL); else if (!alone) wait(NULL);
  free(p);
}
