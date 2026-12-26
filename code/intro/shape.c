#include <stdio.h>
#include <stdlib.h>

struct point {
  int x, y;
};

struct list {
  struct point point;
  struct list * next;
};

int len(struct list * p) {
  if (p == NULL) return 0;
  return 1 + len(p->next);
}

void release(struct list * p) {
  struct list * q = p;
  while (q != NULL) {
    p = q;
    q = p->next;
    free(p);
  }
}

int main() {
  struct list * polygon = NULL;
  while (1) {
    struct point p;
    if (scanf("%d %d",&p.x,&p.y) != 2) break;
    struct list * node = malloc(sizeof(struct list));
    node->point = p;
    node->next = polygon;
    polygon = node;
  }
  printf("%d\n",len(polygon));
  release(polygon);
  polygon = NULL;
}
