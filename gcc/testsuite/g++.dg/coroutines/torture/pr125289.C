// PR c++/125289
// { dg-do run }
// Check that a virtual await_suspend is accepted and dispatched dynamically,
// also when it has unusual parameters (c++/121643, c++/123975).
#include <coroutine>

int calls;

struct task {
  struct promise_type {
    task get_return_object() { return {}; }
    std::suspend_never initial_suspend() { return {}; }
    std::suspend_never final_suspend() noexcept { return {}; }
    void unhandled_exception() {}
    void return_void() {}
  };
};

struct Base {
  bool await_ready() { return false; }
  virtual bool await_suspend(std::coroutine_handle<>) = 0;
  void await_resume() { ++calls; }
};

struct Derived : Base {
  bool await_suspend(std::coroutine_handle<> h) override
  {
    if (!h)
      __builtin_abort ();
    calls += 10;
    return false;
  }
};

struct Base2 {
  bool await_ready() { return false; }
  virtual bool await_suspend(std::coroutine_handle<task::promise_type> h,
			     int i = 42)
  {
    __builtin_abort ();
  }
  void await_resume() { ++calls; }
};

struct Derived2 : Base2 {
  bool await_suspend(std::coroutine_handle<task::promise_type> h,
		     int i) override
  {
    if (!h || i != 42)
      __builtin_abort ();
    calls += 100;
    return false;
  }
};

task f(Base &a) { co_await a; }
task g(Base2 &a) { co_await a; }

int main()
{
  Derived d;
  f(d);
  if (calls != 11)
    __builtin_abort ();
  Derived2 d2;
  g(d2);
  if (calls != 112)
    __builtin_abort ();
}
