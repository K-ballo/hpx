//  Copyright (c) 2026 Agustin Berge
//
//  SPDX-License-Identifier: BSL-1.0
//  Distributed under the Boost Software License, Version 1.0. (See accompanying
//  file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

#pragma once

#include <hpx/config.hpp>

namespace hpx::util::detail {

    // the value of a named parameter
    HPX_CXX_EXPORT template <typename Name, typename T>
    struct named_value
    {
        T value;
    };

    // the name of a parameter, 'name = value' creates a named_value
    HPX_CXX_EXPORT template <typename Name>
    struct keyword
    {
        template <typename T>
        constexpr named_value<Name, T> operator=(T value) const noexcept
        {
            return {value};
        }
    };
}    // namespace hpx::util::detail

/// Tags naming the statistics
namespace hpx::util::tag {

    HPX_CXX_EXPORT struct count
    {
    };
    HPX_CXX_EXPORT struct histogram
    {
        struct num_bins_name
        {
        };
        struct min_range_name
        {
        };
        struct max_range_name
        {
        };
        static constexpr hpx::util::detail::keyword<num_bins_name> num_bins{};
        static constexpr hpx::util::detail::keyword<min_range_name> min_range{};
        static constexpr hpx::util::detail::keyword<max_range_name> max_range{};
    };
    HPX_CXX_EXPORT struct max
    {
    };
    HPX_CXX_EXPORT struct mean
    {
    };
    HPX_CXX_EXPORT struct median
    {
    };
    HPX_CXX_EXPORT struct min
    {
    };
    HPX_CXX_EXPORT struct rolling_max
    {
    };
    HPX_CXX_EXPORT struct rolling_mean
    {
    };
    HPX_CXX_EXPORT struct rolling_min
    {
    };
    HPX_CXX_EXPORT struct rolling_variance
    {
    };
    /// Names the parameter of the statistics over a rolling window
    HPX_CXX_EXPORT struct rolling_window
    {
        struct size_name
        {
        };
        static constexpr hpx::util::detail::keyword<size_name> window_size{};
    };
    HPX_CXX_EXPORT struct variance
    {
    };
}    // namespace hpx::util::tag
