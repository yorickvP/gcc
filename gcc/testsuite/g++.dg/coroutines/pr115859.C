// PR c++/115859
// { dg-do compile }
// { dg-additional-options "-g -O0" }
// The actor and destroy functions must be compiled with the options of the
// coroutine, which for -g includes statement frontier markers.

#include <coroutine>

struct task {
  struct promise_type {
    task get_return_object () { return {}; }
    std::suspend_never initial_suspend () { return {}; }
    std::suspend_never final_suspend () noexcept { return {}; }
    void return_void () {}
    void unhandled_exception () {}
  };
};

__attribute__((optimize (3))) task
f1 (int x)
{
  co_await std::suspend_never {};
}

__attribute__((optimize ("Os"))) task
f2 (int x)
{
  co_await std::suspend_never {};
}

#pragma GCC push_options
#pragma GCC optimize ("O1")
task
f3 (int x)
{
  co_await std::suspend_never {};
}
#pragma GCC pop_options

struct S {
  __attribute__((optimize (2))) task
  m (int x)
  {
    co_await std::suspend_never {};
  }
};

template <typename T>
__attribute__((optimize (2))) task
f4 (T x)
{
  co_await std::suspend_never {};
}

void
g ()
{
  S s;
  s.m (1);
  f4 (1);
}
