// { dg-do run }
// A tuple-like structured binding that is initialized by an await expression,
// in the body of a loop whose condition declares a variable.
#include <coroutine>
#include <utility>

struct task {
  struct promise_type {
    task get_return_object () { return {}; }
    std::suspend_never initial_suspend () noexcept { return {}; }
    std::suspend_never final_suspend () noexcept { return {}; }
    void return_void () {}
    void unhandled_exception () {}
  };
};

struct T { int a, b; };
template <> struct std::tuple_size<T> { static constexpr std::size_t value = 2; };
template <std::size_t I> struct std::tuple_element<I, T> { using type = int; };
template <std::size_t I> int get (const T &t) { return I ? t.b : t.a; }

static std::coroutine_handle<> pending;
struct aw {
  int v;
  bool await_ready () { return false; }
  void await_suspend (std::coroutine_handle<> h) { pending = h; }
  T await_resume () { return {v, v * 10}; }
};

static int sum;

task
f (int n)
{
  while (int w = n--)
    {
      auto [x, y] = co_await aw{w};
      sum += x + y;
    }
  for (int i = 0; int w = 3 - i; i++)
    {
      auto [x, y] = co_await aw{w};
      sum += x * y;
    }
}

int
main ()
{
  f (3);
  while (pending)
    {
      auto h = pending;
      pending = nullptr;
      h.resume ();
    }
  /* 11 * (3 + 2 + 1) + 10 * (9 + 4 + 1).  */
  if (sum != 206)
    __builtin_abort ();
}
