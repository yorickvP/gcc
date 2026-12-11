// PR c++/127640
// { dg-do run { target c++26 } }
// { dg-additional-options "-O2" }

#include <coroutine>

int sum;
struct P { int a, b; };

struct T {
  struct promise_type {
    T get_return_object() { return {}; }
    std::suspend_never initial_suspend() { return {}; }
    std::suspend_never final_suspend() noexcept { return {}; }
    void return_void() {}
    void unhandled_exception() {}
  };
};

T f() { template for (auto c : "a"); co_return; }

T g() {
  template for (auto c : "ab")
    {
      co_await std::suspend_never{};
      sum += c;
    }
  template for (auto [a, b] : {P {1, 2}, P {3, 4}})
    sum += a * b;
  co_return;
}

int main() {
  f();
  g();
  if (sum != 'a' + 'b' + 2 + 12)
    __builtin_abort ();
}
