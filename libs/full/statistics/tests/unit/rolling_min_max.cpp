//  Copyright (c) 2026 Agustin Berge
//
//  SPDX-License-Identifier: BSL-1.0
//  Distributed under the Boost Software License, Version 1.0. (See accompanying
//  file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

#include <hpx/config.hpp>
#include <hpx/modules/testing.hpp>

#include <boost/accumulators/accumulators.hpp>
#include <boost/accumulators/statistics/rolling_mean.hpp>
#include <boost/accumulators/statistics/stats.hpp>

#include <hpx/modules/statistics.hpp>

#include <cstddef>
#include <limits>

template <typename Statistic>
using accumulator_type = boost::accumulators::accumulator_set<double,
    boost::accumulators::stats<Statistic>>;

template <typename Statistic>
accumulator_type<Statistic> make_accumulator(std::size_t window_size)
{
    return accumulator_type<Statistic>(
        boost::accumulators::tag::rolling_window::window_size = window_size);
}

int main()
{
    auto minimum = make_accumulator<hpx::util::tag::rolling_min>(3);
    auto maximum = make_accumulator<hpx::util::tag::rolling_max>(3);

    // empty accumulators
    HPX_TEST_EQ(
        hpx::util::rolling_min(minimum), (std::numeric_limits<double>::max)());
    HPX_TEST_EQ(
        hpx::util::rolling_max(maximum), -(std::numeric_limits<double>::max)());

    double const samples[] = {5., 7., 3., 9., 8., 6., -2., -2., 1., 4., 4.};
    double const minima[] = {5., 5., 3., 3., 3., 6., -2., -2., -2., -2., 1.};
    double const maxima[] = {5., 7., 7., 9., 9., 9., 8., 6., 1., 4., 4.};

    for (std::size_t i = 0; i != std::size(samples); ++i)
    {
        minimum(samples[i]);
        maximum(samples[i]);

        HPX_TEST_EQ(hpx::util::rolling_min(minimum), minima[i]);
        HPX_TEST_EQ(hpx::util::rolling_max(maximum), maxima[i]);

        // reading does not change the value
        HPX_TEST_EQ(hpx::util::rolling_min(minimum), minima[i]);
        HPX_TEST_EQ(hpx::util::rolling_max(maximum), maxima[i]);
    }

    return hpx::util::report_errors();
}
