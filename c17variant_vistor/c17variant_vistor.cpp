#include <iostream>
#include <variant>
#include <vector>
#include <cstdint>

// 1. Define distinct message types (value types, zero heap overhead)
struct NewOrder {
    uint64_t order_id;
    double price;
    uint32_t qty;
};

struct Trade {
    uint64_t order_id;
    uint32_t exec_qty;
};

struct Cancel {
    uint64_t order_id;
};

// 2. Group them into a single type-safe variant
using MarketEvent = std::variant<NewOrder, Trade, Cancel>;

// 3. Helper boilerplate to combine multiple lambdas into one visitor
template<class... Ts> struct overloaded : Ts... { using Ts::operator()...; };
template<class... Ts> overloaded(Ts...) -> overloaded<Ts...>; // C++17 deduction guide

int main() {
    // Store different message types in the same contiguous vector
    std::vector<MarketEvent> feed = {
        NewOrder{101, 150.25, 500},
        Trade{101, 200},
        Cancel{101}
    };

    // 4. Process each event using std::visit
    for (const auto& event : feed) {
        std::visit(overloaded{
            [](const NewOrder& msg) {
                std::cout << "[NEW]    ID: " << msg.order_id
                          << " @ " << msg.price << " (" << msg.qty << ")\n";
            },
            [](const Trade& msg) {
                std::cout << "[TRADE]  ID: " << msg.order_id
                          << " filled: " << msg.exec_qty << "\n";
            },
            [](const Cancel& msg) {
                std::cout << "[CANCEL] ID: " << msg.order_id << "\n";
            }
            }, event);
    }

    return 0;
}
