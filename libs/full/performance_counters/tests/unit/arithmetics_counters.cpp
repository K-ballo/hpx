//  Copyright (c) 2026 Agustin Berge
//
//  SPDX-License-Identifier: BSL-1.0
//  Distributed under the Boost Software License, Version 1.0. (See accompanying
//  file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

// Verifies the values reported by the /arithmetics counters for known values of
// their base counters.

#include <hpx/config.hpp>
#if !defined(HPX_COMPUTE_DEVICE_CODE)
#include <hpx/hpx_main.hpp>
#include <hpx/include/performance_counters.hpp>
#include <hpx/include/runtime.hpp>
#include <hpx/modules/testing.hpp>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

std::int64_t evaluate(
    std::string const& statistic, std::vector<std::int64_t> const& values)
{
    using hpx::performance_counters::performance_counter;

    static int count = 0;
    std::string names;
    for (std::int64_t const value : values)
    {
        std::string const base = "/test" + std::to_string(count++) + "/value";
        hpx::performance_counters::install_counter_type(
            base, [value](bool) { return value; }, "returns a test value");

        if (!names.empty())
            names += ",";
        names += base;
    }

    performance_counter counter("/arithmetics/" + statistic + "@" + names);
    return counter.get_counter_value(hpx::launch::sync).value_;
}

struct test_case
{
    char const* statistic;
    std::size_t values;
    std::int64_t expected;
};

int main()
{
    std::vector<std::vector<std::int64_t>> const inputs = {{3000000},
        {5000000, 1000000}, {9000000, 1000000, 5000000},
        {2000000, 4000000, 4000000, 4000000, 5000000},
        {-7000000, -3000000, -12000000},
        {7000000, -3000000, 12000000, 0, 5000000, 5000000, -8000000, 20000000,
            1000000, 1000000, 9000000, -2000000}};

    test_case const cases[] = {
        // clang-format off
        {"mean", 0, 3000000},
        {"mean", 1, 3000000},
        {"mean", 2, 5000000},
        {"mean", 3, 3800000},
        {"mean", 4, -7333333},
        {"mean", 5, 3916666},
        {"variance", 0, 0},
        {"variance", 1, 4000000000000},
        {"variance", 2, 10666666666666},
        {"variance", 3, 959999999999},
        {"variance", 4, 13555555555555},
        {"variance", 5, 51576388888888},
        {"median", 0, 0},
        {"median", 1, 0},
        {"median", 2, 5000000},
        {"median", 3, 4000000},
        {"median", 4, -12000000},
        {"median", 5, 5000000},
        {"min", 0, 3000000},
        {"min", 1, 1000000},
        {"min", 2, 1000000},
        {"min", 3, 2000000},
        {"min", 4, -12000000},
        {"min", 5, -8000000},
        {"max", 0, 3000000},
        {"max", 1, 5000000},
        {"max", 2, 9000000},
        {"max", 3, 5000000},
        {"max", 4, -3000000},
        {"max", 5, 20000000},
        {"count", 0, 1},
        {"count", 1, 2},
        {"count", 2, 3},
        {"count", 3, 5},
        {"count", 4, 3},
        {"count", 5, 12},
        // clang-format on
    };

    for (test_case const& t : cases)
    {
        HPX_TEST_EQ_MSG(evaluate(t.statistic, inputs[t.values]), t.expected,
            std::string(t.statistic) + " of input " + std::to_string(t.values));
    }

    return hpx::util::report_errors();
}
#endif
