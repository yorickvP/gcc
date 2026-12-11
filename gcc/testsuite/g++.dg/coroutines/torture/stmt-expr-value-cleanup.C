// { dg-do run }
// { dg-options "" }
// The value of a statement-expression is given by a statement that follows
// the declaration of a variable with a destructor; with debug statements
// (-g when optimizing) we lost the type of that statement.

#include <coroutine>

struct gen
{
  struct promise_type
  {
    int v;
    gen get_return_object ()
    { return {std::coroutine_handle<promise_type>::from_promise (*this)}; }
    std::suspend_never initial_suspend () noexcept { return {}; }
    std::suspend_always final_suspend () noexcept { return {}; }
    void unhandled_exception () noexcept {}
    void return_void () {}
    std::suspend_always yield_value (int x) { v = x; return {}; }
  };
  std::coroutine_handle<promise_type> h;
};

int live;
struct Src
{
  int x;
  Src (int x) : x (x) { ++live; }
  ~Src () { --live; }
};

[[gnu::noipa]] unsigned long
read_num (Src &s)
{
  return s.x * 10 + live;
}

unsigned long out[2];
int yielded[4];

gen
f ()
{
  unsigned long len = ({ co_yield 8; Src src (1); read_num (src); });
  out[0] = len;
}

gen
g ()
{
  auto s = ({
    unsigned long len = ({ co_yield 8; Src src (1); read_num (src); });
    co_yield (int) len;
    Src src (2);
    auto str = read_num (src);
    out[0] = len;
    str;
  });
  out[1] = s;
}

/* The same, where the statement that gives the value has no cleanup
   around it, and where nothing in the statement-expression suspends.  */

gen
h ()
{
  unsigned long a = ({ co_yield 3; int k = 4; (unsigned long) k + live; });
  unsigned long b = ({ Src src (5); read_num (src); });
  co_yield (int) a;
  out[0] = a;
  out[1] = b;
}

static int
run (gen c)
{
  int n = 0;
  while (!c.h.done ())
    {
      yielded[n++] = c.h.promise ().v;
      c.h.resume ();
    }
  c.h.destroy ();
  if (live != 0)
    __builtin_abort ();
  return n;
}

int
main ()
{
  if (run (f ()) != 1 || yielded[0] != 8 || out[0] != 11)
    __builtin_abort ();
  out[0] = 0;
  if (run (g ()) != 2 || yielded[0] != 8 || yielded[1] != 11
      || out[0] != 11 || out[1] != 21)
    __builtin_abort ();
  if (run (h ()) != 2 || yielded[0] != 3 || yielded[1] != 4
      || out[0] != 4 || out[1] != 51)
    __builtin_abort ();
}
