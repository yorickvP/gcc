// PR c++/128084
// { dg-do run }
// A coroutine lambda instantiated while parsing the body of a generic
// lambda.

#include <coroutine>

struct gen {
  struct promise_type {
    int value;
    std::suspend_always initial_suspend() noexcept { return {}; }
    std::suspend_always final_suspend() noexcept { return {}; }
    void unhandled_exception() { __builtin_abort (); }
    void return_void() {}
    std::suspend_always yield_value(int v) { value = v; return {}; }
    gen get_return_object() { return {handle::from_promise (*this)}; }
  };
  using handle = std::coroutine_handle<promise_type>;
  handle h;
  int next() { h.resume (); return h.promise ().value; }
  ~gen() { h.destroy (); }
};

template <typename T>
auto generate() {
  return []() -> gen { co_yield 42; };
}

auto foo() {
  return [](auto x) { return generate<int>()().next () + x; };
}

template <typename T>
struct S {
  auto bar() {
    return [](auto x) { return generate<T>()().next () + x; };
  }
};

int main() {
  if (foo()(1) != 43)
    __builtin_abort ();
  if (S<int>().bar()(2) != 44)
    __builtin_abort ();
}
