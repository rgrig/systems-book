// A small web server: threads, sockets, files, and a cache.
// It listens only on the loopback interface, and it is not meant for real use.
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <pthread.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

static void die(const char * what) { perror(what); exit(EXIT_FAILURE); }

static void * allocate(size_t size) {
  void * p = malloc(size);
  if (p == NULL) die("malloc");
  return p;
}

// ---- A queue of connections, protected by a monitor.

#define QUEUE_SIZE 64

int queue[QUEUE_SIZE];
int queue_start, queue_count;
pthread_mutex_t queue_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t not_empty = PTHREAD_COND_INITIALIZER;
pthread_cond_t not_full = PTHREAD_COND_INITIALIZER;

void put(int connection) {
  pthread_mutex_lock(&queue_mutex);
  while (queue_count == QUEUE_SIZE) pthread_cond_wait(&not_full, &queue_mutex);
  queue[(queue_start + queue_count++) % QUEUE_SIZE] = connection;
  pthread_cond_signal(&not_empty);
  pthread_mutex_unlock(&queue_mutex);
}

int get(void) {
  pthread_mutex_lock(&queue_mutex);
  while (queue_count == 0) pthread_cond_wait(&not_empty, &queue_mutex);
  int connection = queue[queue_start];
  queue_start = (queue_start + 1) % QUEUE_SIZE;
  --queue_count;
  pthread_cond_signal(&not_full);
  pthread_mutex_unlock(&queue_mutex);
  return connection;
}

// ---- A cache of files, with Clock replacement.

struct file {
  char * path;
  char * data;
  size_t size;
  int users; // how many pointers to this struct exist; protected by cache_mutex
};

struct slot { struct file * file; bool accessed; };

struct slot * cache;
int cache_size, cache_hand;
pthread_mutex_t cache_mutex = PTHREAD_MUTEX_INITIALIZER;

// The caller must hold cache_mutex.
void drop(struct file * f) {
  if (--f->users > 0) return;
  free(f->path); free(f->data); free(f);
}

// The caller must hold cache_mutex.
struct file * lookup(const char * path) {
  for (int i = 0; i < cache_size; ++i) {
    struct file * f = cache[i].file;
    if (f != NULL && strcmp(f->path, path) == 0) {
      cache[i].accessed = true;
      ++f->users;
      return f;
    }
  }
  return NULL;
}

// The caller must hold cache_mutex.
void insert(struct file * f) {
  if (cache_size == 0) return;
  while (cache[cache_hand].accessed) {
    cache[cache_hand].accessed = false;
    cache_hand = (cache_hand + 1) % cache_size;
  }
  struct slot * s = &cache[cache_hand];
  cache_hand = (cache_hand + 1) % cache_size;
  if (s->file != NULL) drop(s->file);
  s->file = f;
  s->accessed = true;
  ++f->users;
}

// Reads a file from disk. Returns NULL if that is not possible.
struct file * load(const char * path) {
  int fd = open(path, O_RDONLY);
  if (fd == -1) return NULL;
  struct stat info;
  if (fstat(fd, &info) == -1 || !S_ISREG(info.st_mode)) { close(fd); return NULL; }
  struct file * f = allocate(sizeof(struct file));
  *f = (struct file) {
    .path = strdup(path), .data = allocate(info.st_size + 1), .size = 0, .users = 1 };
  if (f->path == NULL) die("strdup");
  while (f->size < (size_t) info.st_size) {
    ssize_t r = read(fd, f->data + f->size, info.st_size - f->size);
    if (r <= 0) break; // error, or the file shrank in the meantime
    f->size += r;
  }
  close(fd);
  return f;
}

struct file * acquire_file(const char * path) {
  pthread_mutex_lock(&cache_mutex);
  struct file * f = lookup(path);
  pthread_mutex_unlock(&cache_mutex);
  if (f != NULL) return f;

  struct file * loaded = load(path); // slow, so we do not hold the mutex
  if (loaded == NULL) return NULL;

