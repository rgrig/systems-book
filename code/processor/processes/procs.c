#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

int main(int argc, char* argv[]) {
  if (argc != 2) return EXIT_FAILURE;
  int count; sscanf(argv[1], "%d", &count);
  int (*pipes)[2] = malloc(sizeof(int[2]) * count);
  for (int i = 0; i < count; ++i) {
    pipe(pipes[i]);
    printf("pipes %d %d\n", pipes[i][0], pipes[i][1]);
    fflush(stdout); // otherwise, children inherit (and print) what is buffered
    if (fork() == 0) { // child
      close(pipes[i][0]);
      FILE * out = fdopen(pipes[i][1], "w");
      fprintf(out, "child %d\n", i);
      fflush(out);
      return EXIT_SUCCESS;
    }
    close(pipes[i][1]); // otherwise, we would never see the end of file
  }
  char * line = NULL;
  size_t linelen = 0;
  for (int i = 0; i < count; ++i) {
    FILE * in = fdopen(pipes[i][0], "r");
    while (getline(&line, &linelen, in) != -1) printf("got: %s", line);
    fclose(in);
  }
  free(line);
  free(pipes);
  for (int i = 0; i < count; ++i) wait(0);
  return EXIT_SUCCESS;
}
