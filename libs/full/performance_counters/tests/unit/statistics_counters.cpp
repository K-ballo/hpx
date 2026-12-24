//  Copyright (c) 2026 Agustin Berge
//
//  SPDX-License-Identifier: BSL-1.0
//  Distributed under the Boost Software License, Version 1.0. (See accompanying
//  file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

// Verifies the values reported by the /statistics counters for known sequences
// of values of their base counter.

#include <hpx/config.hpp>
#if !defined(HPX_COMPUTE_DEVICE_CODE)
#include <hpx/hpx_main.hpp>
#include <hpx/include/performance_counters.hpp>
#include <hpx/include/runtime.hpp>
#include <hpx/modules/synchronization.hpp>
#include <hpx/modules/testing.hpp>

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

// A base counter handing out the given values. The call following the last
// value blocks until release() is called, so that a statistics counter reading
// from it has seen exactly these values.
struct sequence
{
    explicit sequence(std::vector<std::int64_t> v)
      : values(std::move(v))
    {
    }

    std::int64_t next()
    {
        std::size_t const i = calls++;
        if (i < values.size())
            return values[i];

        if (i == values.size())
            exhausted.count_down(1);
        released.wait();
        return values.back();
    }

    std::vector<std::int64_t> const values;
    std::atomic<std::size_t> calls{0};
    hpx::latch exhausted{1};
    hpx::latch released{1};
};

// the value read, the value read while resetting, and the value read after
using results = std::array<std::int64_t, 3>;

results evaluate(std::string const& statistic, std::string const& parameters,
    std::vector<std::int64_t> const& values)
{
    using hpx::performance_counters::performance_counter;

    static int count = 0;
    std::string const base = "/test" + std::to_string(count++) + "/value";

    auto seq = std::make_shared<sequence>(values);
    hpx::performance_counters::install_counter_type(
        base, [seq](bool) { return seq->next(); }, "returns a test value");

    performance_counter counter(
        "/statistics{" + base + "}/" + statistic + "@" + parameters);
    counter.get_id();    // the counter starts sampling once it is created

    seq->exhausted.wait();

    results r{};
    r[0] = counter.get_counter_value(hpx::launch::sync, false).value_;
    r[1] = counter.get_counter_value(hpx::launch::sync, true).value_;
    r[2] = counter.get_counter_value(hpx::launch::sync, false).value_;

    seq->released.count_down(1);
    counter.stop(hpx::launch::sync);
    return r;
}

struct test_case
{
    char const* statistic;
    char const* parameters;
    std::size_t sequence;
    results expected;
};

