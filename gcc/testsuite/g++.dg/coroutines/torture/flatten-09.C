// { dg-do run }
// { dg-additional-options "-std=c++20" }
// Where the language specifies the order of evaluation, an operand has to be
// read before the side-effects of a later operand that contains an await.
#include "flatten.h"
#include <initializer_list>
int fa (int x) { return 100 + x; }
int fb (int x) { return 200 + x; }
int arr[3][3] = {{0, 1, 2}, {10, 11, 12}, {20, 21, 22}};
struct O { int id; int m (int x) { return id * 1000 + x; } };
struct P { int a, b; };
int useP (P p) { return p.a * 10 + p.b; }
int useL (std::initializer_list<int> l) { return l.begin ()[0] * 10 + l.begin ()[1]; }
task t ()
{
  int (*fp) (int) = fa;
  int r = fp ((fp = fb, co_await sus<>{1}));        tr ("A|%d\n", r);
  int x = 0;
  r = arr[x][(x = 2, co_await sus<>{1})];           tr ("B|%d\n", r);
  O o1{1}, o2{2}; O *p = &o1;
  r = p->m ((p = &o2, co_await sus<>{1}));          tr ("C|%d\n", r);
  x = 1;
  r = useP (P{x, (x = 5, co_await sus<>{1})});      tr ("D|%d\n", r);
  x = 1;
  r = useL ({x, (x = 5, co_await sus<>{1})});       tr ("E|%d\n", r);
  co_return;
}
int main ()
{
  t (); drive ();
  return check ("<S1><R1>A|101\n<S1><R1>B|1\n<S1><R1>C|1001\n"
		"<S1><R1>D|11\n<S1><R1>E|11\n");
}
