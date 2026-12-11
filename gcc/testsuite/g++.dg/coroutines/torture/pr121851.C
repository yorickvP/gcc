// PR c++/121851
// { dg-do run }
// A coroutine whose return type differs from the type of
// get_return_object () only in cv-qualification.
#include <coroutine>
int dtors;
template<typename T>
struct Gen {
  struct promise_type {
    T value;
    std::suspend_always yield_value(T v) { value = v; return {}; }
    std::suspend_always initial_suspend() { return {}; }
    std::suspend_always final_suspend() noexcept { return {}; }
#if CONSTGRO
    const Gen get_return_object() { return Gen{handle::from_promise(*this)}; }
#else
    Gen get_return_object() { return Gen{handle::from_promise(*this)}; }
#endif
    void unhandled_exception() { __builtin_abort (); }
    void return_void() {}
  };
  using handle = std::coroutine_handle<promise_type>;
  handle coro;
  Gen(handle h) : coro(h) {}
  Gen(const Gen &) = delete;
  ~Gen() { ++dtors; if (coro) coro.destroy(); }
  T next() const { coro.resume(); return coro.promise().value; }
};
#if CONSTGRO
Gen<int> d(int n)
#else
const Gen<int> d(int n)
#endif
{
  for (int i = 0;; ++i)
    co_yield n + i;
}
int main() {
  {
    const Gen<int> &g = d(5);
    if (g.next() != 5 || g.next() != 6)
      __builtin_abort ();
  }
  if (dtors != 1)
    __builtin_abort ();
}
