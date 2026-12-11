// { dg-do run }
// PR c++/115731: the closure type of a non-generic coroutine lambda must be
// complete when overload resolution for the promise constructor (which gets
// the closure object as its first argument) is done.

#include "../coro.h"

#include <cstdlib>
#include <cstring>
#include <type_traits>

static int seen;

struct task
{
  struct promise_type
  {
    /* Only viable for a complete closure type with the size of an int,
       i.e. one that captures a single int.  */
    template <typename T,
	      typename = typename std::enable_if<
		std::is_class<T>::value && sizeof (T) == sizeof (int)>::type>
    promise_type (const T &closure, ...)
    {
      std::memcpy (&seen, &closure, sizeof (int));
    }
    promise_type () { seen = -1; }

    task get_return_object () { return {}; }
    std::suspend_never initial_suspend () { return {}; }
    std::suspend_never final_suspend () noexcept { return {}; }
    void return_void () {}
    void unhandled_exception () { std::abort (); }
  };
};

template <typename T>
int
in_template (T v)
{
  auto l = [v] () -> task { co_return; };
  l ();
  return seen;
}

template <typename T>
int
generic_in_template (T v)
{
  auto l = [v] (auto) -> task { co_return; };
  l (0);
  return seen;
}

int
main ()
{
  int i = 42;
  [i] () -> task { co_return; } ();
  if (seen != 42)
    std::abort ();

  [i] (int a, int b) mutable -> task { i = a + b; co_return; } (1, 2);
  if (seen != 42)
    std::abort ();

  /* A captureless lambda (whose closure is not int-sized), also through its
     conversion to a pointer to function.  */
  auto nocap = [] () -> task { co_return; };
  seen = 0;
  nocap ();
  if (seen != -1)
    std::abort ();
  task (*fp) () = nocap;
  seen = 0;
  fp ();
  if (seen != -1)
    std::abort ();

  /* A lambda that captures two ints does not match.  */
  int j = 17;
  [i, j] () -> task { co_return; } ();
  if (seen != -1)
    std::abort ();

  if (in_template (23) != 23)
    std::abort ();
  if (generic_in_template (24) != 24)
    std::abort ();

  [i] (auto) -> task { co_return; } (0);
  if (seen != 42)
    std::abort ();
}
