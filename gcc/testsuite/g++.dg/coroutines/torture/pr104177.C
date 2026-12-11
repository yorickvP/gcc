// { dg-do run }
// { dg-additional-options "-Wno-psabi" }
// PR c++/104177: the coroutine frame must be allocated with the alignment
// that its contents need, even if the allocation function only returns
// storage aligned to __STDCPP_DEFAULT_NEW_ALIGNMENT__.  The handle must
// still point to the start of the frame and the promise must be at the
// usual offset from it, and the deallocation function must get back the
// pointer and the size of the allocation.

#include "../coro.h"

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <new>

#ifndef __STDCPP_DEFAULT_NEW_ALIGNMENT__
#define __STDCPP_DEFAULT_NEW_ALIGNMENT__ __BIGGEST_ALIGNMENT__
#endif

/* Hide the address from the optimizers, which would otherwise assume that
   the object is aligned as declared.  */
__attribute__((noipa)) std::uintptr_t
misalignment (const void *p, std::size_t align)
{
  return reinterpret_cast<std::uintptr_t> (p) % align;
}

#define CHECK_ALIGN(x, a) \
  do { if (misalignment (&(x), (a)) != 0) std::abort (); } while (0)

/* An arena that hands out blocks that are aligned exactly to
   __STDCPP_DEFAULT_NEW_ALIGNMENT__ and no more, and checks that each block
   is returned with the pointer and size that it was allocated with.  */

const std::size_t new_align = __STDCPP_DEFAULT_NEW_ALIGNMENT__;
alignas (1024) static unsigned char arena[16][2048];
static void *block_ptr[16];
static std::size_t block_size[16];
static int live_blocks;
static void *last_alloc;
static std::size_t last_alloc_size;

void *
arena_alloc (std::size_t sz)
{
  for (int i = 0; i < 16; i++)
    if (!block_ptr[i])
      {
	if (sz + new_align > sizeof arena[i])
	  std::abort ();
	void *p = &arena[i][new_align];
	block_ptr[i] = p;
	block_size[i] = sz;
	live_blocks++;
	last_alloc = p;
	last_alloc_size = sz;
	return p;
      }
  std::abort ();
}

void
arena_free (void *p, std::size_t sz)
{
  for (int i = 0; i < 16; i++)
    if (block_ptr[i] == p)
      {
	if (block_size[i] != sz)
	  std::abort ();
	block_ptr[i] = nullptr;
	live_blocks--;
	return;
      }
  std::abort ();
}

struct alignas (64) big_aligned
{
  char c[64];
  int i;
};

static int local_dtors;

struct alignas (128) huge_aligned
{
  char c[16];
  ~huge_aligned () { local_dtors++; }
};

template <typename Promise>
struct task
{
  using promise_type = Promise;
  std::coroutine_handle<Promise> h;
};

struct promise_base
{
  void *operator new (std::size_t sz) { return arena_alloc (sz); }
  void operator delete (void *p, std::size_t sz) { arena_free (p, sz); }
  std::suspend_always initial_suspend () { return {}; }
  std::suspend_always final_suspend () noexcept { return {}; }
  void unhandled_exception () { std::abort (); }
  void return_void () {}
};

struct plain_promise : promise_base
{
  task<plain_promise> get_return_object ()
  {
    return {std::coroutine_handle<plain_promise>::from_promise (*this)};
  }
};

/* A promise type that is over-aligned itself.  */
struct alignas (64) aligned_promise : promise_base
{
  char data[8];
  aligned_promise () { CHECK_ALIGN (*this, 64); }
  task<aligned_promise> get_return_object ()
  {
    return {std::coroutine_handle<aligned_promise>::from_promise (*this)};
  }
};

/* A promise type whose allocation function takes the parameter preview.  */
struct preview_promise : promise_base
{
  static int preview_calls;
  template <typename... Args>
  void *operator new (std::size_t sz, Args &...)
  {
    preview_calls++;
    return arena_alloc (sz);
  }
  task<preview_promise> get_return_object ()
  {
    return {std::coroutine_handle<preview_promise>::from_promise (*this)};
  }
};
int preview_promise::preview_calls;

