//  Copyright (c) 2007-2025 Hartmut Kaiser
//  Copyright (c) 2013-2015 Thomas Heller
//
//  SPDX-License-Identifier: BSL-1.0
//  Distributed under the Boost Software License, Version 1.0. (See accompanying
//  file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

#include <hpx/config.hpp>
#include <hpx/assert.hpp>
#include <hpx/modules/format.hpp>
#include <hpx/modules/string_util.hpp>

#include <hpx/batch_environments/detail/slurm_environment.hpp>

#include <cctype>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

    using range_type = std::vector<std::string>;

    using ranges_type = std::vector<range_type>;

    using nodename_type = std::pair<std::string, std::optional<ranges_type>>;

    void construct_nodelist(
        std::vector<std::string>& nodes, std::vector<nodename_type> const& p)
    {
        std::vector<std::string> tmp_nodes;

        for (nodename_type const& value : p)
        {
            auto const& [prefix, ranges] = value;
            bool push_now = tmp_nodes.empty();
            if (ranges)
            {
                for (range_type const& range : *ranges)
                {
                    if (range.size() == 1)
                    {
                        std::string s(prefix);
                        s += range[0];
                        if (push_now)
                        {
                            tmp_nodes.push_back(s);
                        }
                        else
                        {
                            for (std::string& node : tmp_nodes)
                            {
                                node += s;
                            }
                        }
                    }
                    else
                    {
                        std::size_t begin =
                            hpx::util::from_string<std::size_t>(range[0]);
                        std::size_t end =
                            hpx::util::from_string<std::size_t>(range[1]);
                        if (begin > end)
                            std::swap(begin, end);

                        std::vector<std::string> vs;

                        for (std::size_t i = begin; i <= end; ++i)
                        {
                            std::string s(prefix);
                            std::size_t dec = 10;
                            // pad with zeros
                            for (std::size_t j = 0; j < range[0].length() - 1;
                                ++j)
                            {
                                if (i < dec)
                                {
                                    s += "0";
                                }
                                dec *= 10;
                            }
                            s += std::to_string(i);
                            if (push_now)
                            {
                                tmp_nodes.push_back(s);
                            }
                            else
                            {
                                vs.push_back(s);
                            }
                        }
                        if (!push_now)
                        {
                            std::vector<std::string> tmp;
                            std::swap(tmp, tmp_nodes);
                            for (std::string s : tmp)
                            {
                                for (std::string const& s2 : vs)
                                {
                                    s += s2;
                                    tmp_nodes.push_back(s);
                                }
                            }
                        }
                    }
                }
            }
            else
            {
                if (push_now)
                {
                    tmp_nodes.push_back(prefix);
                }
                else
                {
                    for (std::string& node : tmp_nodes)
                    {
                        node += prefix;
                    }
                }
            }
        }
        nodes.insert(nodes.end(), tmp_nodes.begin(), tmp_nodes.end());
    }

    //    nodelist:   hostlist (',' hostlist)*
    //    hostlist:   nodename+
    //    nodename:   prefix ranges?
    //    ranges:     '[' range (',' range)* ']'
    //    range:      range-str ('-' range-str)*
    //    prefix:     printable characters except '[' and ','
    //    range-str:  printable characters except ']', ',' and '-'
    //
    // All parse functions consume the matched part of the input.

    bool parse_char(std::string_view& input, char c)
    {
        if (!input.starts_with(c))
            return false;

        input.remove_prefix(1);
        return true;
    }

    // one or more printable characters that are not listed in excluded
    bool parse_token(
        std::string_view& input, std::string_view excluded, std::string& token)
    {
        std::size_t n = 0;
        while (n != input.size() &&
            std::isprint(static_cast<unsigned char>(input[n])) &&
            excluded.find(input[n]) == std::string_view::npos)
        {
            ++n;
        }

        if (n == 0)
            return false;

        token.assign(input.substr(0, n));
        input.remove_prefix(n);
        return true;
    }

    bool parse_range(std::string_view& input, range_type& range)
    {
        std::string token;
        if (!parse_token(input, "],-", token))
            return false;
        range.push_back(token);

        for (auto rest = input;
            parse_char(rest, '-') && parse_token(rest, "],-", token);
            input = rest)
        {
            range.push_back(token);
        }
        return true;
    }

    // the input is left untouched if it doesn't start with a complete list
    std::optional<ranges_type> parse_ranges(std::string_view& input)
    {
        auto rest = input;
        ranges_type result;
        range_type range;
        if (!parse_char(rest, '[') || !parse_range(rest, range))
            return std::nullopt;
        result.push_back(range);

        for (auto next = rest; parse_char(next, ','); rest = next)
        {
            range.clear();
            if (!parse_range(next, range))
                break;
            result.push_back(range);
        }

        if (!parse_char(rest, ']'))
            return std::nullopt;

        input = rest;
        return result;
    }

    // append the expanded node names of one hostlist
    bool parse_hostlist(
        std::string_view& input, std::vector<std::string>& nodes)
    {
        std::vector<nodename_type> nodenames;
        std::string prefix;
        while (parse_token(input, "[,", prefix))
        {
            auto ranges = parse_ranges(input);
            nodenames.emplace_back(prefix, std::move(ranges));
        }

        if (nodenames.empty())
            return false;

        construct_nodelist(nodes, nodenames);
        return true;
    }

    // Returns whether all of the input was parsed. The names of the leading
    // valid hostlists are appended to nodes in either case.
    bool parse_nodelist(std::string_view input, std::vector<std::string>& nodes)
    {
        if (!parse_hostlist(input, nodes))
            return false;

        for (auto rest = input;
            parse_char(rest, ',') && parse_hostlist(rest, nodes); input = rest)
        {
        }
        return input.empty();
    }
}    // namespace

