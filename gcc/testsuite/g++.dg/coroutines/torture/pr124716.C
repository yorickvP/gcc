// PR c++/124716
// PR c++/125495
// { dg-do run }
// { dg-additional-options "-frange-for-ext-temps" }
// co_await and co_yield in a for-range-initializer with P2718 lifetime
// extension of temporaries.

#include <coroutine>

int live, ctors, sum;

struct Tmp {
  Tmp() { ++live; ++ctors; }
  Tmp(const Tmp &) = delete;
  ~Tmp() { --live; }
};

struct V {
  int a[3] = {1, 2, 3};
  const int *begin() const { return a; }
  const int *end() const { return a + 3; }
};

struct Aw {
  V v;
  bool await_ready() { return false; }
  std::coroutine_handle<> await_suspend(std::coroutine_handle<> h)
  { return h; }
  V await_resume() { return v; }
};

struct Aw2 : Tmp {
  V v;
  bool await_ready() { return false; }
  std::coroutine_handle<> await_suspend(std::coroutine_handle<> h)
  { return h; }
  V &await_resume() { return v; }
};

Aw make_aw(const Tmp &) { return {}; }
template <typename T> T &&fwd(T &&t) { return static_cast<T &&>(t); }

struct task {
  struct promise_type {
    task get_return_object() { return {}; }
    std::suspend_never initial_suspend() { return {}; }
    std::suspend_never final_suspend() noexcept { return {}; }
    void return_void() {}
    void unhandled_exception() { __builtin_abort (); }
    Aw yield_value(const Tmp &) { return {}; }
  };
};

task f() {
  for (int x : co_await Aw{})
    sum += x;

  for (int x : co_await make_aw(Tmp{}))
    {
      if (live != 1)
	__builtin_abort ();
      sum += x;
    }
  if (live != 0)
    __builtin_abort ();

  for (int x : co_await fwd(Aw2{}))
    {
      if (live != 1)
	__builtin_abort ();
      sum += x;
    }
  if (live != 0)
    __builtin_abort ();

  for (int x : co_yield Tmp{})
    {
      if (live != 1)
	__builtin_abort ();
      sum += x;
    }
  if (live != 0)
    __builtin_abort ();
}

int main() {
  f();
  if (sum != 24 || ctors != 3 || live != 0)
    __builtin_abort ();
}
