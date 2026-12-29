#include "ndr/jobs.hpp"

namespace ndr {
thread_local bool JobSystem::inWorker_=false;
JobSystem::JobSystem(unsigned workers) {
    threads_.reserve(workers);
    try {
        for (unsigned i=0;i<workers;++i) threads_.emplace_back([this]{worker();});
    } catch (...) { stop(); throw; }
}
JobSystem::~JobSystem(){ stop(); }
void JobSystem::stop() noexcept {
    { std::lock_guard lock(mutex_); stopping_=true; }
    cv_.notify_all();
    for (auto& t:threads_) if (t.joinable()) t.join();
}
void JobSystem::worker() {
    inWorker_=true;
    for (;;) {
        std::function<void()> task;
        {
            std::unique_lock lock(mutex_);
            cv_.wait(lock,[this]{return stopping_||!queue_.empty();});
            if (stopping_&&queue_.empty()) break;
            task=std::move(queue_.front()); queue_.pop_front();
        }
        task(); // packaged_task captures callback exceptions in its future
    }
    inWorker_=false;
}
std::future<void> JobSystem::submit(std::function<void()> task) {
    auto p=std::make_shared<std::packaged_task<void()>>(std::move(task));
    auto result=p->get_future();
    {
        std::lock_guard lock(mutex_);
        if (stopping_) throw std::logic_error("job system stopping");
        queue_.emplace_back([p]{(*p)();});
    }
    cv_.notify_one();
    return result;
}
}
