// { dg-do run }
#include <coroutine>
#include <cassert>

struct A {
    bool await_ready() { return false; }
    void await_suspend(std::coroutine_handle<>) {}
    int await_resume() { return 42; }
};

struct Task {
    struct promise_type {
        int value_ = 0;
        std::suspend_always initial_suspend() { return {}; }
        std::suspend_always final_suspend() noexcept { return {}; } 
        Task get_return_object() { 
            return Task{std::coroutine_handle<promise_type>::from_promise(*this)}; 
        }
        void unhandled_exception() {}
        void return_value(int v) { value_ = v; }
    };

    std::coroutine_handle<promise_type> h_;
    
    explicit Task(std::coroutine_handle<promise_type> h) : h_(h) {}
    ~Task() { if(h_) h_.destroy(); }

    int result() {
        if (!h_) return -1;
        while (!h_.done()) h_.resume(); 
        return h_.promise().value_;
    }
};

Task foo()
{
    co_await (true ? A{} : A{}); // Conditional operator with custom awaitable
    co_return 1;
}
int main() { Task t = foo(); return t.result() == 1 ? 0 : 1; }
