/***************
* head points to the next element to remove.

tail points to the next empty slot to insert.

Both are std::atomic<size_t>, so producer and consumer can update them safely without a mutex.

memory_order_release ensures writes are visible before updating tail.

memory_order_acquire ensures the consumer sees the written data after reading tail.
***********************/
/*
#include <atomic>
#include <iostream>
#include <thread>
template<typename T, size_t Size>
class LockFreeQueue {
private:
    T buffer[Size];
    std::atomic<size_t> head{ 0 }; // read index
    std::atomic<size_t> tail{ 0 }; // write index

public:
    bool enqueue(const T& value) {
        size_t t = tail.load(std::memory_order_relaxed);
        size_t next = (t + 1) % Size;

        if (next == head.load(std::memory_order_acquire))
            return false; // Queue full

        buffer[t] = value;
        tail.store(next, std::memory_order_release);
        return true;
    }

    bool dequeue(T& value) {
        size_t h = head.load(std::memory_order_relaxed);

        if (h == tail.load(std::memory_order_acquire))
            return false; // Queue empty

        value = buffer[h];
        head.store((h + 1) % Size, std::memory_order_release);
        return true;
    }
};







int main() {
    LockFreeQueue<int, 8> q;

    std::thread producer([&]() {
        for (int i = 1; i <= 5; i++)
            q.enqueue(i);
        });

    std::thread consumer([&]() {
        int x;
        int count = 0;

        while (count < 5) {
            if (q.dequeue(x)) {
                std::cout << x << std::endl;
                count++;
            }
            else
            {
                std::this_thread::yield(); //optional
            }
        }
        });

    producer.join();
    consumer.join();
}

*/
#include <iostream>
#include <thread>
#include <chrono>
#include <atomic>
#include <cstddef>
#include <optional>
#include <vector>
#include <new> // For std::hardware_destructive_interference_size

template <typename T>
class SPSCQueue {
public:
    explicit SPSCQueue(size_t capacity)
        : capacity_(capacity), buffer_(capacity) {
        // Enforce atomic types are natively lock-free at runtime
        static_assert(std::atomic<size_t>::is_always_lock_free,
            "This queue requires lock-free size_t atomics");
    }

    // Non-copyable and non-movable due to thread safety semantics
    SPSCQueue(const SPSCQueue&) = delete;
    SPSCQueue& operator=(const SPSCQueue&) = delete;
    SPSCQueue(SPSCQueue&&) = delete;
    SPSCQueue& operator=(SPSCQueue&&) = delete;

    // Pushes an item into the queue. Only called by the Producer thread.
    bool push(const T& item) {
        const size_t current_head = head_.load(std::memory_order_acquire);
        const size_t current_tail = tail_.load(std::memory_order_relaxed);

        // Check if full (tail has wrapped around and caught up to head)
        //if ((current_tail + 1) % capacity_ == current_head) 
        if (((current_tail + 1) & (capacity_- 1)) == current_head)
        {
            return false; // Queue is full
        }

        buffer_[current_tail] = item;

        // Use 'release' order to guarantee the eleme
        // ex does.
        tail_.store((current_tail + 1) & (capacity_-1), std::memory_order_release);
        return true;
    }

    // Pops an item from the queue. Only called by the Consumer thread.
    bool pop(T& value) {
        const size_t current_head = head_.load(std::memory_order_relaxed);

        // Use 'acquire' order
        //  to ensure we see the writes made by the producer
        const size_t current_tail = tail_.load(std::memory_order_acquire);

        // Check if empty (head has caught up to tail)
        if (current_head == current_tail) {
            return false; // Queue is empty
        }

        value = std::move(buffer_[current_head]);

        // Use 'release' order so the producer knows the space is now free
        //head_.store((current_head + 1) % capacity_, std::memory_order_release);
        head_.store((current_head + 1) & (capacity_-1), std::memory_order_release);
        return true;
    }

private:
    const size_t capacity_;
    std::vector<T> buffer_;

