// PR c++/123359
// { dg-additional-options "-fsyntax-only -w" }
// A coroutine whose parameter-declaration-clause is just '...'.

#include <coroutine>

struct bug {};

std::suspend_never
foo (...)
{
  auto val = co_await bug (); // { dg-error "'co_await' cannot be used in a varargs function" }
}

std::suspend_never
bar (int p[2][]) // { dg-error "multidimensional array must have bounds" }
{
  auto val = co_await bug (); // { dg-error "varargs function" }
}

struct A
{
  std::suspend_never baz (...)
  {
    co_await bug (); // { dg-error "'co_await' cannot be used in a varargs function" }
  }
};