namespace hpx::util::batch_environments::detail {

    slurm_environment::slurm_environment(
        std::vector<std::string>& nodelist, bool debug)
      : node_num_(0)
      , num_threads_(0)
      , num_tasks_(0)
      , num_localities_(0)
      , valid_(false)
    {
        char* node_num = std::getenv("SLURM_PROCID");
        valid_ = node_num != nullptr;
        if (valid_)
        {
            // Initialize our node number
            node_num_ = from_string<std::size_t>(node_num);

            // Retrieve number of localities
            retrieve_number_of_localities(debug);

            // Retrieve number of tasks
            retrieve_number_of_tasks(debug);

            // Get the list of nodes
            if (nodelist.empty())
            {
                retrieve_nodelist(nodelist, debug);
            }

            // Determine how many threads to use
            retrieve_number_of_threads();
        }
    }

    void slurm_environment::retrieve_number_of_localities(bool debug)
    {
        char* total_num_tasks = std::getenv("SLURM_STEP_NUM_TASKS");
        if (total_num_tasks)
        {
            num_localities_ = from_string<std::size_t>(total_num_tasks);
        }
        else
        {
            if (debug)
            {
                std::cerr
                    << "SLURM_STEP_NUM_TASKS not found: set num_localities to 1"
                    << std::endl;
            }
            num_localities_ = 1;
        }
    }

    void slurm_environment::retrieve_number_of_tasks(bool debug)
    {
        char* slurm_step_tasks_per_node =
            std::getenv("SLURM_STEP_TASKS_PER_NODE");
        if (slurm_step_tasks_per_node)
        {
            std::vector<std::string> tokens;
            hpx::string_util::split(tokens, slurm_step_tasks_per_node,
                hpx::string_util::is_any_of(","));

            char* slurm_node_id = std::getenv("SLURM_NODEID");
            HPX_ASSERT(slurm_node_id != nullptr);
            if (slurm_node_id)
            {
                std::size_t node_id = from_string<std::size_t>(slurm_node_id);
                std::size_t task_count = 0;
                for (auto& token : tokens)
                {
                    std::size_t paren_pos = token.find_first_of('(');
                    if (paren_pos != std::string::npos)
                    {
                        HPX_ASSERT(token[paren_pos + 1] == 'x');
                        HPX_ASSERT(token[token.size() - 1] == ')');
                        std::size_t begin = paren_pos + 2;
                        std::size_t end = token.size() - 1;
                        task_count += from_string<std::size_t>(
                            token.substr(paren_pos + 2, end - begin));
                    }
                    else
                    {
                        task_count += 1;
                    }

                    if (task_count > node_id)
                    {
                        num_tasks_ = from_string<std::size_t>(
                            token.substr(0, paren_pos));
                        break;
                    }
                }
                HPX_ASSERT(num_tasks_);
            }
        }
        else
        {
            if (debug)
            {
                std::cerr
                    << "SLURM_STEP_TASKS_PER_NODE not found: set num_tasks to 1"
                    << std::endl;
            }
            num_tasks_ = 1;
        }
    }

    void slurm_environment::retrieve_nodelist(
        std::vector<std::string>& nodes, bool debug)
    {
        char* slurm_nodelist_env = std::getenv("SLURM_STEP_NODELIST");
        if (slurm_nodelist_env)
        {
            if (debug)
            {
                std::cerr << "SLURM nodelist found (SLURM_STEP_NODELIST): "
                          << slurm_nodelist_env << std::endl;
            }

            if (!parse_nodelist(slurm_nodelist_env, nodes))
            {
                if (debug)
                {
                    std::cerr << "failed to parse SLURM nodelist "
                                 "(SLURM_STEP_NODELIST): "
                              << slurm_nodelist_env << std::endl;
                }
            }
        }
    }

    void slurm_environment::retrieve_number_of_threads()
    {
        char* slurm_cpus_per_task = std::getenv("SLURM_CPUS_PER_TASK");
        if (slurm_cpus_per_task)
            num_threads_ = from_string<std::size_t>(slurm_cpus_per_task);
        else
        {
            char* slurm_job_cpus_on_node =
                std::getenv("SLURM_JOB_CPUS_PER_NODE");
            HPX_ASSERT(slurm_job_cpus_on_node != nullptr);
            if (slurm_job_cpus_on_node)
            {
                std::vector<std::string> tokens;
                hpx::string_util::split(tokens, slurm_job_cpus_on_node,
                    hpx::string_util::is_any_of(","));

                char* slurm_node_id = std::getenv("SLURM_NODEID");
                HPX_ASSERT(slurm_node_id != nullptr);
                if (slurm_node_id)
                {
                    std::size_t node_id =
                        from_string<std::size_t>(slurm_node_id);
                    std::size_t task_count = 0;
                    for (auto& token : tokens)
                    {
                        std::size_t paren_pos = token.find_first_of('(');
                        if (paren_pos != std::string::npos)
                        {
                            HPX_ASSERT(token[paren_pos + 1] == 'x');
                            HPX_ASSERT(token[token.size() - 1] == ')');
                            std::size_t begin = paren_pos + 2;
                            std::size_t end = token.size() - 1;
                            task_count += from_string<std::size_t>(
                                token.substr(paren_pos + 2, end - begin));
                        }
                        else
                        {
                            task_count += 1;
                        }
                        if (task_count > node_id)
                        {
                            num_threads_ = from_string<std::size_t>(
                                               token.substr(0, paren_pos)) /
                                num_tasks_;
                            break;
                        }
                    }
                    HPX_ASSERT(num_threads_);
                }
            }
        }
    }
}    // namespace hpx::util::batch_environments::detail
