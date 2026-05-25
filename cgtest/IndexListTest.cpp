#include "geometry/IndexList.h"
#include <vector>

void
indexListTest()
{
  puts("**IndexList Test");

  cg::IndexList il;

  for (int i = 0; i < 10; ++i)
    il.add(i);
  for (auto it = il.begin(); it != il.end(); it++)
    printf("%d\n", *it);

  auto it = il.begin();

  for (int i = 0; i < 10; ++i)
    if (i < 5)
      it++;
    else
      il.remove(it);
  puts("After removing:");
  for (auto i : il)
    printf("%d\n", i);
  puts("Press any key...");
  (void)getchar();
}