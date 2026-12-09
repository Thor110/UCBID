// core: the job system (DESIGN.md §16.3).
//
// Work is split into indexed items; each item writes only its own result, and anything combined from
// several items is combined afterwards in index order. So the outcome never depends on the number of
// threads or on which thread ran what: one thread and sixteen give the same state hash.
#pragma once

#include "core/types.hpp"

#include <condition_variable>
#include <functional>
#include <mutex>
#include <thread>
#include <vector>

namespace ucbid {

class JobSystem {
public:
    // threads == 0: one per hardware thread. threads == 1: everything on the caller's thread.
    explicit JobSystem(unsigned threads = 0);
    ~JobSystem();
    JobSystem(const JobSystem&) = delete;
    JobSystem& operator=(const JobSystem&) = delete;

    unsigned threads() const { return static_cast<unsigned>(workers_.size()) + 1; }

    // Calls fn(i) for every i in [0, count), spread over the threads, and returns when all are done.
    void parallel_for(usize count, const std::function<void(usize)>& fn);

private:
    void worker_loop();
    void run_items();

    std::vector<std::thread> workers_;
    std::mutex mutex_;
    std::condition_variable wake_, done_;
    const std::function<void(usize)>* fn_ = nullptr;
    usize count_ = 0;
    usize next_ = 0;
    usize finished_ = 0;
    u64 generation_ = 0;
    bool stop_ = false;
};

} // namespace ucbid
