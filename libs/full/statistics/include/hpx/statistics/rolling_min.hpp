//  Copyright (c) 2017-2026 Hartmut Kaiser
//
//  SPDX-License-Identifier: BSL-1.0
//  Distributed under the Boost Software License, Version 1.0. (See accompanying
//  file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

#pragma once

#include <hpx/config.hpp>
#include <hpx/statistics/accumulator_set.hpp>
#include <hpx/statistics/tags.hpp>

#include <cstddef>
#if defined(HPX_HAVE_TEXTUAL_STD_INCLUDES)
#include <limits>
#endif

namespace hpx::util {

    /// The smallest of the last samples, the largest value of \a Sample if there is
    /// none. Constructed with \a tag::rolling_window::window_size = size.
    HPX_CXX_EXPORT template <typename Sample>
    class accumulator_set<Sample, tag::rolling_min>
    {
    public:
        template <typename T>
        explicit accumulator_set(detail::window_size<T> size) noexcept
          : window_(static_cast<std::size_t>(size.value))
        {
        }

        void operator()(Sample value)
        {
            window_.push(value);
        }

        [[nodiscard]] Sample result() const noexcept
        {
            Sample value = (std::numeric_limits<Sample>::max)();
            window_.for_each([&](Sample sample) {
                if (sample < value)
                    value = sample;
            });
            return value;
        }

    private:
        detail::sample_window<Sample> window_;
    };

    /// The smallest of the last samples
    HPX_CXX_EXPORT template <typename Sample>
    [[nodiscard]] Sample rolling_min(
        accumulator_set<Sample, tag::rolling_min> const& accum) noexcept
    {
        return accum.result();
    }
}    // namespace hpx::util
