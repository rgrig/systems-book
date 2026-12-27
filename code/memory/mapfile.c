// Reads a file without calling read.
// usage: mapfile directory      (it needs 64 MiB, and it cleans up)
#define _GNU_SOURCE
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <time.h>
#include <unistd.h>

enum { page = 1 << 12, pages = 1 << 14 };

static void check(int ok, const char * what) {
  if (!ok) { perror(what); exit(EXIT_FAILURE); }
}

static void touch_all(int fd, const char * name) {
  char * p = mmap(0, (size_t) page * pages, PROT_READ, MAP_SHARED, fd, 0);
  check(p != MAP_FAILED, "mmap");
  struct rusage before, after;
  struct timespec start, stop;
  getrusage(RUSAGE_SELF, &before);
  clock_gettime(CLOCK_MONOTONIC, &start);
  for (long i = 0; i < pages; ++i) check(*(volatile char *) (p + i * page) == 1, "content");
  clock_gettime(CLOCK_MONOTONIC, &stop);
  getrusage(RUSAGE_SELF, &after);
  double ns = 1e9 * (stop.tv_sec - start.tv_sec) + (stop.tv_nsec - start.tv_nsec);
  printf("%-24s %6.0f ns/page  major faults %5ld  minor faults %5ld\n", name, ns / pages,
      after.ru_majflt - before.ru_majflt, after.ru_minflt - before.ru_minflt);
  munmap(p, (size_t) page * pages);
}

int main(int argc, char * argv[]) {
  if (argc != 2) { fprintf(stderr, "usage: %s directory\n", argv[0]); return EXIT_FAILURE; }
  int fd = open(argv[1], O_TMPFILE | O_RDWR, 0600); // has no name, so it goes away by itself
  check(fd != -1, "open");
  char content[page];
  memset(content, 1, page);
  for (int i = 0; i < pages; ++i) check(write(fd, content, page) == page, "write");
  check(fsync(fd) == 0, "fsync");
  check(posix_fadvise(fd, 0, 0, POSIX_FADV_DONTNEED) == 0, "posix_fadvise");
  printf("%d pages\n", pages);
  touch_all(fd, "file only on the disk");
  touch_all(fd, "file in the page cache");

  char * p = mmap(0, page, PROT_READ|PROT_WRITE, MAP_SHARED, fd, 0);
  check(p != MAP_FAILED, "mmap");
  p[0] = 'x'; // no call to write
  check(pread(fd, content, 1, 0) == 1, "pread");
  printf("after p[0] = 'x', the file starts with '%c'\n", content[0]);
}
