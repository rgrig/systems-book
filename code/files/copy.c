#include <fcntl.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

// usage: copy source target [buffer_size]

int main(int argc, char * argv[]) {
  if (argc != 3 && argc != 4) return 1;
  long buffer_size = argc == 4 ? atol(argv[3]) : 1 << 20; // default is 1 MiB
  if (buffer_size < 1) return 1;
  int in_file = open(argv[1], O_RDONLY);
  int out_file = open(argv[2], O_WRONLY|O_CREAT|O_TRUNC, 0666);
  if (in_file == -1 || out_file == -1) return 2;
  char * buffer = malloc(buffer_size);
  if (buffer == NULL) return 5;
  while (1) {
    ssize_t r = read(in_file, buffer, buffer_size);
    if (r == -1) return 3;
    if (r == 0) break;
    ssize_t w = 0;
    while (w < r) {
      ssize_t k = write(out_file, buffer + w, r - w);
      if (k == -1) return 4;
      w += k;
    }
  }
  free(buffer);
  close(in_file);
  close(out_file);
}
