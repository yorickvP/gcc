// PR c++/104177
// { dg-do run }
// The frame of a coroutine is allocated by an allocation function without
// a std::align_val_t parameter, so that it must be freed by a deallocation
// function without one too, also when the promise type has new-extended
// alignment.

#include <coroutine>
#include <cstdlib>
#include <new>

static void *last_new;
static std::size_t last_size;
static int class_deletes, global_deletes;
static bool aligned_used;

template<bool class_ops>
struct ops {};

template<>
struct ops<true>
{
  static void *operator new (std::size_t s)
  {
    last_size = s;
    return last_new = std::malloc (s);
  }
  static void *operator new (std::size_t s, std::align_val_t)
  {
    aligned_used = true;
    return std::malloc (s);
  }
  static void operator delete (void *p, std::size_t s)
  {
    if (p != last_new || s != last_size)
      __builtin_abort ();
    ++class_deletes;
    std::free (p);
  }
  static void operator delete (void *p, std::size_t, std::align_val_t)
  {
    aligned_used = true;
    std::free (p);
  }
};

template<bool class_ops>
struct task
{
  struct alignas (64) promise_type : ops<class_ops>
  {
    task get_return_object ()
    {
      return {std::coroutine_handle<promise_type>::from_promise (*this)};
    }
    std::suspend_always initial_suspend () { return {}; }
    std::suspend_always final_suspend () noexcept { return {}; }
    void unhandled_exception () {}
    void return_void () {}
  };
  std::coroutine_handle<promise_type> h;
};

void *
operator new (std::size_t s)
{
  last_size = s;
  if (void *p = std::malloc (s))
    return last_new = p;
  __builtin_abort ();
}

void
operator delete (void *p) noexcept
{
  std::free (p);
}

void
operator delete (void *p, std::size_t s) noexcept
{
  if (p == last_new && s == last_size)
    ++global_deletes;
  std::free (p);
}

void
operator delete (void *p, std::align_val_t) noexcept
{
  aligned_used = true;
  std::free (p);
}

void
operator delete (void *p, std::size_t, std::align_val_t) noexcept
{
  aligned_used = true;
  std::free (p);
}

template<bool class_ops>
task<class_ops>
coro ()
{
  co_await std::suspend_always{};
}

template<bool class_ops>
void
test ()
{
  auto t = coro<class_ops> ();
  if ((__UINTPTR_TYPE__) &t.h.promise () % 64 != 0)
    __builtin_abort ();
  t.h.resume ();
  t.h.destroy ();
}

int
main ()
{
  test<true> ();
  if (class_deletes != 1 || aligned_used)
    __builtin_abort ();
  test<false> ();
  if (global_deletes != 1 || aligned_used)
    __builtin_abort ();
}
