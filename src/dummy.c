#include <stdio.h>

void main(void)
{
  int a[5][7];

  printf("5x7xsizeof(int) %ld\n", 5*7*sizeof(int));
  printf("a: %p size: %ld\n", a, sizeof(a));
  printf("&(a[0]): %p &(a[0][0]): %p\n", &(a[0]), &(a[0][0]));
  printf("&(a[1]): %p &(a[1][0]): %p\n", &(a[1]), &(a[1][0]));
  printf("&(a[1][0]): %p &(a[0][1]): %p\n", &(a[1][0]), &(a[0][1]));

  printf("&(a[1][0]) - a: %ld &(a[0][1]) - a: %ld\n",
	 (char*)&(a[1][0]) - (char*)a, (char*)&(a[0][1])- (char*) a);

  int* b;

  b = a[0];

  int* c[];

   c = a;
}
