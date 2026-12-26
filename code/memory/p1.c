#include <stdio.h>
#include <stdlib.h>

int main() {
  int n; scanf("%d", &n);
  int *x = malloc(sizeof(int) * n);
  for (int i = 0; i < n; ++i) scanf("%d",&x[i]);
  int j; scanf("%d", &j);
  printf("%d\n", x[j]);
  free(x);
}
