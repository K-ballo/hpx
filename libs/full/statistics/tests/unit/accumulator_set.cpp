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

void test_rolling_window()
{
    namespace tag = hpx::util::tag;

    hpx::util::accumulator_set<double, tag::rolling_mean> mean(
        tag::rolling_window::window_size = 3);
    hpx::util::accumulator_set<double, tag::rolling_variance> variance(
        tag::rolling_window::window_size = 3);

    HPX_TEST_EQ(mean.result(), 0.0);
    HPX_TEST_EQ(variance.result(), 0.0);

    double const samples[] = {5., 7., 3., 9., 9., 9., -3., 0.};
    double const means[] = {5., 6., 5., 19. / 3, 7., 9., 5., 2.};
    double const variances[] = {0., 2., 4., 28. / 3, 12., 0., 48., 39.};

    for (std::size_t i = 0; i != std::size(samples); ++i)
    {
        mean(samples[i]);
        variance(samples[i]);

        HPX_TEST_LT(std::abs(mean.result() - means[i]), 1e-12);
        HPX_TEST_LT(std::abs(variance.result() - variances[i]), 1e-12);
    }
}

void test_empty_rolling_window()
{
    namespace tag = hpx::util::tag;

    hpx::util::accumulator_set<double, tag::rolling_mean> mean(
        tag::rolling_window::window_size = 0);
    hpx::util::accumulator_set<double, tag::rolling_variance> variance(
        tag::rolling_window::window_size = 0);

    mean(1.);
    mean(2.);
    variance(1.);
    variance(2.);

    HPX_TEST_EQ(mean.result(), 0.0);
    HPX_TEST_EQ(variance.result(), 0.0);
}

void test_median()
{
    namespace tag = hpx::util::tag;

    // up to two samples there is no estimate yet, then it is the third sample
    // until the five markers are initialized
    HPX_TEST_EQ(evaluate<tag::median>({}), 0.0);
    HPX_TEST_EQ(evaluate<tag::median>({9.}), 0.0);
    HPX_TEST_EQ(evaluate<tag::median>({9., 1.}), 0.0);
    HPX_TEST_EQ(evaluate<tag::median>({9., 1., 5.}), 5.0);
    HPX_TEST_EQ(evaluate<tag::median>({9., 1., 7., 2.}), 7.0);
    HPX_TEST_EQ(evaluate<tag::median>({9., 1., 7., 2., 3.}), 3.0);

    // the example of the paper describing the algorithm
    HPX_TEST_LT(
        std::abs(evaluate<tag::median>({0.02, 0.15, 0.74, 3.39, 0.83, 22.37,
                     10.15, 15.43, 38.62, 15.92, 34.60, 10.28, 1.47, 0.40, 0.05,
                     11.39, 0.27, 0.42, 0.09, 11.37}) -
            4.44063),
        1e-5);
}

int main()
{
    test_no_samples();
    test_one_sample();
    test_samples();
    test_integral_samples();
    test_rolling_window();
    test_empty_rolling_window();
    test_median();

    return hpx::util::report_errors();
}