template <typename P>
void
check_handle (std::coroutine_handle<P> h)
{
  /* The handle points to the frame, which must be suitably aligned for the
     promise, and the promise is found at a fixed offset from it.  */
  if (!h.address () || misalignment (h.address (), alignof (P)) != 0)
    std::abort ();
  CHECK_ALIGN (h.promise (), alignof (P));
  if (std::coroutine_handle<P>::from_promise (h.promise ()) != h)
    std::abort ();
  if (std::coroutine_handle<P>::from_address (h.address ()).address ()
      != h.address ())
    std::abort ();
}

/* An over-aligned local (via alignas on the variable) and a local of an
   over-aligned type, both live across a suspension point.  */

task<plain_promise>
local_vars (int n)
{
  alignas (64) char buf[64];
  big_aligned b;
  CHECK_ALIGN (buf, 64);
  CHECK_ALIGN (b, alignof (big_aligned));
  buf[0] = n;
  b.i = n;
  co_await std::suspend_always {};
  CHECK_ALIGN (buf, 64);
  CHECK_ALIGN (b, alignof (big_aligned));
  if (buf[0] != n || b.i != n)
    std::abort ();
}

/* Over-aligned locals in nested scopes, whose storage might be shared.  */

task<plain_promise>
nested_scopes (int n)
{
  for (int i = 0; i < n; i++)
    {
      if (i % 2)
	{
	  alignas (32) int x = i;
	  CHECK_ALIGN (x, 32);
	  co_await std::suspend_always {};
	  CHECK_ALIGN (x, 32);
	  if (x != i)
	    std::abort ();
	}
      else
	{
	  huge_aligned y;
	  y.c[0] = i;
	  CHECK_ALIGN (y, alignof (huge_aligned));
	  co_await std::suspend_always {};
	  CHECK_ALIGN (y, alignof (huge_aligned));
	  if (y.c[0] != i)
	    std::abort ();
	}
    }
}

/* A copy of an over-aligned parameter.  */

task<plain_promise>
param_copy (big_aligned p)
{
  CHECK_ALIGN (p, alignof (big_aligned));
  co_await std::suspend_always {};
  CHECK_ALIGN (p, alignof (big_aligned));
  if (p.i != 42)
    std::abort ();
}

/* An over-aligned promise.  */

task<aligned_promise>
aligned_promise_coro ()
{
  co_await std::suspend_always {};
}

/* The parameter preview form of the allocation function.  */

task<preview_promise>
preview_coro (int a, big_aligned &b)
{
  alignas (128) int x = a;
  CHECK_ALIGN (x, 128);
  co_await std::suspend_always {};
  CHECK_ALIGN (x, 128);
  if (x != b.i)
    std::abort ();
}

/* Nothing over-aligned: the frame is used as allocated.  */

task<plain_promise>
control (int n)
{
  int x = n;
  co_await std::suspend_always {};
  if (x != n)
    std::abort ();
}

template <typename P>
void
run_to_completion (task<P> t, bool aligned = true)
{
  if (aligned
      && (t.h.address () == last_alloc
	  || misalignment (last_alloc, 2 * new_align) != new_align))
    std::abort ();
  check_handle (t.h);
  while (!t.h.done ())
    t.h.resume ();
  check_handle (t.h);
  t.h.destroy ();
  if (live_blocks != 0)
    std::abort ();
}

int
main ()
{
  run_to_completion (local_vars (3));
  run_to_completion (nested_scopes (4));
  if (local_dtors != 2)
    std::abort ();
  run_to_completion (param_copy ({{}, 42}));
  run_to_completion (aligned_promise_coro ());

  big_aligned b = {{}, 7};
  run_to_completion (preview_coro (7, b));
  if (preview_promise::preview_calls != 1)
    std::abort ();

  /* Destroy coroutines that are suspended in the middle.  */
  {
    task<plain_promise> t = nested_scopes (4);
    t.h.resume ();
    t.h.resume ();
    t.h.resume ();
    if (live_blocks != 1)
      std::abort ();
    t.h.destroy ();
    if (live_blocks != 0 || local_dtors != 4)
      std::abort ();
  }
  {
    task<plain_promise> t = local_vars (5);
    t.h.resume ();
    t.h.destroy ();
    if (live_blocks != 0)
      std::abort ();
  }

  /* The frame of the control coroutine starts where the allocated block
     starts.  */
  {
    task<plain_promise> t = control (1);
    if (t.h.address () != last_alloc)
      std::abort ();
    run_to_completion (t, false);
  }
}
