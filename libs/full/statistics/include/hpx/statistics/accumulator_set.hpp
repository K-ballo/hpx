//  Copyright (c) 2026 Agustin Berge
//
//  SPDX-License-Identifier: BSL-1.0
//  Distributed under the Boost Software License, Version 1.0. (See accompanying
//  file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

#pragma once

#include <hpx/config.hpp>
#include <hpx/statistics/tags.hpp>

#include <cstddef>
#if defined(HPX_HAVE_TEXTUAL_STD_INCLUDES)
#include <limits>
#include <type_traits>
#endif

namespace hpx::util {

    /// Computes a statistic over a sequence of samples. Specialized for the
    /// statistics named by the tags in \a hpx::util::tag. Each sample is added
    /// by invoking the object, \a result() returns the current value.
    HPX_CXX_EXPORT template <typename Sample, typename Statistic>
    class accumulator_set;

    namespace detail {

        // the type of a quotient of samples
        template <typename Sample>
        using quotient_t =
            std::conditional_t<std::is_integral_v<Sample>, double, Sample>;
    }    // namespace detail

    /// The number of samples
    HPX_CXX_EXPORT template <typename Sample>
    class accumulator_set<Sample, tag::count>
    {
    public:
        constexpr void operator()(Sample) noexcept
        {
            ++count_;
        }

        [[nodiscard]] constexpr std::size_t result() const noexcept
        {
            return count_;
        }

    private:
        std::size_t count_ = 0;
    };

    /// The largest sample, the lowest value of \a Sample if there is none
    HPX_CXX_EXPORT template <typename Sample>
    class accumulator_set<Sample, tag::max>
    {
    public:
        constexpr void operator()(Sample value) noexcept
        {
            if (value > max_)
                max_ = value;
        }

        [[nodiscard]] constexpr Sample result() const noexcept
        {
            return max_;
        }

    private:
        Sample max_ = (std::numeric_limits<Sample>::lowest)();
    };

    /// The smallest sample, the largest value of \a Sample if there is none
    HPX_CXX_EXPORT template <typename Sample>
    class accumulator_set<Sample, tag::min>
    {
    public:
        constexpr void operator()(Sample value) noexcept
        {
            if (value < min_)
                min_ = value;
        }

        [[nodiscard]] constexpr Sample result() const noexcept
        {
            return min_;
        }

    private:
        Sample min_ = (std::numeric_limits<Sample>::max)();
    };

    /// The arithmetic mean, not-a-number if there is no sample
    HPX_CXX_EXPORT template <typename Sample>
    class accumulator_set<Sample, tag::mean>
    {
        using result_type = detail::quotient_t<Sample>;

    public:
        constexpr void operator()(Sample value) noexcept
        {
            sum_ += value;
            ++count_;
        }

        [[nodiscard]] result_type result() const noexcept
        {
            return static_cast<result_type>(sum_) /
                static_cast<result_type>(count_);
        }

    private:
        Sample sum_ = Sample();
        std::size_t count_ = 0;
    };

    /// The (biased) variance, computed iteratively; zero for less than two
    /// samples
    HPX_CXX_EXPORT template <typename Sample>
    class accumulator_set<Sample, tag::variance>
    {
        using result_type = detail::quotient_t<Sample>;

    public:
        constexpr void operator()(Sample value) noexcept
        {
            ++count_;

            auto const count = static_cast<result_type>(count_);
            auto const previous = static_cast<result_type>(count_ - 1);

            mean_ =
                (mean_ * previous + static_cast<result_type>(value)) / count;
            if (count_ > 1)
            {
                result_type const diff =
                    static_cast<result_type>(value) - mean_;
                variance_ =
                    variance_ * previous / count + diff * diff / previous;
            }
        }

        [[nodiscard]] constexpr result_type result() const noexcept
        {
            return variance_;
        }

    private:
        result_type mean_ = result_type();
        result_type variance_ = result_type();
        std::size_t count_ = 0;
    };
}    // namespace hpx::util
