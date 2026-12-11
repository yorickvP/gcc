// { dg-do run }
// { dg-additional-options "-DBYVAL" }
// PR117736: placement-new whose initializer is a co_await expression
// (await_resume returns an rvalue reference) ICEs during RTL expansion:
// the placement-new temporary (pointer to the new object) is referenced but never declared.
#include <coroutine>
#include <new>
#include <cstdlib>

struct data_type { int refcount = 0; };

struct task {
  struct promise_type {
    task get_return_object() { return {}; }
    std::suspend_never initial_suspend() noexcept { return {}; }
    std::suspend_never final_suspend() noexcept { return {}; }
    void return_void() {}
    void unhandled_exception() { std::abort(); }
  };
};

static data_type g{42};
struct aw {
  bool await_ready() { return false; }
  bool await_suspend(std::coroutine_handle<>) { return false; }
#if defined(BYVAL)
  data_type await_resume() { return g; }
#elif defined(LREF)
  data_type &await_resume() { return g; }
#else
  data_type &&await_resume() { return static_cast<data_type &&>(g); }
#endif
};

task borrow(void *mem) {
  new (mem) data_type(co_await aw{});
}

int main() {
  alignas(data_type) unsigned char buf[sizeof(data_type)];
  borrow(buf);
  return reinterpret_cast<data_type *>(buf)->refcount == 42 ? 0 : 1;
}
