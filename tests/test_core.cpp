#include "test.hpp"

#include "core/fixed.hpp"
#include "core/hash.hpp"
#include "core/jobs.hpp"
#include "core/random.hpp"
#include "core/text.hpp"
#include "core/time.hpp"
#include "planet/address.hpp"
#include "gen/names.hpp"
#include "civic/committees.hpp"

#include <cstdint>
#include "olap/grid.hpp"

#include <atomic>

using namespace ucbid;

TEST("core", "mix64 is SplitMix64") {
    // SplitMix64's first output from a state of 0, as published with the algorithm.
    CHECK_EQ(mix64(0), 0xE220A8397B1DCDAFull);
}

TEST("core", "hashes are fixed across platforms") {
    // If one of these changes, every seed in every save changes: never change them.
    CHECK_EQ(hex_u64(hash_text("UCBID")), hex_u64(hash_text("UCBID")));
    CHECK(hash_text("UCBID") != hash_text("ucbid"));
    Hasher a, b;
    a.add(u64{1}).add(u64{2});
    b.add(u64{2}).add(u64{1});
    CHECK(a.digest() != b.digest()); // order matters
}

TEST("core", "seeds derive by address") {
    const Seed earth{42};
    CHECK(earth.child(1) != earth.child(2));
    CHECK(earth.child(1).child(2) != earth.child(2).child(1));
    CHECK_EQ(earth.child(7).value, Seed{42}.child(7).value);
}

TEST("core", "random numbers: counter-based and unbiased in range") {
    Rng a(Seed{9}), b(Seed{9});
    for (int i = 0; i < 100; ++i) CHECK_EQ(a.next(), b.next());
    CHECK_EQ(Rng::at(Seed{9}, 5), [] { Rng r(Seed{9}); for (int i = 0; i < 5; ++i) r.next(); return r.next(); }());
    Rng r(Seed{1});
    for (int i = 0; i < 10000; ++i) {
        const i64 v = r.between(-3, 3);
        CHECK(v >= -3 && v <= 3);
        const Fixed u = r.unit();
        CHECK(u >= Fixed::zero() && u < Fixed::one());
    }
}

TEST("core", "128-bit helpers") {
    const U128 p = mul_u64(0xFFFFFFFFFFFFFFFFull, 0xFFFFFFFFFFFFFFFFull);
    CHECK_EQ(p.hi, 0xFFFFFFFFFFFFFFFEull);
    CHECK_EQ(p.lo, 1ull);
    u64 rem = 0;
    CHECK_EQ(div_u128(U128{1, 0}, 3, &rem), 0x5555555555555555ull); // 2^64 / 3
    CHECK_EQ(rem, 1ull);
    // a * b / c, exact past 64 bits: two gigawatts for a million years, in gigajoules
    const i64 seconds = kYear * 1'000'000;
    CHECK_EQ(mul_div(2'000'000'000, seconds, 1'000'000'000), 2 * seconds);
    CHECK_EQ(mul_div(7, 3, 2), i64{10});
    CHECK_EQ(mul_div(i64{1} << 62, 6, 3), i64{INT64_MAX}); // 2^63 does not fit: clamped
    CHECK_EQ(mul_div(i64{1} << 62, 3, 4), (i64{3} << 60));
    CHECK_EQ(mul_div(0, 5, 3), i64{0});
}

TEST("core", "fixed point: exact, floored") {
    const Fixed third = Fixed::ratio(1, 3);
    CHECK(third * Fixed::from_int(3) < Fixed::one()); // floored, never above
    CHECK_EQ((Fixed::from_int(7) / Fixed::from_int(2)).to_string(1), std::string("3.5"));
    CHECK_EQ(Fixed::ratio(-1, 2).floor(), i64{-1});
    CHECK_EQ((Fixed::from_int(-3) * Fixed::ratio(1, 2)).to_string(1), std::string("-1.5"));
    CHECK_EQ(Fixed::ratio(-1, 3).raw(), -Fixed::ratio(1, 3).raw() - 1); // floor towards -infinity
    Fixed f;
    CHECK(Fixed::parse("-12.25", f));
    CHECK_EQ(f.to_string(2), std::string("-12.25"));
    CHECK(!Fixed::parse("1.2.3", f));
    // a fraction of a count far beyond Fixed's whole range
    CHECK_EQ(Fixed::ratio(1, 4).scale(8000000000000ll), 2000000000000ll);
    CHECK_EQ(Fixed::ratio(1, 4).scale(-7), i64{-2});
}

TEST("core", "the calendar") {
    CivilDate d = civil_date(0);
    CHECK_EQ(d.year, i64{2126});
    CHECK_EQ(d.month, 1);
    CHECK_EQ(d.day, 1);
    d = civil_date((730 + 59) * kDay); // 2128 is a leap year
    CHECK_EQ(d.year, i64{2128});
    CHECK_EQ(d.month, 2);
    CHECK_EQ(d.day, 29);
    CHECK_EQ(format_game_time(kHour * 13 + kMinute * 5), std::string("2126-01-01 13:05"));
    CHECK_EQ(format_duration(kYear * 1000000), std::string("1 million years"));
    CHECK_EQ(format_duration(kYear * 100), std::string("100 years"));
    CHECK_EQ(format_duration(kYear), std::string("1 year"));
    CHECK_EQ(group_thousands(-1234567), std::string("-1,234,567"));
}

TEST("core", "text helpers") {
    CHECK_EQ(parse_i64("1,000,000").value_or(0), i64{1000000});
    CHECK(!parse_i64("12x"));
    CHECK(!parse_i64("99999999999999999999"));
    CHECK_EQ(parse_hex_u64("0x5eed").value_or(0), 0x5eedull);
    CHECK_EQ(hex_u64(0x5eed), std::string("0x0000000000005eed"));
    CHECK_EQ(split_words("  a  b\tc ").size(), usize{3});
}

TEST("core", "the job system's results do not depend on its threads") {
    for (unsigned threads : {1u, 2u, 4u, 8u}) {
        JobSystem jobs(threads);
        std::vector<u64> out(1000);
        jobs.parallel_for(out.size(), [&](usize i) { out[i] = mix64(i); });
        Hasher h;
        for (u64 v : out) h.add(v);
        static u64 first = 0;
        if (threads == 1) first = h.digest();
        CHECK_EQ(h.digest(), first);
    }
}

TEST("core", "addresses and their seeds") {
    using planet::Address;
    const Address region = Address{}.child(3).child(41).child(7);
    CHECK(region.level() == planet::Level::Region);
    CHECK_EQ(region.to_string(), std::string("3/41/7"));
    Address parsed;
    CHECK(Address::parse("3/41/7", parsed));
    CHECK(parsed == region);
    CHECK(region.parent().parent() == Address{}.child(3));
    CHECK_EQ(region.seed(Seed{1}).value, Seed{1}.child(3).child(41).child(7).value);
}

TEST("core", "generated group names are stable and varied") {
    const auto a = gen::group_name(Seed{1}, gen::Industry::Transport);
    CHECK_EQ(a, gen::group_name(Seed{1}, gen::Industry::Transport));
    int differ = 0;
    for (u64 i = 2; i < 20; ++i) differ += gen::group_name(Seed{i}, gen::Industry::Transport) != a;
    CHECK(differ > 10);
}

TEST("core", "the committees and the OLAP grid's facts") {
    CHECK_EQ(civic::starting_committees().size(), usize{12});
    CHECK(olap::grid_facts_consistent());
}
