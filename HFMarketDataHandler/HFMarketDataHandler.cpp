#include <iostream>
#include <atomic>
#include <thread>
#include <vector>
#include <chrono>
#include <cstdint>
#include <memory>
#include <cstring>

// 1. Pack structures tightly to ensure cache-friendliness and match network bytes
#pragma pack(push, 1)
struct MarketOrderBookUpdate {
    uint64_t timestamp_ns;
    char     symbol[8];
    double   bid_price;
    double   ask_price;
    uint32_t bid_size;
    uint32_t ask_size;
};
#pragma pack(pop)

// 2. Lock-free Single-Producer Single-Consumer (SPSC) Ring Buffer
template <typename T, size_t Capacity>
class SPSCQueue {
    static_assert((Capacity& (Capacity - 1)) == 0, "Capacity must be a power of 2");
public:
    SPSCQueue() : head_(0), tail_(0) {}

    bool enqueue(const T& item) {
        const size_t current_tail = tail_.load(std::memory_order_relaxed);
        const size_t current_head = head_.load(std::memory_order_acquire);

        if ((current_tail - current_head) == Capacity) {
            return false; // Queue is full (Drop or apply backpressure)
        }

        buffer_[current_tail & (Capacity - 1)] = item;
        tail_.store(current_tail + 1, std::memory_order_release);
        return true;
    }

    bool dequeue(T& item) {
        const size_t current_head = head_.load(std::memory_order_relaxed);
        const size_t current_tail = tail_.load(std::memory_order_acquire);

        if (current_head == current_tail) {
            return false; // Queue is empty
        }

        item = buffer_[current_head & (Capacity - 1)];
        head_.store(current_head + 1, std::memory_order_release);
        return true;
    }

private:
    T buffer_[Capacity];
    // Align atomic indices to avoid false sharing across CPU L1/L2 caches
    alignas(64) std::atomic<size_t> head_;
    alignas(64) std::atomic<size_t> tail_;
};

// Global variables for thread synchronization
std::atomic<bool> running{ true };
constexpr size_t RING_BUFFER_SIZE = 1024; // Must be power of 2
SPSCQueue<MarketOrderBookUpdate, RING_BUFFER_SIZE> stream_queue;

// 3. Simulated Network I/O Thread (Ingestion)
void network_rx_loop() {
    uint64_t sequence = 0;

    while (running.load(std::memory_order_relaxed)) {
        // Simulating incoming UDP/TCP packet parsing
        MarketOrderBookUpdate update;
        update.timestamp_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(
            std::chrono::high_resolution_clock::now().time_since_epoch()).count();

        std::memcpy(update.symbol, "AAPL    ", 8);
        update.bid_price = 175.50 + (sequence % 10) * 0.05;
        update.ask_price = update.bid_price + 0.02;
        update.bid_size = 100 * (sequence % 5 + 1);
        update.ask_size = 100 * (sequence % 3 + 1);

        // Try pushing to the processing queue without locking
        if (!stream_queue.enqueue(update)) {
            // In a production system, log a buffer overflow metric here
        }

        sequence++;
        std::cout << "seq num is: " << sequence << std::endl;
        // Simulate high frequency tick pacing (e.g., microsecond intervals)
        std::this_thread::sleep_for(std::chrono::microseconds(500));
    }
}

// 4. Processing Strategy Thread (Consuming)
void trading_strategy_loop() {
    MarketOrderBookUpdate current_tick;

    while (running.load(std::memory_order_relaxed) || stream_queue.dequeue(current_tick)) {
        if (stream_queue.dequeue(current_tick)) {
            // Process the tick (cache hot path)
            std::cout << "[Processing Thread] Symbol: " << std::string(current_tick.symbol, 4)
                << " | Bid: " << current_tick.bid_price
                << " x " << current_tick.bid_size
                << " | Ask: " << current_tick.ask_price
                << " x " << current_tick.ask_size << "\n";

            // Your Alpha/Trading signals go here
        }
        else {
            // Busy-wait or hint pause to CPU to optimize power/latency when queue is empty
#if defined(__x86_64__) || defined(_M_X64)
           // __builtin_ia32_pause();
#endif
        }
    }
}

int main() {
    std::cout << "Starting High-Frequency Data Stream Pipeline...\n";

    // Spawn isolated threads
    std::thread rx_thread(network_rx_loop);
    std::thread strategy_thread(trading_strategy_loop);

    // Let the stream process for a few seconds
    std::this_thread::sleep_for(std::chrono::seconds(3)); //3secons/500 milliseconds =6000 times enqueue

    // Gracefully shut down
    running.store(false, std::memory_order_release);

    rx_thread.join();
    strategy_thread.join();

    std::cout << "Data stream handlers stopped successfully.\n";
    return 0;
}
