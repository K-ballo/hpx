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
#include <initializer_list>
#include <limits>

template <typename Statistic>
auto evaluate(std::initializer_list<double> samples)
{
    hpx::util::accumulator_set<double, Statistic> accum;
    for (double const sample : samples)
    {
        accum(sample);
    }
    return accum.result();
}

void test_no_samples()
{
    namespace tag = hpx::util::tag;

    HPX_TEST_EQ(evaluate<tag::count>({}), std::size_t(0));
    HPX_TEST_EQ(evaluate<tag::max>({}), -(std::numeric_limits<double>::max)());
    HPX_TEST_EQ(evaluate<tag::min>({}), (std::numeric_limits<double>::max)());
    HPX_TEST(std::isnan(evaluate<tag::mean>({})));
    HPX_TEST_EQ(evaluate<tag::variance>({}), 0.0);
}

void test_one_sample()
{
    namespace tag = hpx::util::tag;

    HPX_TEST_EQ(evaluate<tag::count>({-3.}), std::size_t(1));
    HPX_TEST_EQ(evaluate<tag::max>({-3.}), -3.0);
    HPX_TEST_EQ(evaluate<tag::min>({-3.}), -3.0);
    HPX_TEST_EQ(evaluate<tag::mean>({-3.}), -3.0);
    HPX_TEST_EQ(evaluate<tag::variance>({-3.}), 0.0);
}

void test_samples()
{
    namespace tag = hpx::util::tag;

    HPX_TEST_EQ(evaluate<tag::count>({9., 1., 5.}), std::size_t(3));
    HPX_TEST_EQ(evaluate<tag::max>({9., 1., 5.}), 9.0);
    HPX_TEST_EQ(evaluate<tag::min>({9., 1., 5.}), 1.0);
    HPX_TEST_EQ(evaluate<tag::mean>({9., 1., 5.}), 5.0);
    HPX_TEST_LT(
        std::abs(evaluate<tag::variance>({9., 1., 5.}) - 32. / 3), 1e-12);
    HPX_TEST_EQ(evaluate<tag::variance>({7., 7., 7., 7.}), 0.0);
}

void test_integral_samples()
{
    hpx::util::accumulator_set<int, hpx::util::tag::mean> mean;
    mean(1);
    mean(2);
    HPX_TEST_EQ(mean.result(), 1.5);

    hpx::util::accumulator_set<unsigned, hpx::util::tag::max> max;
    HPX_TEST_EQ(max.result(), 0u);
}

int main()
{
    test_no_samples();
    test_one_sample();
    test_samples();
    test_integral_samples();

    return hpx::util::report_errors();
}
