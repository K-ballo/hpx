//  Copyright (c) 2020 Agustin Berge
//  Copyright (c) 2007-2026 Hartmut Kaiser
//  Copyright (c) 2011 Bryce Lelbach
//
//  SPDX-License-Identifier: BSL-1.0
//  Distributed under the Boost Software License, Version 1.0. (See accompanying
//  file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)

#include <hpx/config.hpp>
#include <hpx/performance_counters/counter_parser.hpp>
#include <hpx/performance_counters/counters.hpp>

#include <charconv>
#include <cstddef>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

namespace {
    ///
    ///    /objectname{parentinstancename#parentindex/instancename#instanceindex}
    ///       /countername#parameters
    ///    /objectname{parentinstancename#*/instancename#*}/countername#parameters
    ///    /objectname{/basecounter}/countername,parameters
    ///
    ///    path:      "/counters"? '/' object instance? ('/' counter)?
    ///                   ('@' parameters)?
    ///    instance:  '{' parent ('/' child)? ('/' subchild)? '}'
    ///    parent:    path (the base counter) | name index?
    ///    child:     name ('#' any characters except '/' and '}')?
    ///    subchild:  name index?
    ///    index:     '#' unsigned-integer | "#*"
    ///
    /// The parameters are all of the rest of the name. Those of a base counter
    /// end at the '}' that ends its name. They can have pairs of braces, as
    /// names of counters can be parameters, too.
    ///
    // All parse functions consume the matched part of the input.
    using hpx::performance_counters::instance_elements;
    using hpx::performance_counters::instance_name;
    using hpx::performance_counters::path_elements;

    bool parse_char(std::string_view& input, char c)
    {
        if (!input.starts_with(c))
            return false;

        input.remove_prefix(1);
        return true;
    }

    // one or more characters that are not listed in excluded
    bool parse_token(
        std::string_view& input, std::string_view excluded, std::string& token)
    {
        std::string_view const match =
            input.substr(0, input.find_first_of(excluded));
        if (match.empty())
            return false;

        token = match;
        input.remove_prefix(match.size());
        return true;
    }

    // the leading separator is consumed only if a token follows it
    bool parse_part(std::string_view& input, char separator,
        std::string_view excluded, std::string& token)
    {
        std::string_view rest = input;
        if (!parse_char(rest, separator) || !parse_token(rest, excluded, token))
            return false;

        input = rest;
        return true;
    }

    // the index is optional, "#*" is kept as is, a number is stored without '#'
    void parse_index(std::string_view& input, std::string& index)
    {
        if (input.starts_with("#*"))
        {
            index = "#*";
            input.remove_prefix(2);
            return;
        }

        std::string_view rest = input;
        if (!parse_char(rest, '#'))
            return;

        unsigned int value = 0;
        auto const [ptr, ec] =
            std::from_chars(rest.data(), rest.data() + rest.size(), value);
        if (ec != std::errc())
            return;

        auto const length = static_cast<std::size_t>(ptr - rest.data());
        index = rest.substr(0, length);
        input = rest.substr(length);
    }

    bool parse_path(
        std::string_view& input, path_elements& elements, bool is_base_counter);

    // the parameters of a base counter end in front of the first brace that is
    // not part of a pair
    void parse_base_parameters(std::string_view& input, std::string& parameters)
    {
        std::string_view rest = input;
        if (!parse_char(rest, '@'))
            return;

        std::size_t length = 0;
        std::size_t depth = 0;
        for (std::size_t i = 0; i != rest.size(); ++i)
        {
            if (rest[i] == '{')
            {
                ++depth;
            }
            else if (rest[i] == '}')
            {
                if (depth == 0)
                    break;
                --depth;
            }

            if (depth == 0)
                length = i + 1;
        }

        if (length == 0)
            return;

        parameters = rest.substr(0, length);
        input = rest.substr(length);
    }

    bool parse_parent(std::string_view& input, instance_name& parent)
    {
        // the full name of a base counter
        if (input.starts_with('/'))
        {
            std::string_view rest = input;
            path_elements base_counter;
            if (!parse_path(rest, base_counter, true))
                return false;

            parent.name_ = input.substr(0, input.size() - rest.size());
            parent.index_ = "-1";
            parent.basename_ = true;
            input = rest;
            return true;
        }

        if (!parse_token(input, "#/}", parent.name_))
            return false;

        parse_index(input, parent.index_);
        return true;
    }

    bool parse_child(std::string_view& input, instance_name& child)
    {
        std::string_view rest = input;
        if (!parse_char(rest, '/') || !parse_token(rest, "#/}", child.name_))
            return false;

        // unlike for the other names the index includes the '#'
        std::string index;
        if (parse_part(rest, '#', "/}", index))
            child.index_ = '#' + index;

        input = rest;
        return true;
    }

    bool parse_subchild(std::string_view& input, instance_name& subchild)
    {
        std::string_view rest = input;
        if (!parse_char(rest, '/') || !parse_token(rest, "#}", subchild.name_))
            return false;

        parse_index(rest, subchild.index_);
        input = rest;
        return true;
    }

    // the input is left untouched if it doesn't start with a complete instance
    void parse_instance(std::string_view& input, instance_elements& instance)
    {
        std::string_view rest = input;
        instance_elements result;
        if (!parse_char(rest, '{') || !parse_parent(rest, result.parent_))
            return;

        parse_child(rest, result.child_);
        parse_subchild(rest, result.subchild_);

        if (!parse_char(rest, '}'))
            return;

        instance = HPX_MOVE(result);
        input = rest;
    }

    bool parse_path(
        std::string_view& input, path_elements& elements, bool is_base_counter)
    {
        constexpr std::string_view prefix =
            hpx::performance_counters::counter_prefix;
        if (input.starts_with(prefix))
            input.remove_prefix(prefix.size());

        if (!parse_char(input, '/') ||
            !parse_token(input, "/{#@", elements.object_))
        {
            return false;
        }

        parse_instance(input, elements.instance_);
        parse_part(input, '/', "#}@", elements.counter_);

        if (is_base_counter)
        {
            parse_base_parameters(input, elements.parameters_);
        }
        else
        {
            // the parameters extend to the end of the name
            parse_part(input, '@', "", elements.parameters_);
        }
        return true;
    }
}    // namespace

namespace hpx::performance_counters {

    bool parse_counter_name(std::string const& name, path_elements& elements)
    {
        // parse the full name
        std::string_view input = name;
        return parse_path(input, elements, false) && input.empty();
    }
}    // namespace hpx::performance_counters
