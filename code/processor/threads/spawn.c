// How long does it take to start a process or a thread, and to wait for it?
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static double now(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return 1e6 * t.tv_sec + 1e-3 * t.tv_nsec;
}

void * nothing(void * unused) { return unused; }

int main(int argc, char * argv[]) {
  const int repetitions = 1000;
  size_t megabytes = argc > 1 ? atoi(argv[1]) : 0;
  size_t size = megabytes << 20;
  volatile char * ballast = malloc(size + 1); // volatile, so that the compiler keeps the writes
  if (ballast == NULL) return EXIT_FAILURE;
  for (size_t i = 0; i < size; i += 4096) ballast[i] = 1; // so that the pages have frames

  double start = now();
  for (int i = 0; i < repetitions; ++i) {
    pthread_t thread;
    if (pthread_create(&thread, NULL, nothing, NULL) != 0) return EXIT_FAILURE;
    pthread_join(thread, NULL);
  }
  double middle = now();
  for (int i = 0; i < repetitions; ++i) {
    pid_t child = fork();
    if (child == -1) return EXIT_FAILURE;
    if (child == 0) _exit(EXIT_SUCCESS);
    waitpid(child, NULL, 0);
  }
  double stop = now();
  printf("thread %.0f us, process %.0f us\n",
      (middle - start) / repetitions, (stop - middle) / repetitions);
}
