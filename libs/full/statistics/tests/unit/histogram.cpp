//  Copyright (c) 2026 Agustin Berge
//
//  SPDX-License-Identifier: BSL-1.0
//  Distributed under the Boost Software License, Version 1.0. (See accompanying
//  file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

#include <hpx/config.hpp>
#include <hpx/modules/statistics.hpp>
#include <hpx/modules/testing.hpp>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

template <typename Accumulator>
std::vector<std::pair<double, double>> bins(Accumulator const& acc)
{
    std::vector<std::pair<double, double>> result;
    for (auto const& item : hpx::util::histogram(acc))
    {
        result.emplace_back(item.first, item.second);
    }
    return result;
}

void test_histogram(std::vector<std::pair<double, double>> const& actual,
    std::vector<std::pair<double, double>> const& expected)
{
    HPX_TEST_EQ(actual.size(), expected.size());
    for (std::size_t i = 0; i != actual.size() && i != expected.size(); ++i)
    {
        HPX_TEST_EQ(actual[i].first, expected[i].first);
        HPX_TEST_EQ(actual[i].second, expected[i].second);
    }
}

void test_floating_point_samples()
{
    using accumulator_type =
        hpx::util::accumulator_set<double, hpx::util::tag::histogram>;

    // as used by the parcel coalescing plugin: all parameters are doubles
    accumulator_type acc(hpx::util::tag::histogram::num_bins = 4.0,
        hpx::util::tag::histogram::min_range = 0.0,
        hpx::util::tag::histogram::max_range = 100.0);

    // without any samples all frequencies are not-a-number
    for (auto const& bin : bins(acc))
    {
        HPX_TEST(std::isnan(bin.second));
    }

    for (double value : {-1.0, 0.0, 24.0, 25.0, 50.0, 99.0, 100.0, 1000.0})
    {
        acc(value);
    }

    // underflow bin, four bins, overflow bin
    test_histogram(bins(acc),
        {{-25.0, 0.125}, {0.0, 0.25}, {25.0, 0.125}, {50.0, 0.125},
            {75.0, 0.125}, {100.0, 0.25}});

    // reading again, after adding another sample
    acc(30.0);
    test_histogram(bins(acc),
        {{-25.0, 1. / 9}, {0.0, 2. / 9}, {25.0, 2. / 9}, {50.0, 1. / 9},
            {75.0, 1. / 9}, {100.0, 2. / 9}});
}

void test_integral_samples()
{
    using accumulator_type =
        hpx::util::accumulator_set<std::uint64_t, hpx::util::tag::histogram>;

    // the arguments may be passed in any order, and the size of a bin does
    // not have to be integral
    accumulator_type acc(
        hpx::util::tag::histogram::max_range = std::uint64_t(30),
        hpx::util::tag::histogram::num_bins = 4,
        hpx::util::tag::histogram::min_range = std::uint64_t(20));

    for (std::uint64_t value : {19, 20, 22, 23, 29, 30})
    {
        acc(value);
    }

    test_histogram(bins(acc),
        {{17.5, 1. / 6}, {20.0, 2. / 6}, {22.5, 1. / 6}, {25.0, 0.0},
            {27.5, 1. / 6}, {30.0, 1. / 6}});
}

void test_parameter_names()
{
    hpx::util::accumulator_set<double, hpx::util::tag::histogram> acc(
        hpx::util::histogram_min_range = 0.0,
        hpx::util::histogram_max_range = 2.0,
        hpx::util::histogram_num_bins = 2);
    acc(1.5);

    test_histogram(
        bins(acc), {{-1.0, 0.0}, {0.0, 0.0}, {1.0, 1.0}, {2.0, 0.0}});
}

int main()
{
    test_floating_point_samples();
    test_integral_samples();
    test_parameter_names();

    return hpx::util::report_errors();
}
