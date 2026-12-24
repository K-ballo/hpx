//  Copyright (c) 2026 Agustin Berge
//
//  SPDX-License-Identifier: BSL-1.0
//  Distributed under the Boost Software License, Version 1.0. (See accompanying
//  file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

#pragma once

#include <hpx/config.hpp>

/// Tags naming the statistics
namespace hpx::util::tag {

    HPX_CXX_EXPORT struct count
    {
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
    HPX_CXX_EXPORT struct rolling_mean
    {
    };
    HPX_CXX_EXPORT struct rolling_variance
    {
    };
    HPX_CXX_EXPORT struct variance
    {
    };
}    // namespace hpx::util::tag
