// Several clients ask for the same file, over and over. How many answers per second?
#include <arpa/inet.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

struct sockaddr_in address;
char request[1100];
int requests_per_client;

static void die(const char * what) { perror(what); exit(EXIT_FAILURE); }

void * client(void * result) {
  long bytes = 0;
  char * buffer = malloc(1 << 16);
  if (buffer == NULL) die("malloc");
  for (int i = 0; i < requests_per_client; ++i) {
    int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s == -1) die("socket");
    if (connect(s, (struct sockaddr *) &address, sizeof address) == -1) die("connect");
    if (write(s, request, strlen(request)) != (ssize_t) strlen(request)) die("write");
    ssize_t r, total = 0;
    while ((r = read(s, buffer, 1 << 16)) > 0) {
      if (total == 0 && strncmp(buffer, "HTTP/1.0 200", 12) != 0) {
        fprintf(stderr, "the server refused\n");
        exit(EXIT_FAILURE);
      }
      total += r;
    }
    if (r == -1) die("read");
    bytes += total;
    close(s);
  }
  free(buffer);
  *(long *) result = bytes;
  return NULL;
}

int main(int argc, char * argv[]) {
  if (argc != 5) {
    fprintf(stderr, "usage: %s port path clients requests_per_client\n", argv[0]);
    return EXIT_FAILURE;
  }
  address = (struct sockaddr_in) {
    .sin_family = AF_INET,
    .sin_port = htons(atoi(argv[1])),
    .sin_addr = { htonl(INADDR_LOOPBACK) }
  };
  snprintf(request, sizeof request, "GET %s HTTP/1.0\r\n\r\n", argv[2]);
  int clients = atoi(argv[3]);
  requests_per_client = atoi(argv[4]);
  if (clients < 1 || requests_per_client < 1) return EXIT_FAILURE;
  pthread_t threads[clients];
  long bytes[clients], total = 0;
  struct timespec start, stop;
  clock_gettime(CLOCK_MONOTONIC, &start);
  for (int i = 0; i < clients; ++i)
    if (pthread_create(&threads[i], NULL, client, &bytes[i]) != 0) return EXIT_FAILURE;
  for (int i = 0; i < clients; ++i) { pthread_join(threads[i], NULL); total += bytes[i]; }
  clock_gettime(CLOCK_MONOTONIC, &stop);
  double seconds = stop.tv_sec - start.tv_sec + 1e-9 * (stop.tv_nsec - start.tv_nsec);
  printf("%.0f requests/s, %.0f MiB/s\n",
      clients * requests_per_client / seconds, total / seconds / (1 << 20));
}
