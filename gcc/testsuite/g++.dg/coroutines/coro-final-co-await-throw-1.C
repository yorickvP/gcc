// { dg-do compile }
// [dcl.fct.def.coroutine]/15: co_await promise.final_suspend () shall not be
// potentially-throwing; that includes a call to operator co_await, also
// when it returns a reference.

#include <coroutine>

struct aw {
  bool await_ready () noexcept { return true; }
  void await_suspend (std::coroutine_handle<>) noexcept {}
  void await_resume () noexcept {}
};
aw the_aw;

struct fs1 {
  aw &operator co_await () { return the_aw; } // { dg-error "required to be non-throwing" }
};

struct fs3 {
  aw &operator co_await () noexcept { return the_aw; }
};

/* The final_suspend result is not a temporary, so its destructor is not
   called and can throw.  */
struct fs4 {
  ~fs4 () noexcept (false);
  aw operator co_await () noexcept { return {}; }
};
fs4 the_fs4;

template <typename FS, typename R = FS>
struct task {
  struct promise_type {
    task get_return_object () noexcept;
    std::suspend_never initial_suspend () noexcept;
    R final_suspend () noexcept;
    void unhandled_exception ();
    void return_void ();
  };
};

/* These are valid; check them first, before an error prevents us from
   looking at the final suspend of later coroutines.  */
task<fs3> f3 () { co_return; }
task<fs4, fs4 &> f4 () { co_return; }
task<fs1> f1 () { co_return; }
