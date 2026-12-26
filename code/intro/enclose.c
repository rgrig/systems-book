#include <stdio.h>
int main() {
  int minX, minY, maxX, maxY;
  if (scanf("%d %d",&minX,&minY) != 2) {
    fprintf(stderr,"no point in input\n");
    return 1;
  }
  maxX = minX;
  maxY = minY;
  while (1) {
    int x, y;
    if (scanf("%d %d",&x,&y) != 2) break;
    if (x < minX) minX = x;
    if (x > maxX) maxX = x;
    if (y < minY) minY = y;
    if (y > maxY) maxY = y;
  }
  printf("%d %d %d %d\n",minX,minY,maxX,maxY);
}