    // Align indices to the hardware cache line size (typically 64 bytes)
    // to prevent "False Sharing" where the cores invalidate each other's caches.
    alignas(64) std::atomic<size_t> head_{ 0 };
    alignas(64) std::atomic<size_t> tail_{ 0 };
};


int main() {
    // 1. Create a queue with room for 100 elements.
    // It must be shared by reference or pointer between threads.
    SPSCQueue<int> queue(100);

    // 2. Launch the Producer Thread
    // This thread will push numbers 0 through 49 into the queue.
    std::thread producer([&queue]() {
        for (int i = 0; i < 50; ++i) {
            // Keep trying to push if the queue is temporarily full
            while (!queue.push(i)) {
                // Yield control or sleep briefly to avoid 100% CPU usage
                std::this_thread::yield();
            }
            std::cout << "[Producer] Pushed: " << i << "\n";

            // Simulate some work time between productions
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        });

    // 3. Launch the Consumer Thread
    // This thread will continuously look for elements and pull them out.
    std::thread consumer([&queue]() {
        int received_value = 0;
        int count = 0;

        // In this example, we expect exactly 50 items.
        while (count < 50) {
            if (queue.pop(received_value)) {
                std::cout << "[Consumer] Popped: " << received_value << "\n";
                count++;
            }
            else {
                // Queue is temporarily empty, yield to give producer time
                std::this_thread::yield();
            }
        }
        });

    // 4. Wait for both background threads to finish their work cleanly
    producer.join();
    consumer.join();

    std::cout << "Execution completed successfully!\n";
    return 0;
}
////Locfreequeue SPMC(singl prod Multi cons version)
/***
* 
* 
* 
#include <iostream>
#include <vector>
#include <atomic>
#include <thread>
#include <chrono>

using namespace std;

template<typename T>
class lockfreequeue
{
public:
    lockfreequeue(size_t cap)
        : capacity_(cap), queue_(cap), head_(0), tail_(0) {}

    // Single Producer
    bool push(const T& data)
    {
        size_t current_tail = tail_.load(memory_order_relaxed);
        size_t current_head = head_.load(memory_order_acquire);

        if ((current_tail + 1) % capacity_ == current_head % capacity_)
            return false; // Queue full

        queue_[current_tail % capacity_] = data;
        tail_.store(current_tail + 1, memory_order_release);
        return true;
    }

    // Multiple Consumers
    bool pop(T& data)
    {
        while (true)
        {
            size_t current_head = head_.load(memory_order_acquire);
            size_t current_tail = tail_.load(memory_order_acquire);

            if (current_head == current_tail)
                return false; // Queue empty

            // Try to claim this item
            if (head_.compare_exchange_weak(current_head,
                                            current_head + 1,
                                            memory_order_acq_rel))
            {
                data = std::move(queue_[current_head % capacity_]);
                return true;
            }
        }
    }

private:
    vector<T> queue_;
    atomic<size_t> head_;
    atomic<size_t> tail_;
    size_t capacity_;
};

int main()
{
    lockfreequeue<int> lfq(100);

    const int totalItems = 50;
    atomic<int> consumed{0};

    // Single Producer
    thread producer([&]() {
        for (int i = 0; i < totalItems; i++)
        {
            while (!lfq.push(i))
                this_thread::yield();

            cout << "Produced: " << i << endl;
            this_thread::sleep_for(chrono::milliseconds(20));
        }
    });

    // Three Consumers
    vector<thread> consumers;
    for (int id = 0; id < 3; id++)
    {
        consumers.emplace_back([&, id]() {
            int value;
            while (consumed.load() < totalItems)
            {
                if (lfq.pop(value))
                {
                    cout << "Consumer " << id
                         << " popped " << value << endl;
                    consumed.fetch_add(1);
                }
                else
                {
                    this_thread::yield();
                }
            }
        });
    }

    producer.join();
    for (auto &t : consumers)
        t.join();

    return 0;
}
****/