  pthread_mutex_lock(&cache_mutex);
  f = lookup(path); // did somebody else load it in the meantime?
  if (f == NULL) insert(f = loaded); else drop(loaded);
  pthread_mutex_unlock(&cache_mutex);
  return f;
}

void release_file(struct file * f) {
  pthread_mutex_lock(&cache_mutex);
  drop(f);
  pthread_mutex_unlock(&cache_mutex);
}

// ---- One conversation with a client.

bool write_all(int fd, const char * data, size_t size) {
  while (size > 0) {
    ssize_t w = write(fd, data, size);
    if (w == -1) return false;
    data += w; size -= w;
  }
  return true;
}

// Reads until the empty line that ends the headers.
bool read_request(int fd, char * buffer, size_t capacity) {
  size_t size = 0;
  while (size < capacity - 1) {
    ssize_t r = read(fd, buffer + size, capacity - 1 - size);
    if (r <= 0) return false;
    size += r;
    buffer[size] = 0;
    if (strstr(buffer, "\r\n\r\n") != NULL) return true;
  }
  return false;
}

void refuse(int fd, const char * status) {
  char answer[128];
  int n = snprintf(answer, sizeof answer,
      "HTTP/1.0 %s\r\nContent-Length: 0\r\n\r\n", status);
  write_all(fd, answer, n);
}

void serve(int connection) {
  char request[4096], path[1024], header[128];
  if (!read_request(connection, request, sizeof request)
      || sscanf(request, "GET %1023s HTTP/", path) != 1) {
    refuse(connection, "400 Bad Request");
    return;
  }
  const char * name = path;
  while (*name == '/') ++name; // all of them: "//etc/passwd" must not become "/etc/passwd"
  if (*name == 0) name = "index.html";
  struct file * f = strstr(name, "..") == NULL ? acquire_file(name) : NULL;
  if (f == NULL) {
    refuse(connection, "404 Not Found");
    return;
  }
  int n = snprintf(header, sizeof header,
      "HTTP/1.0 200 OK\r\nContent-Length: %zu\r\n\r\n", f->size);
  if (write_all(connection, header, n)) write_all(connection, f->data, f->size);
  release_file(f);
}

void * worker(void * unused) {
  (void) unused;
  while (true) {
    int connection = get();
    serve(connection);
    close(connection);
  }
}

// ---- Setup.

int main(int argc, char * argv[]) {
  if (argc != 5) {
    fprintf(stderr, "usage: %s port directory workers cache_size\n", argv[0]);
    return EXIT_FAILURE;
  }
  int workers = atoi(argv[3]);
  cache_size = atoi(argv[4]);
  if (workers < 1 || cache_size < 0) {
    fprintf(stderr, "need at least one worker, and a nonnegative cache size\n");
    return EXIT_FAILURE;
  }
  cache = calloc(cache_size + 1, sizeof(struct slot));
  if (cache == NULL) die("calloc");
  if (chdir(argv[2]) == -1) die("chdir");
  signal(SIGPIPE, SIG_IGN); // if a client leaves early, write returns -1

  int listening_socket = socket(AF_INET, SOCK_STREAM, 0);
  if (listening_socket == -1) die("socket");
  int yes = 1;
  setsockopt(listening_socket, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);
  struct sockaddr_in address = {
    .sin_family = AF_INET,
    .sin_port = htons(atoi(argv[1])),
    .sin_addr = { htonl(INADDR_LOOPBACK) }
  };
  if (bind(listening_socket, (struct sockaddr *) &address, sizeof address) == -1) die("bind");
  if (listen(listening_socket, 128) == -1) die("listen");

  for (int i = 0; i < workers; ++i) {
    pthread_t thread;
    if (pthread_create(&thread, NULL, worker, NULL) != 0) {
      fprintf(stderr, "cannot create thread\n");
      return EXIT_FAILURE;
    }
  }
  while (true) {
    int connection = accept(listening_socket, NULL, NULL);
    if (connection == -1) { perror("accept"); continue; }
    put(connection);
  }
}
