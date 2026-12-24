#include <atomic>
#include <cassert>
#include <chrono>
#include <future>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>
#include "threadpool.hpp" // include SafeQueue with himself

int default_task(int x, int y)
{
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    return x + y;
}

// Task that should throw an exception
std::string exception_task(ThreadPool *tp, std::shared_future<void> pool_stopped_signal)
{
    // Waiting for signal from main thread
    pool_stopped_signal.wait();

    // Trying to submit new task
    tp->submit([](){});
    return "Done!";
}

// Test #1: runtime_exception
void test_threadpool_shutdown_exception()
{
    std::cout << "=== Test #1: Exception test and std::future ===\n";
    ThreadPool pool(4);

    // Promise<> - obj that promises set some value to future<>
    std::promise<void> stop_promise;

    // shared_future - future<> that can be accessed form another thread(signalize problematic thread)
    std::shared_future<void> stop_signal = stop_promise.get_future().share();

    // Submiting tasks
    auto f1 = pool.submit(default_task, 8, 7);
    auto f2 = pool.submit(default_task, 4, 5);
    auto f3 = pool.submit(exception_task, &pool, stop_signal);

    // Closing thread pool and signalizing problematic thread
    pool.shutdown();
    stop_promise.set_value();
    std::cout << "Pool stopped!\n";

    // Output from normal tasks
    std::cout << "Result 1: " << f1.get() << std::endl;
    std::cout << "Result 2: " << f2.get() << std::endl;

    // Trying to get result from wrong one
    bool caught_from_task = false;
    try
    {
        f3.get();
    }
    catch (const std::runtime_error &e)
    {
        caught_from_task = true;
        std::cout << "RUNTIME_ERROR (from third thread): " << e.what() << '\n';
    }
    assert(caught_from_task);

    // Trying to submit in main thread(direct submit)
    bool caught_direct_submit = false;
    try
    {
        pool.submit([](){});
    }
    catch (const std::runtime_error &e)
    {
        caught_direct_submit = true;
        std::cout << "RUNTIME_ERROR (direct submit): " << e.what() << '\n';
    }
    assert(caught_direct_submit);

    std::cout << "[PASS] test_threadpool_shutdown_exception\n";
}

// Test #2: 4 thread-generators, each processes about 2500 task (must be 10 000 completed tasks in total)
void test_threadpool_parallel_generators()
{
    // Constatns that can be calculated at compilation step
    constexpr int num_generators = 4;
    constexpr int tasks_per_generator = 2500;
    constexpr int total_expected = num_generators * tasks_per_generator; // 10 000

    // Atomic counter
    std::atomic<int> executed_tasks_counter{0};
    
    // ThreadPool scope
    {
        ThreadPool pool(num_generators);

        // Generator vector
        std::vector<std::thread> generators;
        generators.reserve(num_generators);


        // Creating tasks, that incrementing atomic counter
        for (int g = 0; g < num_generators; ++g)
        {
            generators.emplace_back([&pool, &executed_tasks_counter]()
                                    {
                                        // Creating 2500 tasks per generator
                                        for (int i = 0; i < tasks_per_generator; ++i)
                                        {
                                            pool.submit([&executed_tasks_counter](){ executed_tasks_counter.fetch_add(1, std::memory_order_relaxed); });
                                        }
                                    });
        }
        // Joining all generators
        for (auto &gen : generators) gen.join();
    }    

    // Assume that counter == 10 000
    assert(executed_tasks_counter.load() == total_expected);
    std::cout << "[PASS] test_threadpool_parallel_generators: " 
              << executed_tasks_counter.load() << " == " << total_expected << std::endl;
}

int main()
{
    test_threadpool_shutdown_exception();
    test_threadpool_parallel_generators();
    return 0;
}