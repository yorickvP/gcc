// { dg-do run }
// The frame copies of coroutine locals keep the alignment the user asked
// for (up to the alignment that operator new guarantees for the frame).

#include <coroutine>

struct task {
  struct promise_type {
    task get_return_object () noexcept { return {}; }
    std::suspend_never initial_suspend () noexcept { return {}; }
    std::suspend_never final_suspend () noexcept { return {}; }
    void unhandled_exception () {}
    void return_void () {}
  };
};

struct aw {
  bool await_ready () noexcept { return false; }
  bool await_suspend (std::coroutine_handle<>) noexcept { return false; }
  void await_resume () noexcept {}
};

__attribute__((noipa)) void
check (void *p, int align)
{
  if ((__UINTPTR_TYPE__) p % align)
    __builtin_abort ();
}

#define CHECK(V, A) check (&(V), (A))

constexpr int max_align = __STDCPP_DEFAULT_NEW_ALIGNMENT__;

task
f (int x)
{
  char c1 = 1;
  alignas (4) char a4[3];
  char c2 = 2;
  alignas (8) char a8[3];
  char c3 = 3;
  alignas (max_align) char amax[3];
  char c4 [[gnu::aligned (max_align)]] = 4;
  co_await aw {};
  CHECK (a4, 4);
  CHECK (a8, 8);
  CHECK (amax, max_align);
  CHECK (c4, max_align);
  if (x)
    {
      /* In a nested scope (whose frame storage is a member of a union).  */
      char d1 = 1;
      alignas (8) char b8[3];
      co_await aw {};
      CHECK (b8, 8);
      (void) d1;
    }
  else
    {
      char e1 = 1;
      alignas (max_align) char bmax[5];
      co_await aw {};
      CHECK (bmax, max_align);
      (void) e1;
    }
  (void) c1; (void) c2; (void) c3;
}

int
main ()
{
  for (int i = 0; i < 4; i++)
    f (i & 1);
}
