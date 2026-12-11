// { dg-do run }
// { dg-additional-options "-std=c++20" }
// An await expression in the arm of a conditional expression of class type
// must only be evaluated when that arm is selected.
#include "flatten.h"
#ifndef V
#define V 1
#endif
#include <initializer_list>
struct S { int a; S (int x) : a (x) { tr ("[S%d]", a); } S (const S &o) : a (o.a) { tr ("[cS%d]", a); } ~S () { tr ("[~S%d]", a); } };
struct Q { S s; int k; };
int useQ (Q q) { return q.s.a; }
int useQR (const Q &q) { return q.s.a; }
int use_il (std::initializer_list<S> l) { return l.begin ()->a; }
volatile bool yes = true;
struct M { int g (int x) { return x; } int h (int x) { return -x; } };
using PMF = int (M::*) (int);
int usepmf (PMF p) { M m; tr ("[S1][~S1]"); return (m.*p) (1); }
task t () {
  int r;
#if V == 1
  r = use_il ({yes ? S (1) : S (co_await sus<>{2})});
#elif V == 2
  r = useQ (Q{yes ? S (1) : S (co_await sus<>{2}), 5});
#elif V == 3
  r = useQR (Q{yes ? S (1) : S (co_await sus<>{2}), 5});
#elif V == 4
  r = useQR ({yes ? S (1) : S (co_await sus<>{2}), 5});
#elif V == 5
  r = (yes ? S (1) : S (co_await sus<>{2})).a;
#elif V == 6
  { S s = yes ? S (1) : S (co_await sus<>{2}); r = s.a; }
#elif V == 7
  { Q q = {yes ? S (1) : S (co_await sus<>{2}), 5}; r = q.s.a; }
#elif V == 9
  r = usepmf (yes ? &M::g : co_await sus<PMF>{&M::h});
#elif V == 8
  { S arr[] = {yes ? S (1) : S (co_await sus<>{2})}; r = arr[0].a; }
#endif
  tr ("|%d\n", r);
  co_return;
}
int main () { t (); drive (); return check ("[S1][~S1]|1\n"); }
