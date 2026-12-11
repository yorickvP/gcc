// PR c++/126166
// { dg-do run { target c++26 } }

#include <coroutine>

int seen, returned;

struct task {
  struct promise_type {
    std::suspend_never initial_suspend() { return {}; }
    std::suspend_never final_suspend() noexcept { return {}; }
    void unhandled_exception() {}
    void return_void() { ++returned; }
    task get_return_object() { return {}; }
  };
};

task f() {
  template for (int elem : {1})
    co_return;
}

task g(int n) {
  template for (int elem : {1, 2, 3})
    {
      seen += elem;
      if (elem == n)
	co_return;
    }
}

int main() {
  f();
  if (returned != 1)
    __builtin_abort ();
  g(2);
  if (returned != 2 || seen != 3)
    __builtin_abort ();
  g(4);
  if (returned != 3 || seen != 9)
    __builtin_abort ();
}
