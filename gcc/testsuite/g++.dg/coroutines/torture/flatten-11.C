// { dg-do run }
// { dg-additional-options "-std=c++20" }
// Where the language specifies the order of evaluation, an operand that
// precedes an await expression has to be read before the suspension.
#include "flatten.h"
int fa (int x) { return 100 + x; }
int fb (int x) { return 200 + x; }
int (*gfp) (int) = fa;
int garr[2][2] = {{1, 2}, {3, 4}};
int gi = 0;
enum class E { e };
int operator<< (int l, E) { return l; }
struct O { int id; int m (int x) { return id * 1000 + x; } };
O o1{1}, o2{2};
O *gptr = &o1;
int res[4];
void mutate () { gfp = fb; gi = 1; gptr = &o2; }
void reset () { gfp = fa; gi = 0; gptr = &o1; }
task t ()
{
  res[0] = gfp (co_await sus<>{1});            reset ();
  res[1] = garr[gi][co_await sus<>{1}];        reset ();
  res[2] = gi << co_await sus<E>{E::e};        reset ();
  res[3] = gptr->m (co_await sus<>{1});
  co_return;
}
int main ()
{
  while_suspended = mutate;
  t (); drive ();
  printf ("%d %d %d %d\n", res[0], res[1], res[2], res[3]);
  return !(res[0] == 101 && res[1] == 2 && res[2] == 0 && res[3] == 1001);
}
