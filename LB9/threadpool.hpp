#include <future>
#include <vector>
#include <thread>
#include <functional>
#include "safequeue.hpp"

class ThreadPool
{
private:
    mutable std::mutex mtx;
    std::vector<std::thread> workers;       // Threads
    SafeQueue<std::function<void()>> tasks; // Tasks
    bool stopped = false;                   // ThreadPool stop flag

    // Thread tasking
    void do_tasks()
    {
        std::function<void()> task;
        while (tasks.wait_pop(task))
            task();
    }

public:
    // "explicit" - prevents implicit type conversations

    // ThreadPool class constructor
    // hardware_concurrency returns number of supported by system concurrent threads
    explicit ThreadPool(uint n = std::thread::hardware_concurrency())
    {
        if (n == 0)
            n = 2;

        // Reserve enough memory for all threads
        workers.reserve(n);

        for (uint i = 0; i < n; i++)
            // vector<T>.emplace_back() - initializes object of type T and pushing it back
            workers.emplace_back(&ThreadPool::do_tasks, this);
    }

    // Submiting new task
    template <typename F, typename... Args>
    auto submit(F &&f, Args &&...args) -> std::future<std::invoke_result_t<F, Args...>>
    {
        // Get task return type
        using rettype = std::invoke_result_t<F, Args...>;

        // Make shareble pointer of "rettype" packaged_task that will point to callable func object with binded arguments.
        // Binding function <F> with arguments <Args>
        // forward<>() function forwards its argument preserving it like rvalue or lvalue. Without it f and args will be treated like lvalues instead rvalues
        auto task_ptr = std::make_shared<std::packaged_task<rettype()>>(std::bind(std::forward<F>(f), std::forward<Args>(args)...));

        // future<> - object that will save return value of async task
        std::future<rettype> res = task_ptr->get_future();

        // Pushing to SafeQueue callable shared pointer 
        // Prevent race condition with stopped variable
        {
            std::lock_guard<std::mutex> lock(mtx);

            // If ThreadPool is stopped throw runtime error
            // if (stopped) { throw std::runtime_error("New tasks cant be submited. Pool is closed."); }
            if (stopped)
                throw std::runtime_error("New tasks cant be submited. Pool is closed.");

            tasks.push([task_ptr]() { (*task_ptr)(); });
        }

        // Return future
        return res;
    }

    // Stop submitting new tasks and let pool-thread complete all tasks from pool
    void shutdown() 
    { 
        // Mutex scope that prevent race condition with stopped variable
        {
            std::lock_guard<std::mutex> lock(mtx);
            //if not stopped then stop
            if (!stopped)
            {
                stopped = true; 
                tasks.shutdown();
            }
        }
        
        // Join all threads
        for (auto &worker : workers)
        {
            // Not joining pool thread that called this method 
            if (worker.joinable() && worker.get_id() != std::this_thread::get_id())
            {
                worker.join();
            }
        }
    }

    // ThreadPool destructor
    ~ThreadPool() { shutdown(); }
};