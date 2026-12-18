
//cache Manager threadsafe and singleton using smart pointer
#include <iostream>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <string>
using namespace std;
template<typename Key, typename Value>
class CacheManager
{
public:
    //using ValuePtr = std::shared_ptr<Value>;
    using ValuePtr = std::unique_ptr<Value>;

    CacheManager(const CacheManager&) = delete;
    CacheManager& operator=(const CacheManager&) = delete;
    CacheManager( CacheManager&&) = delete;
    CacheManager& operator=( CacheManager&&) = delete;

    static CacheManager& getinstance()
    {
        static CacheManager inst;
        return inst;
    }
        
    //ValuePtr get(const Key& key) //shared ptr
    Value* get(const Key& key) 
    {
        std::lock_guard<std::mutex>lock1(mutex_);
        auto it = Cache_.find(key);
        if (it != Cache_.end())
            //return it->second;
            return it->second.get(); //unique ptr's get method return rawptr 
                                     //without transfer ownership
        return nullptr;
    }
    void put(const Key& key, ValuePtr valu)
    {
        std::lock_guard<std::mutex>lock1(mutex_);
        //Cache_[key] = valu; //shared ptr
        Cache_[key] = std::move( valu);

    }

    bool contains(const Key& key)
    {
        std::lock_guard<std::mutex>lock1(mutex_);
        return Cache_.find(key) != Cache_.end();
                //cache_.find(key) != cache_.end();
    }
    size_t Csize()
    {
        std::lock_guard<std::mutex>lock1(mutex_);
        return Cache_.size();

    }

    void remove(const Key& key)
    {
        std::lock_guard<std::mutex>lock1(mutex_);
        Cache_.erase(key);
    }
private:
    
    std::unordered_map<Key,ValuePtr > Cache_;
    std::mutex mutex_;
    CacheManager() = default;
    ~CacheManager() = default;
};
int main()
{
    std::cout << "Hello World!\n";
    auto& cache = CacheManager<int,std::string>::getinstance();
    //auto& cache = CacheManager<int, std::string>::getInstance();
//    cache.put(1, std::make_shared<std::string>("Anthony")); //sshared_ptr
  //  cache.put(2, std::make_shared<std::string>("Robert"));
   
    cache.put(1, std::make_unique<std::string>("Anthony"));
    cache.put(2, std::make_unique<std::string>("Robert"));

    auto value = cache.get(2);
    std::cout<<*value<<std::endl;
    //int size = Csize();
    std::cout << cache.Csize() << std::endl;
    std::cout << cache.contains(2) << std::endl;
    cache.remove(2);
    std::cout << cache.Csize() << std::endl;
    std::cout << cache.contains(2) << std::endl;


}
