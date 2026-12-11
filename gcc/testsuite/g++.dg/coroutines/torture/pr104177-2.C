// { dg-do run }
// { dg-skip-if "requires hosted libstdc++ for cstdlib malloc" { ! hostedlib } }
// PR c++/104177: frames that need extra alignment must be freed correctly
// when an exception leaves the ramp, and the allocation failure check must
// be done on the pointer returned by the allocation function.

#include "../coro.h"

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <new>

#ifndef __STDCPP_DEFAULT_NEW_ALIGNMENT__
#define __STDCPP_DEFAULT_NEW_ALIGNMENT__ __BIGGEST_ALIGNMENT__
#endif

__attribute__((noipa)) std::uintptr_t
misalignment (const void *p, std::size_t align)
{
  return reinterpret_cast<std::uintptr_t> (p) % align;
}

const std::size_t new_align = __STDCPP_DEFAULT_NEW_ALIGNMENT__;

/* Allocate blocks that are aligned exactly to new_align, and check that
   they are freed with the pointer and size that they were allocated
   with.  */
static void *last_ptr;
static std::size_t last_size;
static int live;
static bool fail_alloc;

void *
alloc (std::size_t sz)
{
  if (fail_alloc)
    return nullptr;
  if (live)
    std::abort ();
  unsigned char *p = static_cast<unsigned char *> (std::malloc (sz + 1024));
  if (!p)
    std::abort ();
  /* Find an address that is new_align-aligned but not 2*new_align-aligned,
     and remember the real start of the block in front of it.  */
  std::uintptr_t a = reinterpret_cast<std::uintptr_t> (p) + 2 * new_align;
  a += new_align - a % new_align;
  if (a % (2 * new_align) == 0)
    a += new_align;
  unsigned char *q = p + (a - reinterpret_cast<std::uintptr_t> (p));
  reinterpret_cast<void **> (q)[-1] = p;
  last_ptr = q;
  last_size = sz;
  live++;
  return q;
}

void
dealloc (void *p, std::size_t sz)
{
  if (!live || p != last_ptr || sz != last_size)
    std::abort ();
  live--;
  std::free (reinterpret_cast<void **> (p)[-1]);
}

struct alignas (64) aligned_obj
{
  int i;
  aligned_obj (int i) : i (i) {}
  ~aligned_obj () { dtors++; }
  static int dtors;
};
int aligned_obj::dtors;

struct exc {};

static bool throw_in_gro, throw_in_promise_ctor;
static int throw_in_copy;

/* A parameter type whose copy can throw.  */
struct param
{
  param () {}
  param (const param &)
  {
    if (throw_in_copy && --throw_in_copy == 0)
      throw exc ();
    copies++;
  }
  ~param () { copies--; }
  static int copies;
};
int param::copies;

struct task
{
  struct promise_type
  {
    static std::coroutine_handle<promise_type> last;
    promise_type (bool, const param &)
    {
      if (throw_in_promise_ctor)
	throw exc ();
      last = std::coroutine_handle<promise_type>::from_promise (*this);
    }
    void *operator new (std::size_t sz) noexcept { return alloc (sz); }
    void operator delete (void *p, std::size_t sz) { dealloc (p, sz); }
    static task get_return_object_on_allocation_failure () { return {}; }
    task get_return_object ()
    {
      if (throw_in_gro)
	throw exc ();
      return {std::coroutine_handle<promise_type>::from_promise (*this)};
    }
    std::suspend_never initial_suspend () { return {}; }
    std::suspend_always final_suspend () noexcept { return {}; }
    void unhandled_exception () { throw; }
    void return_void () {}
  };
  std::coroutine_handle<promise_type> h;
};
std::coroutine_handle<task::promise_type> task::promise_type::last;

task
aligned_coro (bool throw_early, param)
{
  alignas (128) int x = 5;
  aligned_obj o (6);
  if (misalignment (&x, 128) || misalignment (&o, 64))
    std::abort ();
  if (throw_early)
    throw exc ();
  co_await std::suspend_always {};
  if (misalignment (&x, 128) || misalignment (&o, 64))
    std::abort ();
  if (x != 5 || o.i != 6)
    std::abort ();
}

