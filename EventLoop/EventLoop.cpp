#include <iostream>
#include <thread>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <chrono>

// Raw C-style function pointer taking no arguments and returning void
typedef void (*FnPtr)();

class EventLoop {
private:
    std::queue<FnPtr> fifoQueue;
    std::mutex mtx;
    std::condition_variable cv;
    bool running = true;

public:
    // Called by Worker Threads (Thread1, Thread2, Threadn)
    void postTask(FnPtr fn) {
        if (!fn) return; // Guard against null function pointers
        {
            std::lock_guard<std::mutex> lock(mtx);
            fifoQueue.push(fn);
        }
        cv.notify_one(); // Wake up the MainThread
    }

    // Called by MainThread to process the FIFO queue
    void run() {
        while (true) {
            FnPtr task = nullptr;
            {
                std::unique_lock<std::mutex> lock(mtx);

                // Wait until there is a function pointer in the queue or stop() is called
                cv.wait(lock, [this]() {
                    return !fifoQueue.empty() || !running;
                    });

                // Exit if stopped and queue is drained
                if (!running && fifoQueue.empty()) {
                    break;
                }

                // Pop the front C-style function pointer (FIFO)
                task = fifoQueue.front();
                fifoQueue.pop();
            }

            // Invoke the raw function pointer on the MainThread
            if (task != nullptr) {
                task();
            }
        }
    }

    // Safely shut down the EventLoop
    void stop() {
        {
            std::lock_guard<std::mutex> lock(mtx);
            running = false;
        }
        cv.notify_all();
    }
};

// Free functions matching the signature void (*)()
void fnptr1() {
    std::cout << "[MainThread] Executing fnptr1 (pushed by Thread 1)\n";
}

void fnptr2() {
    std::cout << "[MainThread] Executing fnptr2 (pushed by Thread 2)\n";
}

void fnptr3() {
    std::cout << "[MainThread] Executing fnptr3 (pushed by Thread 3)\n";
}

int main() {
    EventLoop loop;

    // Worker threads pass the address of free functions (&fnptr1 or just fnptr1)
    std::thread t1([&loop]() {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        loop.postTask(&fnptr1);
        });

    std::thread t2([&loop]() {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        loop.postTask(&fnptr2);
        });

    std::thread t3([&loop]() {
        std::this_thread::sleep_for(std::chrono::milliseconds(150));
        loop.postTask(&fnptr3);
        });

    // Helper thread to stop the loop once all workers finish posting
    std::thread stopper([&]() {
        t1.join();
        t2.join();
        t3.join();
        loop.stop();
        });

    // MainThread runs the EventLoop
    std::cout << "[MainThread] Starting EventLoop...\n";
    loop.run();
    std::cout << "[MainThread] EventLoop finished.\n";

    stopper.join();
    return 0;
}
