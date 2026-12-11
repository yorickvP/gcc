// PR c++/126122
// { dg-do run }
// An await_suspend that returns a coroutine handle of a type with a
// non-trivial destructor.  Check that the symmetric transfer happens and
// that the returned handle object is destroyed exactly once, before the
// coroutine it refers to is resumed.

// A self-contained (and so, strictly speaking, not conforming) version of
// the library parts we need, with a coroutine_handle that counts the
// objects that refer to a transfer target.

int live;

namespace std {
template <typename R, typename...> struct coroutine_traits
{
  using promise_type = typename R::promise_type;
};

template <typename P = void> struct coroutine_handle;

template <> struct coroutine_handle<void>
{
  void *ptr = nullptr;
  bool tracked = false;
  coroutine_handle () noexcept {}
  coroutine_handle (const coroutine_handle &o) noexcept
    : ptr (o.ptr), tracked (o.tracked)
  {
    if (tracked)
      ++live;
  }
  coroutine_handle &operator= (const coroutine_handle &o) noexcept
  {
    if (tracked)
      --live;
    ptr = o.ptr;
    tracked = o.tracked;
    if (tracked)
      ++live;
    return *this;
  }
  ~coroutine_handle ()
  {
    if (tracked)
      --live;
  }
  void *address () const noexcept { return ptr; }
  static coroutine_handle from_address (void *p) noexcept
  {
    coroutine_handle h;
    h.ptr = p;
    return h;
  }
  explicit operator bool () const noexcept { return ptr; }
  bool done () const noexcept { return __builtin_coro_done (ptr); }
  void resume () const { __builtin_coro_resume (ptr); }
  void destroy () const { __builtin_coro_destroy (ptr); }
  coroutine_handle track () const
  {
    coroutine_handle h;
    h.ptr = ptr;
    h.tracked = true;
    ++live;
    return h;
  }
};

template <typename P> struct coroutine_handle : coroutine_handle<>
{
  static coroutine_handle from_address (void *p) noexcept
  {
    coroutine_handle h;
    h.ptr = p;
    return h;
  }
  static coroutine_handle from_promise (P &p) noexcept
  {
    return from_address (__builtin_coro_promise ((char *) &p,
						 __alignof (P), true));
  }
  P &promise () const
  {
    return *static_cast<P *> (__builtin_coro_promise (ptr, __alignof (P),
						      false));
  }
  coroutine_handle track () const
  {
    coroutine_handle h;
    h.ptr = ptr;
    h.tracked = true;
    ++live;
    return h;
  }
};
} // namespace std

struct suspend_always
{
  bool await_ready () const noexcept { return false; }
  void await_suspend (std::coroutine_handle<>) const noexcept {}
  void await_resume () const noexcept {}
};

int b_runs;

struct task
{
  struct promise_type
  {
    task get_return_object ()
    {
      return {std::coroutine_handle<promise_type>::from_promise (*this)};
    }
    suspend_always initial_suspend () noexcept { return {}; }
    suspend_always final_suspend () noexcept { return {}; }
    void return_void () {}
    void unhandled_exception () { __builtin_abort (); }
  };
  std::coroutine_handle<promise_type> h;
};

/* Return a coroutine_handle<>.  */
struct transfer_void
{
  std::coroutine_handle<> to;
  bool await_ready () { return false; }
  std::coroutine_handle<> await_suspend (std::coroutine_handle<>)
  {
    return to.track ();
  }
  void await_resume () {}
};

/* Return a coroutine_handle<promise_type>.  */
struct transfer_promise
{
  std::coroutine_handle<task::promise_type> to;
  bool await_ready () { return false; }
  std::coroutine_handle<task::promise_type>
  await_suspend (std::coroutine_handle<task::promise_type>)
  {
    return to.track ();
  }
  void await_resume () {}
};

/* Likewise, with a virtual await_suspend (c++/125289).  */
struct transfer_base
{
  bool await_ready () { return false; }
  virtual std::coroutine_handle<> await_suspend (std::coroutine_handle<>) = 0;
  void await_resume () {}
};

struct transfer_virtual : transfer_base
{
  std::coroutine_handle<> to;
  transfer_virtual (std::coroutine_handle<> h) : to (h) {}
  std::coroutine_handle<> await_suspend (std::coroutine_handle<>) override
  {
    return to.track ();
  }
};

task
b ()
{
  for (;;)
    {
      /* The handle we were transferred to with must be gone.  */
      if (live != 0)
	__builtin_abort ();
      ++b_runs;
      co_await suspend_always {};
    }
}

task
a (task t)
{
  co_await transfer_void {t.h};
  co_await transfer_promise {t.h};
  transfer_virtual v {t.h};
  co_await static_cast<transfer_base &> (v);
}

int
main ()
{
  task tb = b ();
  task ta = a (tb);
  ta.h.resume ();
  if (b_runs != 1 || live != 0 || ta.h.done ())
    __builtin_abort ();
  ta.h.resume ();
  if (b_runs != 2 || live != 0 || ta.h.done ())
    __builtin_abort ();
  ta.h.resume ();
  if (b_runs != 3 || live != 0 || ta.h.done ())
    __builtin_abort ();
  ta.h.resume ();
  if (b_runs != 3 || live != 0 || !ta.h.done ())
    __builtin_abort ();
  ta.h.destroy ();
  tb.h.destroy ();
  if (live != 0)
    __builtin_abort ();
}
