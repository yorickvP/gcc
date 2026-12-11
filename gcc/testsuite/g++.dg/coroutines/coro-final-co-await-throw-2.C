// { dg-do compile }
// [dcl.fct.def.coroutine]/15: co_await promise.final_suspend () shall not be
// potentially-throwing; that includes a call to a non-member
// operator co_await that returns a reference.

#include <coroutine>

struct aw {
  bool await_ready () noexcept { return true; }
  void await_suspend (std::coroutine_handle<>) noexcept {}
  void await_resume () noexcept {}
};
aw the_aw;

struct fs {};
aw &operator co_await (fs) { return the_aw; } // { dg-error "required to be non-throwing" }

struct task {
  struct promise_type {
    task get_return_object () noexcept;
    std::suspend_never initial_suspend () noexcept;
    fs final_suspend () noexcept;
    void unhandled_exception ();
    void return_void ();
  };
};

task f () { co_return; }
