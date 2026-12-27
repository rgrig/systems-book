// Sends numbers over UDP, through a channel that we make unreliable on purpose.
// Each message is repeated until it is acknowledged (this is called stop-and-wait).
// usage: reliable count loss duplication delay modulus
//   loss, duplication, delay: probabilities, for each packet
//   modulus: sequence numbers are sent modulo this; 1 means no sequence numbers
#include <arpa/inet.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

enum { timeout_ms = 1, patience_ms = 200 };

struct packet { int number, payload; };

static double loss, duplication, delay;
static int modulus;

static void check(int ok, const char * what) {
  if (!ok) { perror(what); exit(EXIT_FAILURE); }
}

static int happens(double probability) { return drand48() < probability; }

// If the receiver is gone, then sending fails; that's just one more way to lose a packet.
static void unreliable_send(int s, struct packet p) {
  static struct packet late;
  static int have_late = 0;
  if (have_late && happens(0.2)) { send(s, &late, sizeof(late), 0); have_late = 0; }
  if (happens(loss)) return;
  if (!have_late && happens(delay)) { late = p; have_late = 1; return; }
  send(s, &p, sizeof(p), 0);
  if (happens(duplication)) send(s, &p, sizeof(p), 0);
}

static int receive(int s, struct packet * p, int milliseconds) {
  struct pollfd f = {.fd = s, .events = POLLIN};
  return poll(&f, 1, milliseconds) == 1 && recv(s, p, sizeof(*p), 0) == sizeof(*p);
}

static int acknowledged(int s, int number) {
  struct packet ack;
  while (receive(s, &ack, timeout_ms)) if (ack.number == number) return 1;
  return 0;
}

static void sender(int s, int count) {
  long sent = 0;
  for (int k = 0; k < count; ++k) {
    do {
      unreliable_send(s, (struct packet) {k % modulus, k});
      ++sent;
    } while (!acknowledged(s, k % modulus));
  }
  printf("sent %.2f packets/message; ", (double) sent / count);
  fflush(stdout);
}

static void receiver(int s, int count) {
  int expected = 0, wrong = 0;
  struct packet p;
  while (receive(s, &p, patience_ms)) {
    if (p.number == expected % modulus) {
      wrong += p.payload != expected; // the protocol can't see this, only we can
      ++expected;
    }
    unreliable_send(s, (struct packet) {p.number, 0});
  }
  printf("delivered %d messages out of %d, %d wrong\n", expected, count, wrong);
}

int main(int argc, char * argv[]) {
  if (argc != 6 || atoi(argv[5]) < 1) {
    fprintf(stderr, "usage: %s count loss duplication delay modulus\n", argv[0]);
    return EXIT_FAILURE;
  }
  int count = atoi(argv[1]);
  loss = atof(argv[2]); duplication = atof(argv[3]); delay = atof(argv[4]);
  modulus = atoi(argv[5]);

  int s[2];
  struct sockaddr_in address[2];
  for (int i = 0; i < 2; ++i) {
    s[i] = socket(AF_INET, SOCK_DGRAM, 0);
    check(s[i] != -1, "socket");
    address[i] = (struct sockaddr_in) {.sin_family = AF_INET}; // any free port
    address[i].sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    socklen_t size = sizeof(address[i]);
    check(bind(s[i], (struct sockaddr *) &address[i], size) == 0, "bind");
    check(getsockname(s[i], (struct sockaddr *) &address[i], &size) == 0, "getsockname");
  }
  for (int i = 0; i < 2; ++i)
    check(connect(s[i], (struct sockaddr *) &address[1 - i], sizeof(address[0])) == 0, "connect");

  pid_t child = fork();
  check(child != -1, "fork");
  srand48(child == 0 ? 1 : 2);
  if (child == 0) { sender(s[0], count); return EXIT_SUCCESS; }
  receiver(s[1], count);
  wait(NULL);
}
