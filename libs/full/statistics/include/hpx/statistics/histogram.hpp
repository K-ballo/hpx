//  Copyright (c) 2016-2026 Hartmut Kaiser
//
//  SPDX-License-Identifier: BSL-1.0
//  Distributed under the Boost Software License, Version 1.0. (See accompanying
//  file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

#pragma once

#include <hpx/config.hpp>
#include <hpx/modules/iterator_support.hpp>
#include <hpx/statistics/accumulator_set.hpp>
#include <hpx/statistics/tags.hpp>

#include <cstddef>
#if defined(HPX_HAVE_TEXTUAL_STD_INCLUDES)
#include <algorithm>
#include <limits>
#include <utility>
#include <vector>
#endif

namespace hpx::util {

    /// The names of the parameters of the histogram
    HPX_CXX_EXPORT inline constexpr auto const& histogram_num_bins =
        tag::histogram::num_bins;
    HPX_CXX_EXPORT inline constexpr auto const& histogram_min_range =
        tag::histogram::min_range;
    HPX_CXX_EXPORT inline constexpr auto const& histogram_max_range =
        tag::histogram::max_range;

    namespace detail {

        // gives access to any of the named arguments by their names
        template <typename... Args>
        struct named_arguments : Args...
        {
        };

        template <typename Name, typename T>
        constexpr T argument(named_value<Name, T> const& arg) noexcept
        {
            return arg.value;
        }
    }    // namespace detail

    /// The distribution of the samples over num_bins bins of the same size
    /// covering [min_range, max_range), plus a bin each for the samples below
    /// and above that range. For each bin \a result() returns its lower bound
    /// and the fraction of all samples it holds (not-a-number if there are no
    /// samples). Constructed with the three named arguments, in any order:
    ///
    /// \code
    ///     accumulator_set<double, tag::histogram> hist(
    ///         tag::histogram::num_bins = 20,
    ///         tag::histogram::min_range = 0.0,
    ///         tag::histogram::max_range = 100.0);
    /// \endcode
    HPX_CXX_EXPORT template <typename Sample>
    class accumulator_set<Sample, tag::histogram>
    {
        using float_type = detail::quotient_t<Sample>;
        using histogram_type = std::vector<std::pair<float_type, float_type>>;

    public:
        using result_type =
            util::iterator_range<typename histogram_type::iterator>;

        template <typename A1, typename A2, typename A3>
        accumulator_set(A1 a1, A2 a2, A3 a3)
        {
            detail::named_arguments<A1, A2, A3> const args{a1, a2, a3};

            auto const num_bins =
                detail::argument<tag::histogram::num_bins_name>(args);
            auto const min_range =
                detail::argument<tag::histogram::min_range_name>(args);
            auto const max_range =
                detail::argument<tag::histogram::max_range_name>(args);

            num_bins_ = static_cast<std::size_t>(num_bins);
            auto const size = static_cast<std::size_t>(num_bins + 2);

            float_type const bin_size =
                static_cast<float_type>(max_range - min_range) /
                static_cast<float_type>(num_bins);

            samples_in_bin_.resize(size);
            histogram_.resize(size);
            bin_positions_.resize(size);
            for (std::size_t i = 0; i != size; ++i)
            {
                bin_positions_[i] = static_cast<float_type>(min_range) +
                    (static_cast<float_type>(i) - 1) * bin_size;
            }
        }

        void operator()(Sample sample)
        {
            auto const value = static_cast<float_type>(sample);
            ++count_;

            if (value < bin_positions_[1])
            {
                ++samples_in_bin_.front();
            }
            else if (value >= bin_positions_[num_bins_ + 1])
            {
                ++samples_in_bin_[num_bins_ + 1];
            }
            else
            {
                auto const it = std::upper_bound(
                    bin_positions_.begin(), bin_positions_.end(), value);
                ++samples_in_bin_[static_cast<std::size_t>(
                                      it - bin_positions_.begin()) -
                    1];
            }
        }

        /// The returned range refers to data owned by this object, it stays
        /// valid until the next call of this function.
        [[nodiscard]] result_type result() const
        {
            for (std::size_t i = 0; i != histogram_.size(); ++i)
            {
                histogram_[i] = std::make_pair(bin_positions_[i],
                    count_ == 0 ?
                        std::numeric_limits<float_type>::quiet_NaN() :
                        samples_in_bin_[i] / static_cast<float_type>(count_));
            }
            return util::iterator_range(histogram_);
        }

    private:
        std::size_t num_bins_ = 0;
        std::size_t count_ = 0;
        std::vector<float_type> samples_in_bin_;
        std::vector<float_type> bin_positions_;    // lower bounds of the bins
        mutable histogram_type histogram_;
    };

    /// The bins of a histogram, see \a accumulator_set
    HPX_CXX_EXPORT template <typename Sample>
    [[nodiscard]] auto histogram(
        accumulator_set<Sample, tag::histogram> const& accum)
    {
        return accum.result();
    }
}    // namespace hpx::util
