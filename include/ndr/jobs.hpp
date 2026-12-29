#pragma once
#include <algorithm>
#include <condition_variable>
#include <cstddef>
#include <deque>
#include <exception>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <thread>
#include <vector>

namespace ndr {
// Persistent FIFO workers. parallelFor is a synchronous barrier; callbacks must
// operate on disjoint data or perform their own synchronization.
class JobSystem {
    std::mutex mutex_;
    std::condition_variable cv_;
    std::deque<std::function<void()>> queue_;
    std::vector<std::thread> threads_;
    bool stopping_=false;
    static thread_local bool inWorker_;
    void worker();
    void stop() noexcept;
    std::future<void> submit(std::function<void()> task);
public:
    static unsigned defaultWorkers() noexcept {
        unsigned n=std::thread::hardware_concurrency();
        return n>1?std::min(n-1,16u):0u;
    }
    explicit JobSystem(unsigned workers=defaultWorkers());
    ~JobSystem();
    JobSystem(const JobSystem&)=delete;
    JobSystem& operator=(const JobSystem&)=delete;
    std::size_t workers() const noexcept { return threads_.size(); }
    template<class F> void parallelFor(std::size_t count,std::size_t grain,F&& f) {
        if (!grain) throw std::invalid_argument("zero job grain");
        if (!count) return;
        if (threads_.empty() || count<=grain || inWorker_) {
            std::invoke(f,std::size_t{0},count); return;
        }
        // Each task holds shared callable ownership. No stack-reference lifetime leak
        // if submission or callback throws. Caller-owned referents must outlive barrier.
        auto fn=std::make_shared<std::decay_t<F>>(std::forward<F>(f));
        std::vector<std::future<void>> futures;
        futures.reserve(1+(count-1)/grain);
        std::exception_ptr failure;
        try {
            for (std::size_t begin=0;begin<count;) {
                const auto end=begin+std::min(grain,count-begin);
                futures.push_back(submit([fn,begin,end]{ std::invoke(*fn,begin,end); }));
                begin=end;
            }
        } catch (...) { failure=std::current_exception(); }
        for (auto& future:futures) {
            try { future.get(); }
            catch (...) { if (!failure) failure=std::current_exception(); }
        }
        if (failure) std::rethrow_exception(failure);
    }
};
}
