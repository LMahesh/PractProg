// produconsthread.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#include <iostream>
#include <thread>
#include <vector>
#include <queue>
#include <fstream>
#include <condition_variable>
#include <string>
#include <mutex>

std::ofstream data_file("shared_data.txt");
std::queue<int>data_que;
std::mutex mtx;
std::condition_variable cv;
bool producer_done = false;

void producer()
{
    for (int i = 1; i <= 20; i++)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        {
            std::lock_guard<std::mutex>lock1(mtx);
            if (data_file.is_open())
            {
                data_file << i;
                data_file.flush();
            }
            data_que.push(i);
            std::cout << "producer produce and wrot to file: " << i << std::endl;

        }
        cv.notify_one();
    }
    {
        std::lock_guard<std::mutex>lock(mtx);
        producer_done = true;

    }
    cv.notify_all();
}

void consumer(int id)
{

    while (true)
    {
        int value = 0;
        {
            std::unique_lock<std::mutex>lock(mtx);
            cv.wait(lock, []() {return !data_que.empty() || producer_done; });
            //cv.wait(lock, [] { return !data_queue.empty() || producer_done; });
            if (data_que.empty() && producer_done)
            {
                lock.unlock(); // Unlock before notifying to avoid lock-strgulations
                cv.notify_one();
                break;
            }
            value = data_que.front();
            data_que.pop();
        }
        std::cout << "consumer id: " << id << "consumed data: " << value << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(180));

    }
    std::cout << "----consumer id: " << id << " exited--------" << std::endl;
}

int main()
{
    std::cout << "Hello World!\n"<<std::endl;
    std::vector<std::thread>consumerlist;
    std::thread prod_thread(producer);
    for (int i = 1; i <=3; i++)
        consumerlist.push_back(std::thread(consumer, i));

    prod_thread.join();

    for (auto& consth : consumerlist)
        consth.join();
    if (data_file.is_open())
    {
        data_file.close();
    }
}


/*
//lockfree version
// produconsthread.cpp
#include <iostream>
#include <thread>
#include <vector>
#include <fstream>
#include <string>
#include <atomic>

// Constants for the ring buffer
constexpr size_t CAPACITY = 32;

// Lock-free Bounded Queue (Ring Buffer)
struct LockFreeQueue {
    int buffer[CAPACITY];
    std::atomic<size_t> head{0};
    std::atomic<size_t> tail{0};

    bool push(int value) {
        size_t current_tail = tail.load(std::memory_order_relaxed);
        size_t current_head = head.load(std::memory_order_acquire);

        // Check if queue is full
        if ((current_tail + 1) % CAPACITY == current_head) {
            return false;
        }

        buffer[current_tail] = value;
        // Release memory order ensures the consumer sees the written value
        tail.store((current_tail + 1) % CAPACITY, std::memory_order_release);
        return true;
    }

    bool pop(int& value) {
        size_t current_head = head.load(std::memory_order_relaxed);
        size_t current_tail = tail.load(std::memory_order_acquire);

        // Check if queue is empty
        if (current_head == current_tail) {
            return false;
        }

        value = buffer[current_head];
        // Release memory order ensures the slot is freed up safely
        head.store((current_head + 1) % CAPACITY, std::memory_order_release);
        return true;
    }

    bool empty() {
        return head.load(std::memory_order_acquire) == tail.load(std::memory_order_acquire);
    }
};

// Shared resources
std::ofstream data_file("shared_data.txt");
LockFreeQueue data_que;
std::atomic<bool> producer_done{false};

void producer() {
    for (int i = 1; i <= 20; i++) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));

        // File I/O remains isolated to the single producer thread (Thread-safe by confinement)
        if (data_file.is_open()) {
            data_file << i;
            data_file.flush();
        }

        // Lock-free spin until space opens up in the queue
        while (!data_que.push(i)) {
            std::this_thread::yield();
        }

        std::cout << "producer produce and wrote to file: " << i << std::endl;
    }

    // Set atomic completion flag
    producer_done.store(true, std::memory_order_release);
}

void consumer(int id) {
    while (true) {
        int value = 0;

        // Lock-free attempt to pop data
        if (data_que.pop(value)) {
            std::cout << "consumer id: " << id << " consumed data: " << value << std::endl;
            std::this_thread::sleep_for(std::chrono::milliseconds(180));
        } else {
            // If queue is empty and producer is finished, safe to exit
            if (producer_done.load(std::memory_order_acquire) && data_que.empty()) {
                break;
            }
            // Yield CPU if queue is temporarily empty to prevent aggressive core spinning
            std::this_thread::yield();
        }
    }
    std::cout << "----consumer id: " << id << " exited--------" << std::endl;
}

int main() {
    std::cout << "Hello World!\n" << std::endl;

    std::vector<std::thread> consumerlist;
    std::thread prod_thread(producer);

    for (int i = 1; i <= 3; i++) {
        consumerlist.push_back(std::thread(consumer, i));
    }

    prod_thread.join();
    for (auto& consth : consumerlist) {
        consth.join();
    }

    if (data_file.is_open()) {
        data_file.close();
    }
}



*/