// PR c++/100897
// { dg-do compile { target c++20 } }
// { dg-additional-options "-fmodules -O0 -fdump-tree-musttail-details" }

#include <coroutine>
import M;

void
g (std::coroutine_handle<> h)
{
  f1 (h);
  f2 (h);
}

// { dg-final { scan-tree-dump "Cannot tail-call: caller uses setjmp" "musttail" } }
// { dg-final { scan-tree-dump-times "Found tail call" 1 "musttail" } }
