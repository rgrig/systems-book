// How does the size of messages affect the speed of a TCP connection?
// Both ends are on this computer, so we measure the operating system, not a network.
#include <arpa/inet.h>
#include <netinet/tcp.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

enum { biggest = 1 << 20 };
static char buffer[biggest];

static void check(int ok, const char * what) {
  if (!ok) { perror(what); exit(EXIT_FAILURE); }
}

static double now(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return t.tv_sec + 1e-9 * t.tv_nsec;
}

static void write_all(int s, long size) {
  while (size > 0) {
    ssize_t w = write(s, buffer, size);
    check(w > 0, "write");
    size -= w;
  }
}

// Reads everything, and then says so. If echo is set, it answers each message.
static void server(int listening, int echo) {
  int s = accept(listening, NULL, NULL);
  check(s != -1, "accept");
  ssize_t r;
  while ((r = read(s, buffer, biggest)) > 0) if (echo) write_all(s, r);
  check(r == 0, "read");
  if (!echo) write_all(s, 1);
  _exit(EXIT_SUCCESS); // exit would print again what is still buffered by stdout
}

static int start(int echo, pid_t * child) { // returns a socket connected to a new server
  struct sockaddr_in address = {.sin_family = AF_INET}; // any free port
  address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  socklen_t size = sizeof(address);
  int listening = socket(AF_INET, SOCK_STREAM, 0), s = socket(AF_INET, SOCK_STREAM, 0);
  check(listening != -1 && s != -1, "socket");
  check(bind(listening, (struct sockaddr *) &address, size) == 0, "bind");
  check(getsockname(listening, (struct sockaddr *) &address, &size) == 0, "getsockname");
  check(listen(listening, 1) == 0, "listen");
  *child = fork();
  check(*child != -1, "fork");
  if (*child == 0) { close(s); server(listening, echo); }
  close(listening);
  check(connect(s, (struct sockaddr *) &address, size) == 0, "connect");
  return s;
}

int main() {
  pid_t child;
  printf("%8s %12s %10s\n", "bytes", "ns/message", "Mb/s");
  for (long size = 1; size <= biggest; size *= 4) {
    long count = 200000;
    if (count * size > 1L << 31) count = (1L << 31) / size;
    int s = start(0, &child);
    double begin = now();
    for (long i = 0; i < count; ++i) write_all(s, size);
    shutdown(s, SHUT_WR);
    check(read(s, buffer, 1) == 1, "read"); // now the server has everything
    double t = now() - begin;
    printf("%8ld %12.0f %10.0f\n", size, 1e9 * t / count, 8e-6 * size * count / t);
    close(s);
    waitpid(child, NULL, 0);
  }

  const int rounds = 50000;
  int s = start(1, &child);
  double begin = now();
  for (int i = 0; i < rounds; ++i) {
    write_all(s, 1);
    check(read(s, buffer, 1) == 1, "read");
  }
  printf("round trip: %.0f us\n", 1e6 * (now() - begin) / rounds);
  close(s);
  waitpid(child, NULL, 0);
}
