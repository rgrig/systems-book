// Is reading a file for the second time faster? And how long does it take to write
// something so that it survives a crash?
// usage: reread directory      (it needs 256 MiB, and it cleans up)
#define _GNU_SOURCE
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

enum { block = 1 << 12, file_size = 1 << 28, small_reads = 2000, small_writes = 200 };
static char buffer[1 << 20];

static void check(int ok, const char * what) {
  if (!ok) { perror(what); exit(EXIT_FAILURE); }
}

static double now(void) { // in microseconds
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return 1e6 * t.tv_sec + 1e-3 * t.tv_nsec;
}

static void forget(int fd) { // ask the kernel to drop its copy of the file
  check(posix_fadvise(fd, 0, 0, POSIX_FADV_DONTNEED) == 0, "posix_fadvise");
}

static double read_all(int fd) {
  double start = now();
  check(lseek(fd, 0, SEEK_SET) == 0, "lseek");
  for (long done = 0; done < file_size;) {
    ssize_t r = read(fd, buffer, sizeof(buffer));
    check(r > 0, "read");
    done += r;
  }
  return (now() - start) / 1e3;
}

static double read_random(int fd) {
  srandom(1); // the same blocks each time
  double start = now();
  for (int i = 0; i < small_reads; ++i)
    check(pread(fd, buffer, block, random() % (file_size / block) * (off_t) block) == block, "pread");
  return (now() - start) / small_reads;
}

static double append(int fd, int sync) {
  double start = now();
  for (int i = 0; i < small_writes; ++i) {
    check(write(fd, buffer, block) == block, "write");
    if (sync) check(fsync(fd) == 0, "fsync");
  }
  return (now() - start) / small_writes;
}

int main(int argc, char * argv[]) {
  if (argc != 2) { fprintf(stderr, "usage: %s directory\n", argv[0]); return EXIT_FAILURE; }
  int fd = open(argv[1], O_TMPFILE | O_RDWR, 0600); // has no name, so it goes away by itself
  check(fd != -1, "open");
  for (size_t i = 0; i < sizeof(buffer); ++i) buffer[i] = random();
  for (long done = 0; done < file_size;) {
    ssize_t w = write(fd, buffer, sizeof(buffer));
    check(w > 0, "write");
    done += w;
  }
  check(fsync(fd) == 0, "fsync");
  forget(fd);
  posix_fadvise(fd, 0, 0, POSIX_FADV_RANDOM); // do not guess what we read next
  printf("4 KiB at a random place, first time:  %7.1f us\n", read_random(fd));
  printf("4 KiB at a random place, second time: %7.1f us\n", read_random(fd));
  posix_fadvise(fd, 0, 0, POSIX_FADV_NORMAL);
  forget(fd);
  printf("whole file, first time:  %7.1f ms\n", read_all(fd));
  printf("whole file, second time: %7.1f ms\n", read_all(fd));
  printf("append 4 KiB:            %7.1f us\n", append(fd, 0));
  check(fsync(fd) == 0, "fsync");
  printf("append 4 KiB, and fsync: %7.1f us\n", append(fd, 1));
  close(fd);
}
