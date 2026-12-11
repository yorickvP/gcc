// { dg-do run }
// A block-scope extern declaration in a coroutine does not declare a
// variable of the coroutine, so it needs no space in the coroutine frame,
// even if its type is incomplete or large.

#include <coroutine>
#include <new>

__SIZE_TYPE__ frame_size;

struct task {
  struct promise_type {
    void *operator new (__SIZE_TYPE__ sz)
    {
      frame_size = sz;
      return ::operator new (sz);
    }
    void operator delete (void *p) { ::operator delete (p); }
    task get_return_object () noexcept { return {}; }
    std::suspend_never initial_suspend () noexcept { return {}; }
    std::suspend_never final_suspend () noexcept { return {}; }
    void unhandled_exception () {}
    void return_void () {}
  };
};

std::coroutine_handle<> h;
struct aw {
  bool await_ready () noexcept { return false; }
  void await_suspend (std::coroutine_handle<> c) noexcept { h = c; }
  void await_resume () noexcept {}
};

struct Inc;
Inc &get_inc ();
int seen;

task
f ()
{
  extern int g;
  extern int arr[];
  extern char big[1 << 20];
  extern Inc inc;
  g = 2;
  co_await aw {};
  seen = g + arr[0] + big[0] + (&inc == &get_inc ());
  g = 3;
}

int g = 1;
int arr[1] = { 10 };
char big[1 << 20] = { 20 };
struct Inc {} inc;
Inc &get_inc () { return inc; }

int
main ()
{
  f ();
  if (g != 2 || frame_size >= (1 << 20))
    __builtin_abort ();
  g = 5;
  h.resume ();
  if (seen != 5 + 10 + 20 + 1 || g != 3)
    __builtin_abort ();
}
