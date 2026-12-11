// Common code for the flatten-*.C tests: a trace of what is evaluated, a task
// type, and awaitables that record when they suspend and resume.
#include <coroutine>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <utility>
#include <exception>
#include <type_traits>
template <typename T> int tag (const T &v) { if constexpr (std::is_convertible_v<T, int> && !std::is_pointer_v<T>) return (int) v; else return 0; }

static char trace_buf[4096];
static int trace_len;
static void tr (const char *fmt, ...) __attribute__((format(printf,1,2)));
#include <cstdarg>
static void tr (const char *fmt, ...)
{
  va_list ap; va_start (ap, fmt);
  trace_len += vsnprintf (trace_buf + trace_len, sizeof trace_buf - trace_len, fmt, ap);
  va_end (ap);
}

struct task {
  struct promise_type {
    task get_return_object () { return {std::coroutine_handle<promise_type>::from_promise (*this)}; }
    std::suspend_never initial_suspend () noexcept { return {}; }
    std::suspend_always final_suspend () noexcept { return {}; }
    void return_void () {}
    void unhandled_exception () { tr ("[unhandled]"); }
  };
  std::coroutine_handle<promise_type> h;
};

// The currently suspended coroutine, and an action to run while it is
// suspended (to modify state behind the coroutine's back).
static std::coroutine_handle<> pending;
static void (*while_suspended) ();

// Awaitable that always suspends and yields V when resumed.
template <typename T = int>
struct sus {
  T v;
  bool await_ready () { return false; }
  void await_suspend (std::coroutine_handle<> h) { tr ("<S%d>", tag (v)); pending = h; }
  T await_resume () { tr ("<R%d>", tag (v)); return v; }
};
// Awaitable that never suspends.
template <typename T = int>
struct rdy {
  T v;
  bool await_ready () { return true; }
  void await_suspend (std::coroutine_handle<>) {}
  T await_resume () { tr ("<r%d>", tag (v)); return v; }
};

__attribute__((noinline)) static void clobber_stack ()
{
  volatile char buf[8192];
  for (unsigned i = 0; i < sizeof buf; ++i) buf[i] = (char) 0xa5;
}

__attribute__((noinline)) static void resume_deep (int depth)
{
  volatile char pad[256];
  pad[0] = 0;
  if (depth)
    return resume_deep (depth - 1);
  auto h = pending; pending = nullptr;
  h.resume ();
}

// Run all pending resumptions, executing WHILE_SUSPENDED each time.
static void drive ()
{
  while (pending)
    {
      if (while_suspended) while_suspended ();
      clobber_stack ();
      resume_deep (3);
    }
}

static int check (const char *expect)
{
  printf ("%s\n", trace_buf);
  if (expect && strcmp (expect, trace_buf) != 0)
    {
      printf ("MISMATCH, expected\n%s\n", expect);
      return 1;
    }
  return 0;
}
