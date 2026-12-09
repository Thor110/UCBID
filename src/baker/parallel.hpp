// baker: work split between threads.
#pragma once

#include "core/types.hpp"

#include <atomic>
#include <thread>
#include <vector>

namespace ucbid::baker {

// Runs body(i, thread) for i in [0, n) on the threads given, each taking the next index as it finishes
// one. The caller makes sure the answer does not depend on which thread took which index.
template <class Body>
void parallel_for(usize n, unsigned threads, const Body& body) {
    std::atomic<usize> next{0};
    std::vector<std::thread> pool;
    for (unsigned t = 0; t < threads; ++t)
        pool.emplace_back([&, t] {
            for (usize i = next++; i < n; i = next++) body(i, t);
        });
    for (std::thread& th : pool) th.join();
}

} // namespace ucbid::baker
