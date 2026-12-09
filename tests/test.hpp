// A very small test harness: no dependency to fetch, the same on every platform.
#pragma once

#include <cstdio>
#include <functional>
#include <sstream>
#include <string>
#include <vector>

namespace ucbid::test {

struct Case {
    const char* area;
    const char* name;
    std::function<void()> fn;
};
std::vector<Case>& registry();
void fail(const char* file, int line, const std::string& what);

struct Register {
    Register(const char* area, const char* name, std::function<void()> fn) {
        registry().push_back({area, name, std::move(fn)});
    }
};

template <class A, class B> std::string describe(const A& a, const B& b) {
    std::ostringstream s;
    s << a << " != " << b;
    return s.str();
}

} // namespace ucbid::test

#define UCBID_CAT2(a, b) a##b
#define UCBID_CAT(a, b) UCBID_CAT2(a, b)
#define TEST(area, name)                                                                                     \
    static void UCBID_CAT(test_fn_, __LINE__)();                                                             \
    static ucbid::test::Register UCBID_CAT(test_reg_, __LINE__)(area, name, UCBID_CAT(test_fn_, __LINE__));  \
    static void UCBID_CAT(test_fn_, __LINE__)()

#define CHECK(cond)                                                                                          \
    do {                                                                                                     \
        if (!(cond)) ucbid::test::fail(__FILE__, __LINE__, #cond);                                           \
    } while (0)

#define CHECK_EQ(a, b)                                                                                       \
    do {                                                                                                     \
        const auto& ucbid_a_ = (a);                                                                          \
        const auto& ucbid_b_ = (b);                                                                          \
        if (!(ucbid_a_ == ucbid_b_))                                                                         \
            ucbid::test::fail(__FILE__, __LINE__, std::string(#a " == " #b ": ") +                          \
                                                      ucbid::test::describe(ucbid_a_, ucbid_b_));            \
    } while (0)
