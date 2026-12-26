// Several threads increment the same counter. How many increments get lost,
// and how much does it cost not to lose any?
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// Without volatile, the compiler may replace the loop by one big addition.
volatile int plain_counter;
int protected_counter;
atomic_int atomic_counter;
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

int iterations;

void * plain(void * unused) {
  (void) unused;
  for (int i = 0; i < iterations; ++i) ++plain_counter;
  return NULL;
}

void * with_mutex(void * unused) {
  (void) unused;
  for (int i = 0; i < iterations; ++i) {
    pthread_mutex_lock(&mutex);
    ++protected_counter;
    pthread_mutex_unlock(&mutex);
  }
  return NULL;
}

void * with_atomic(void * unused) {
  (void) unused;
  for (int i = 0; i < iterations; ++i) ++atomic_counter;
  return NULL;
}

int main(int argc, char * argv[]) {
  if (argc != 4) {
    fprintf(stderr, "usage: %s plain|mutex|atomic threads iterations\n", argv[0]);
    return EXIT_FAILURE;
  }
  void * (*body)(void *) =
    strcmp(argv[1], "mutex") == 0 ? with_mutex :
    strcmp(argv[1], "atomic") == 0 ? with_atomic : plain;
  int thread_count = atoi(argv[2]);
  iterations = atoi(argv[3]);
  if (thread_count < 1 || iterations < 1) return EXIT_FAILURE;
  pthread_t threads[thread_count];
  struct timespec start, stop;
  clock_gettime(CLOCK_MONOTONIC, &start);
  for (int i = 0; i < thread_count; ++i)
    if (pthread_create(&threads[i], NULL, body, NULL) != 0) return EXIT_FAILURE;
  for (int i = 0; i < thread_count; ++i) pthread_join(threads[i], NULL);
  clock_gettime(CLOCK_MONOTONIC, &stop);
  double ns = 1e9 * (stop.tv_sec - start.tv_sec) + (stop.tv_nsec - start.tv_nsec);
  double expected = (double) thread_count * iterations;
  int counter = plain_counter + protected_counter + atomic_counter; // two of them are 0
  printf("%d out of %.0f (%.1f%% lost), %.1f ns/increment\n",
      counter, expected, 100 * (1 - counter / expected), ns / expected);
}
