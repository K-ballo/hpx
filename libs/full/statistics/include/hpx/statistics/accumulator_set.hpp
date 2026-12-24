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
#include <algorithm>
#include <array>
#include <limits>
#include <optional>
#include <type_traits>
#include <vector>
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

        // the last (at most) size samples
        template <typename Sample>
        class sample_window
        {
        public:
            explicit sample_window(std::size_t size) noexcept
              : size_(size)
            {
            }

            // add a sample, returns the one which dropped out of the window
            std::optional<Sample> push(Sample value)
            {
                if (size_ == 0)
                    return value;

                if (samples_.size() < size_)
                {
                    samples_.push_back(value);
                    return std::nullopt;
                }

                Sample const dropped = samples_[oldest_];
                samples_[oldest_] = value;
                oldest_ = (oldest_ + 1) % size_;
                return dropped;
            }

            [[nodiscard]] std::size_t size() const noexcept
            {
                return samples_.size();
            }

            // call f for each sample, the oldest one first
            template <typename F>
            void for_each(F&& f) const
            {
                for (std::size_t i = oldest_; i != samples_.size(); ++i)
                    f(samples_[i]);
                for (std::size_t i = 0; i != oldest_; ++i)
                    f(samples_[i]);
            }

        private:
            std::vector<Sample> samples_;
            std::size_t size_;
            std::size_t oldest_ = 0;
        };

        template <typename T>
        using window_size = named_value<tag::rolling_window::size_name, T>;

        // the mean of the samples in a window, updated iteratively
        template <typename Sample>
        class rolling_mean
        {
        public:
            using result_type = quotient_t<Sample>;

            explicit rolling_mean(std::size_t size) noexcept
              : window_(size)
            {
            }

            // add a sample, returns the one which dropped out of the window
            std::optional<Sample> add(Sample value)
            {
                std::optional<Sample> const dropped = window_.push(value);

                // while the window fills up the new sample is compared to the
                // previous mean, later to the sample it replaces
                auto const added = static_cast<result_type>(value);
                result_type const removed =
                    dropped ? static_cast<result_type>(*dropped) : mean_;

                if (removed > added)
                {
                    mean_ -= (removed - added) /
                        static_cast<result_type>(window_.size());
                }
                else if (removed < added)
                {
                    mean_ += (added - removed) /
                        static_cast<result_type>(window_.size());
                }
                return dropped;
            }

            [[nodiscard]] result_type result() const noexcept
            {
                return mean_;
            }

            [[nodiscard]] std::size_t count() const noexcept
            {
                return window_.size();
            }

        private:
            sample_window<Sample> window_;
            result_type mean_ = result_type();
        };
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
            if (count_ == 0)
                return std::numeric_limits<result_type>::quiet_NaN();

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

    /// An estimate of the median, using the P^2 algorithm of R. Jain and
    /// I. Chlamtac (Communications of the ACM 28, 10, 1985), which doesn't
    /// store the samples. For less than five samples this is the third sample,
    /// or zero if there are less than three.
    HPX_CXX_EXPORT template <typename Sample>
    class accumulator_set<Sample, tag::median>
    {
        using result_type = detail::quotient_t<Sample>;

        // the minimum, the estimates of the quartiles and the median, and the
        // maximum of the samples
        static constexpr std::size_t num_markers = 5;
        using markers = std::array<result_type, num_markers>;

    public:
        void operator()(Sample sample) noexcept
        {
            auto const value = static_cast<result_type>(sample);

            // the first samples initialize the markers
            if (++count_ <= num_markers)
            {
                heights_[count_ - 1] = value;
                if (count_ == num_markers)
                    std::sort(heights_.begin(), heights_.end());
                return;
            }

            // find the cell the sample falls into
            std::size_t cell = 1;
            if (value < heights_.front())
            {
                heights_.front() = value;
            }
            else if (heights_.back() <= value)
            {
                heights_.back() = value;
                cell = num_markers - 1;
            }
            else
            {
                cell = static_cast<std::size_t>(
                    std::upper_bound(heights_.begin(), heights_.end(), value) -
                    heights_.begin());
            }

            // the markers above the sample move up
            for (std::size_t i = cell; i != num_markers; ++i)
                ++positions_[i];
            for (std::size_t i = 0; i != num_markers; ++i)
                desired_positions_[i] += increments[i];

            for (std::size_t i = 1; i != num_markers - 1; ++i)
                adjust_marker(i);
        }

        [[nodiscard]] result_type result() const noexcept
        {
            return heights_[num_markers / 2];
        }

    private:
        // move an inner marker towards its desired position
        void adjust_marker(std::size_t i) noexcept
        {
            result_type const one = 1;
            result_type const d = desired_positions_[i] - positions_[i];
            result_type const dp = positions_[i + 1] - positions_[i];
            result_type const dm = positions_[i - 1] - positions_[i];

            if (!((d >= one && dp > one) || (d <= -one && dm < -one)))
                return;

            result_type const sign = d < result_type() ? -one : one;
            result_type const hp = (heights_[i + 1] - heights_[i]) / dp;
            result_type const hm = (heights_[i - 1] - heights_[i]) / dm;

            // parabolic prediction, linear if that isn't between the
            // neighboring markers
            result_type const height = heights_[i] +
                sign / (dp - dm) * ((sign - dm) * hp + (dp - sign) * hm);
            if (heights_[i - 1] < height && height < heights_[i + 1])
                heights_[i] = height;
            else if (d > result_type())
                heights_[i] += hp;
            else
                heights_[i] -= hm;

            positions_[i] += sign;
        }

        static constexpr markers increments = {
            {0, result_type(0.25), result_type(0.5), result_type(0.75), 1}};

        markers heights_ = {};
        markers positions_ = {{1, 2, 3, 4, 5}};
        markers desired_positions_ = {{1, 2, 3, 4, 5}};
        std::size_t count_ = 0;
    };

    /// The mean of the last samples, zero if there is none. Constructed with
    /// \a tag::rolling_window::window_size = size.
    HPX_CXX_EXPORT template <typename Sample>
    class accumulator_set<Sample, tag::rolling_mean>
    {
    public:
        template <typename T>
        explicit accumulator_set(detail::window_size<T> size) noexcept
          : mean_(static_cast<std::size_t>(size.value))
        {
        }

        void operator()(Sample value)
        {
            mean_.add(value);
        }

        [[nodiscard]] auto result() const noexcept
        {
            return mean_.result();
        }

    private:
        detail::rolling_mean<Sample> mean_;
    };

    /// The (unbiased) variance of the last samples, zero for less than two
    /// samples. Constructed with \a tag::rolling_window::window_size = size.
    HPX_CXX_EXPORT template <typename Sample>
    class accumulator_set<Sample, tag::rolling_variance>
    {
        using result_type = detail::quotient_t<Sample>;

    public:
        template <typename T>
        explicit accumulator_set(detail::window_size<T> size) noexcept
          : mean_(static_cast<std::size_t>(size.value))
        {
        }

        void operator()(Sample value)
        {
            std::optional<Sample> const dropped = mean_.add(value);
            result_type const mean = mean_.result();

            auto const contribution = [&](Sample sample) {
                auto const x = static_cast<result_type>(sample);
                return (x - mean) * (x - previous_mean_);
            };

            sum_of_squares_ += contribution(value);
            if (dropped)
            {
                sum_of_squares_ -= contribution(*dropped);

                // rounding errors must not make the sum negative
                if (sum_of_squares_ < result_type())
                    sum_of_squares_ = result_type();
            }
            previous_mean_ = mean;
        }

        [[nodiscard]] result_type result() const noexcept
        {
            std::size_t const count = mean_.count();
            if (count < 2)
                return result_type();
            return sum_of_squares_ / static_cast<result_type>(count - 1);
        }

    private:
        detail::rolling_mean<Sample> mean_;
        result_type previous_mean_ = result_type();
        result_type sum_of_squares_ = result_type();
    };
}    // namespace hpx::util