/* No allocation function in the promise: the global one is used.  */

struct global_task
{
  struct promise_type
  {
    global_task get_return_object ()
    {
      return {std::coroutine_handle<promise_type>::from_promise (*this)};
    }
    std::suspend_always initial_suspend () { return {}; }
    std::suspend_always final_suspend () noexcept { return {}; }
    void unhandled_exception () { throw; }
    void return_void () {}
  };
  std::coroutine_handle<promise_type> h;
};

/* The same, with get_return_object_on_allocation_failure, so that the
   nothrow form of the global allocation function is used.  */

struct global_nothrow_task
{
  struct promise_type
  {
    static global_nothrow_task get_return_object_on_allocation_failure ()
    {
      return {};
    }
    global_nothrow_task get_return_object ()
    {
      return {std::coroutine_handle<promise_type>::from_promise (*this)};
    }
    std::suspend_always initial_suspend () { return {}; }
    std::suspend_always final_suspend () noexcept { return {}; }
    void unhandled_exception () { throw; }
    void return_void () {}
  };
  std::coroutine_handle<promise_type> h;
};

template <typename T>
T
global_coro (int n)
{
  alignas (256) int x = n;
  if (misalignment (&x, 256))
    std::abort ();
  co_await std::suspend_always {};
  if (misalignment (&x, 256) || x != n)
    std::abort ();
}

int
main ()
{
  param p;

  /* Normal operation.  */
  task t = aligned_coro (false, p);
  if (!t.h || live != 1 || t.h.address () == last_ptr)
    std::abort ();
  t.h.resume ();
  t.h.destroy ();
  if (live != 0 || aligned_obj::dtors != 1 || param::copies != 0)
    std::abort ();

  /* An exception from the body before the first suspension: the coroutine
     is then considered suspended at its final suspend point, and has to be
     destroyed.  */
  try
    {
      aligned_coro (true, p);
      std::abort ();
    }
  catch (exc &)
    {
    }
  if (live != 1 || aligned_obj::dtors != 2 || !task::promise_type::last.done ())
    std::abort ();
  task::promise_type::last.destroy ();
  if (live != 0 || param::copies != 0)
    std::abort ();

  /* Exceptions in the ramp: the frame is freed by the ramp.  */
  throw_in_gro = true;
  try
    {
      aligned_coro (false, p);
      std::abort ();
    }
  catch (exc &)
    {
    }
  throw_in_gro = false;
  if (live != 0 || aligned_obj::dtors != 2 || param::copies != 0)
    std::abort ();

  throw_in_promise_ctor = true;
  try
    {
      aligned_coro (false, p);
      std::abort ();
    }
  catch (exc &)
    {
    }
  throw_in_promise_ctor = false;
  if (live != 0 || param::copies != 0)
    std::abort ();

  /* The copy of the by-value parameter in the caller succeeds, the copy into
     the frame throws.  */
  throw_in_copy = 2;
  try
    {
      aligned_coro (false, p);
      std::abort ();
    }
  catch (exc &)
    {
    }
  if (live != 0 || param::copies != 0 || throw_in_copy != 0)
    std::abort ();

  /* The allocation fails.  */
  fail_alloc = true;
  t = aligned_coro (false, p);
  if (t.h || live != 0 || aligned_obj::dtors != 2)
    std::abort ();
  fail_alloc = false;

  for (int i = 0; i < 4; i++)
    {
      global_task g = global_coro<global_task> (i);
      g.h.resume ();
      g.h.resume ();
      if (!g.h.done ())
	std::abort ();
      g.h.destroy ();

      global_nothrow_task gn = global_coro<global_nothrow_task> (i);
      if (!gn.h)
	std::abort ();
      gn.h.resume ();
      gn.h.destroy ();
    }
}
