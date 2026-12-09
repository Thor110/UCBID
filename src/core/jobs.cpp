#include "core/jobs.hpp"

#include <algorithm>

namespace ucbid {

JobSystem::JobSystem(unsigned threads) {
    if (threads == 0) threads = std::max(1u, std::thread::hardware_concurrency());
    for (unsigned i = 1; i < threads; ++i) workers_.emplace_back([this] { worker_loop(); });
}

JobSystem::~JobSystem() {
    {
        std::lock_guard lock(mutex_);
        stop_ = true;
    }
    wake_.notify_all();
    for (auto& t : workers_) t.join();
}

void JobSystem::run_items() {
    for (;;) {
        usize i;
        {
            std::lock_guard lock(mutex_);
            if (next_ >= count_) return;
            i = next_++;
        }
        (*fn_)(i);
        {
            std::lock_guard lock(mutex_);
            if (++finished_ == count_) done_.notify_all();
        }
    }
}

void JobSystem::worker_loop() {
    u64 seen = 0;
    for (;;) {
        {
            std::unique_lock lock(mutex_);
            wake_.wait(lock, [&] { return stop_ || generation_ != seen; });
            if (stop_) return;
            seen = generation_;
        }
        run_items();
    }
}

void JobSystem::parallel_for(usize count, const std::function<void(usize)>& fn) {
    if (count == 0) return;
    if (workers_.empty() || count == 1) {
        for (usize i = 0; i < count; ++i) fn(i);
        return;
    }
    {
        std::lock_guard lock(mutex_);
        fn_ = &fn;
        count_ = count;
        next_ = 0;
        finished_ = 0;
        ++generation_;
    }
    wake_.notify_all();
    run_items();
    std::unique_lock lock(mutex_);
    done_.wait(lock, [&] { return finished_ == count_; });
    fn_ = nullptr;
    count_ = 0;
}

} // namespace ucbid
