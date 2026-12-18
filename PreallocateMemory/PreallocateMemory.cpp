/******************************************************************************

                              Online C++ Compiler.
               Code, Compile, Run and Debug C++ program online.
Write your code in this editor and press "Run" button to compile and execute it.

*******************************************************************************/

#include <iostream>
#include <memory>
#include <vector>
#include <stdexcept>
#include <cstddef>
#include <cstring>

struct Transcation
{
    uint64_t card_id{ 0 };
    double amount;
    int status{ 0 };
    char card_fingerprint[64];

    void reset()
    {
        card_id = 0;
        amount = 0;
        status = 0;
        std::fill(std::begin(card_fingerprint), std::end(card_fingerprint), 0);
    }


};
class TransactionPool
{
public:
    TransactionPool(const TransactionPool&) = delete;
    TransactionPool& operator=(const TransactionPool&) = delete;
    TransactionPool(TransactionPool&&) noexcept = default;
    TransactionPool& operator=(TransactionPool&&) noexcept = default;

    ~TransactionPool() = default;
    explicit TransactionPool(size_t capacity)
    {
        m_capacity = capacity;
        m_available.reserve(capacity);
        m_store = std::make_unique<Transcation[]>(capacity);

        for (size_t i = 0; i < capacity; i++)
        {
            m_available.push_back(&m_store[i]);
        }


    }

    Transcation* acquire()
    {
        if (m_available.empty())
        {
            throw std::runtime_error("Transaction pool exhausted! Trigger backpressure loop");
        }
        Transcation* ptr = m_available.back();
        m_available.pop_back();
        return ptr;
    }

    void release(Transcation* ptr)
    {
        ptr->reset();
        m_available.push_back(ptr);
    }

    void available_Count()
    {
        std::cout << "available free count" << m_available.size() << std::endl;
    }
    void totalcapacity()
    {
        std::cout << "total capacity" << m_capacity << std::endl;
    }
private:
    size_t m_capacity;
    std::vector<Transcation*>m_available;
    std::unique_ptr<Transcation[]>m_store;

};
int main()
{
    std::cout << "Hello World" << std::endl;
    TransactionPool Tpool(1024);
    Tpool.totalcapacity();
    Tpool.available_Count();

    Transcation* Tp = Tpool.acquire();

    std::string str1 = "sdfsfsdf";
    std::strcpy(Tp->card_fingerprint, str1.c_str());
    Tp->amount = 341234;
    Tp->card_id = 324214214;
    Tpool.totalcapacity();
    Tpool.available_Count();
    Transcation* tx2 = Tpool.acquire();
    Tpool.available_Count();

    // Release back to pool
    Tpool.release(Tp);
    Tpool.available_Count();

    return 0;
}