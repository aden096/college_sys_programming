#include <iostream>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <optional>

template <typename T> 
class SafeQueue
{
private:
    std::queue<T> q;            // Queue 
    mutable std::mutex mtx;     // Thread synchronization mutex
    std::condition_variable cv; // Thread synchronization condition_variable
    bool stop = false;          // Stop flag

public:

    SafeQueue() = default;
    SafeQueue(const SafeQueue&) = delete;
    SafeQueue& operator= (const SafeQueue&) = delete;

    // Pushing new element to queue
    void push(T val)
    {
        // Mutex scope
        {
            std::lock_guard<std::mutex> lock(mtx);

            // If queue is inactive then here is nothing to do
            if (stop)
                return;

            // Move(Transfer) val value as rvalue for q.push()
            q.push(std::move(val));
        }

        // Notify waiting thread about end of push
        cv.notify_one();
    }

    // Pop value with thread waiting when queue is empty
    bool wait_pop(T &out)
    {
        // unique_lock is a mutex wrapper that commonly used with condition_variable
        std::unique_lock<std::mutex> lock(mtx);

        // Thread wait until notify and until predicate is false
        cv.wait(lock, [this] { return !q.empty() or stop; });

        // If its empty and inactive then here is nothing to do
        if (q.empty() and stop) return false;

        // In other case we moving front() return value to out_value variable(not copying)
        // And poping it from queue
        out = std::move(q.front());
        q.pop();

        return true;
    }

    // optional<T> means that function can return nothing(nullopt) or value of type T
    std::optional<T> try_pop()
    {
        std::lock_guard<std::mutex> lock(mtx);

        // Nothing to return
        if (q.empty() or stop) return std::nullopt;

        // Return front element 
        T out = std::move(q.front());
        q.pop();
        return out;
    }

    // Returns "true" if SafeQueue is empty, otherwise returns "false"
    bool empty()
    {
        std::lock_guard<std::mutex> lock(mtx);
        return q.empty();
    }

    // Stop queue
    void shutdown()
    {
        // Mutex scope
        {
            std::lock_guard<std::mutex> lock(mtx);
            stop = true;
        }
        
        // Notifing all threads
        cv.notify_all();
    }

};