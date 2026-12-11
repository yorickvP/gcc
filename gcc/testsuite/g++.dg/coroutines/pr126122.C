// PR c++/126122
// { dg-do compile }
// A user-provided coroutine_handle with a non-trivial destructor, returned
// by value from await_suspend.

struct Task;
struct promise_type {
    Task get_return_object();
    struct suspend_never {
        bool await_ready() const noexcept { return true; }
        template<typename Promise>
        void await_suspend(Promise) const noexcept {}
        void await_resume() const noexcept {}
    };
    suspend_never initial_suspend();
    struct suspend_always {
        bool await_ready() const noexcept { return false; }
        template<typename Promise>
        void await_suspend(Promise) const noexcept {}
        void await_resume() const noexcept {}
    };
    suspend_always final_suspend() noexcept;
    void unhandled_exception() {}
    void return_void() {}
};

namespace std {
    template <typename Ret, typename... Args>
    struct coroutine_traits { using promise_type = ::promise_type; };

    template <typename Promise = void> struct coroutine_handle;
    template<> struct coroutine_handle<void> {
        void* ptr = nullptr;
        void* address();
        ~coroutine_handle() {}
    };
    template<typename Promise>
    struct coroutine_handle : coroutine_handle<void> {
        Promise* ptr = nullptr;
        static coroutine_handle<Promise> from_address(void* p) { return {}; }
    };
}

struct Task {
    std::coroutine_handle<> handle;
    bool await_ready() const noexcept { return false; }
    std::coroutine_handle<> await_suspend(std::coroutine_handle<>) noexcept { return handle; }
    void await_resume() const noexcept {}
};

Task promise_type::get_return_object() { return {}; }

Task my_coroutine() {
    co_await []() -> Task { co_return; }();
    co_return;
}