int main()
{
    std::vector<std::vector<std::int64_t>> const sequences = {{3000000},
        {5000000, 1000000}, {9000000, 1000000, 5000000},
        {2000000, 4000000, 4000000, 4000000, 5000000},
        {7000000, -3000000, 12000000, 0, 5000000, 5000000, -8000000, 20000000,
            1000000, 1000000, 9000000, -2000000},
        {61000000, 82000000, 23000000, 4000000, 45000000, 96000000, 17000000,
            58000000, 39000000, 70000000, 11000000, 92000000, 33000000,
            54000000, 75000000, 26000000, 87000000, 8000000, 49000000, 64000000,
            1000000, 99000000, 42000000, 13000000}};

    test_case const cases[] = {
        // clang-format off
        {"average", "1", 0, {{3000000, 3000000, 3000000}}},
        {"average", "1", 1, {{3000000, 3000000, 3000000}}},
        {"average", "1", 2, {{5000000, 5000000, 5000000}}},
        {"average", "1", 3, {{3800000, 3800000, 3800000}}},
        {"average", "1", 4, {{3916666, 3916666, 3916666}}},
        {"average", "1", 5, {{47875000, 47875000, 47875000}}},
        {"stddev", "1", 0, {{0, 0, 0}}},
        {"stddev", "1", 1, {{2000000, 2000000, 0}}},
        {"stddev", "1", 2, {{3265986, 3265986, 0}}},
        {"stddev", "1", 3, {{979795, 979795, 0}}},
        {"stddev", "1", 4, {{7181670, 7181670, 0}}},
        {"stddev", "1", 5, {{30312693, 30312693, 0}}},
        {"median", "1", 0, {{0, 0, 0}}},
        {"median", "1", 1, {{0, 0, 0}}},
        {"median", "1", 2, {{5000000, 5000000, 0}}},
        {"median", "1", 3, {{4000000, 4000000, 0}}},
        {"median", "1", 4, {{5000000, 5000000, 0}}},
        {"median", "1", 5, {{46517592, 46517592, 0}}},
        {"max", "1", 0, {{3000000, 3000000, 3000000}}},
        {"max", "1", 1, {{5000000, 5000000, 5000000}}},
        {"max", "1", 2, {{9000000, 9000000, 9000000}}},
        {"max", "1", 3, {{5000000, 5000000, 5000000}}},
        {"max", "1", 4, {{20000000, 20000000, 20000000}}},
        {"max", "1", 5, {{99000000, 99000000, 99000000}}},
        {"min", "1", 0, {{3000000, 3000000, 3000000}}},
        {"min", "1", 1, {{1000000, 1000000, 1000000}}},
        {"min", "1", 2, {{1000000, 1000000, 1000000}}},
        {"min", "1", 3, {{2000000, 2000000, 2000000}}},
        {"min", "1", 4, {{-8000000, -8000000, -8000000}}},
        {"min", "1", 5, {{1000000, 1000000, 1000000}}},
        {"rolling_average", "1,1", 0, {{3000000, 3000000, 3000000}}},
        {"rolling_average", "1,1", 1, {{1000000, 1000000, 1000000}}},
        {"rolling_average", "1,1", 2, {{5000000, 5000000, 5000000}}},
        {"rolling_average", "1,1", 3, {{5000000, 5000000, 5000000}}},
        {"rolling_average", "1,1", 4, {{-2000000, -2000000, -2000000}}},
        {"rolling_average", "1,1", 5, {{13000000, 13000000, 13000000}}},
        {"rolling_average", "1,4", 0, {{3000000, 3000000, 3000000}}},
        {"rolling_average", "1,4", 1, {{3000000, 3000000, 3000000}}},
        {"rolling_average", "1,4", 2, {{5000000, 5000000, 5000000}}},
        {"rolling_average", "1,4", 3, {{4250000, 4250000, 4250000}}},
        {"rolling_average", "1,4", 4, {{2250000, 2250000, 2250000}}},
        {"rolling_average", "1,4", 5, {{38750000, 38750000, 38750000}}},
        {"rolling_average", "1,100", 0, {{3000000, 3000000, 3000000}}},
        {"rolling_average", "1,100", 1, {{3000000, 3000000, 3000000}}},
        {"rolling_average", "1,100", 2, {{5000000, 5000000, 5000000}}},
        {"rolling_average", "1,100", 3, {{3800000, 3800000, 3800000}}},
        {"rolling_average", "1,100", 4, {{3916666, 3916666, 3916666}}},
        {"rolling_average", "1,100", 5, {{47875000, 47875000, 47875000}}},
        {"rolling_stddev", "1,1", 0, {{0, 0, 0}}},
        {"rolling_stddev", "1,1", 1, {{0, 0, 0}}},
        {"rolling_stddev", "1,1", 2, {{0, 0, 0}}},
        {"rolling_stddev", "1,1", 3, {{0, 0, 0}}},
        {"rolling_stddev", "1,1", 4, {{0, 0, 0}}},
        {"rolling_stddev", "1,1", 5, {{0, 0, 0}}},
        {"rolling_stddev", "1,4", 0, {{0, 0, 0}}},
        {"rolling_stddev", "1,4", 1, {{2828427, 2828427, 0}}},
        {"rolling_stddev", "1,4", 2, {{4000000, 4000000, 0}}},
        {"rolling_stddev", "1,4", 3, {{500000, 500000, 0}}},
        {"rolling_stddev", "1,4", 4, {{4716990, 4716990, 0}}},
        {"rolling_stddev", "1,4", 5, {{43698779, 43698779, 0}}},
        {"rolling_stddev", "1,100", 0, {{0, 0, 0}}},
        {"rolling_stddev", "1,100", 1, {{2828427, 2828427, 0}}},
        {"rolling_stddev", "1,100", 2, {{4000000, 4000000, 0}}},
        {"rolling_stddev", "1,100", 3, {{1095445, 1095445, 0}}},
        {"rolling_stddev", "1,100", 4, {{7501010, 7501010, 0}}},
        {"rolling_stddev", "1,100", 5, {{30964653, 30964653, 0}}},
        {"rolling_min", "1,1", 0, {{3000000, 3000000, 3000000}}},
        {"rolling_min", "1,1", 1, {{1000000, 1000000, 1000000}}},
        {"rolling_min", "1,1", 2, {{5000000, 5000000, 5000000}}},
        {"rolling_min", "1,1", 3, {{5000000, 5000000, 5000000}}},
        {"rolling_min", "1,1", 4, {{-2000000, -2000000, -2000000}}},
        {"rolling_min", "1,1", 5, {{13000000, 13000000, 13000000}}},
        {"rolling_min", "1,4", 0, {{3000000, 3000000, 3000000}}},
        {"rolling_min", "1,4", 1, {{1000000, 1000000, 1000000}}},
        {"rolling_min", "1,4", 2, {{1000000, 1000000, 1000000}}},
        {"rolling_min", "1,4", 3, {{4000000, 4000000, 4000000}}},
        {"rolling_min", "1,4", 4, {{-2000000, -2000000, -2000000}}},
        {"rolling_min", "1,4", 5, {{1000000, 1000000, 1000000}}},
        {"rolling_min", "1,100", 0, {{3000000, 3000000, 3000000}}},
        {"rolling_min", "1,100", 1, {{1000000, 1000000, 1000000}}},
        {"rolling_min", "1,100", 2, {{1000000, 1000000, 1000000}}},
        {"rolling_min", "1,100", 3, {{2000000, 2000000, 2000000}}},
        {"rolling_min", "1,100", 4, {{-8000000, -8000000, -8000000}}},
        {"rolling_min", "1,100", 5, {{1000000, 1000000, 1000000}}},
        {"rolling_max", "1,1", 0, {{3000000, 3000000, 3000000}}},
        {"rolling_max", "1,1", 1, {{1000000, 1000000, 1000000}}},
        {"rolling_max", "1,1", 2, {{5000000, 5000000, 5000000}}},
        {"rolling_max", "1,1", 3, {{5000000, 5000000, 5000000}}},
        {"rolling_max", "1,1", 4, {{-2000000, -2000000, -2000000}}},
        {"rolling_max", "1,1", 5, {{13000000, 13000000, 13000000}}},
        {"rolling_max", "1,4", 0, {{3000000, 3000000, 3000000}}},
        {"rolling_max", "1,4", 1, {{5000000, 5000000, 5000000}}},
        {"rolling_max", "1,4", 2, {{9000000, 9000000, 9000000}}},
        {"rolling_max", "1,4", 3, {{5000000, 5000000, 5000000}}},
        {"rolling_max", "1,4", 4, {{9000000, 9000000, 9000000}}},
        {"rolling_max", "1,4", 5, {{99000000, 99000000, 99000000}}},
        {"rolling_max", "1,100", 0, {{3000000, 3000000, 3000000}}},
        {"rolling_max", "1,100", 1, {{5000000, 5000000, 5000000}}},
        {"rolling_max", "1,100", 2, {{9000000, 9000000, 9000000}}},
        {"rolling_max", "1,100", 3, {{5000000, 5000000, 5000000}}},
        {"rolling_max", "1,100", 4, {{20000000, 20000000, 20000000}}},
        {"rolling_max", "1,100", 5, {{99000000, 99000000, 99000000}}},
        // clang-format on
    };

    for (test_case const& t : cases)
    {
        results const r =
            evaluate(t.statistic, t.parameters, sequences[t.sequence]);
        for (std::size_t i = 0; i != r.size(); ++i)
        {
            HPX_TEST_EQ_MSG(r[i], t.expected[i],
                std::string(t.statistic) + "@" + t.parameters + ", sequence " +
                    std::to_string(t.sequence) + ", read " + std::to_string(i));
        }
    }

    return hpx::util::report_errors();
}
#endif
