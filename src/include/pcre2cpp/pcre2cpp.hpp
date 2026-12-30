/*
 * pcre2cpp - PCRE2 C++ wrapper
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/pcre2cpp/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 *
 * PCRE2 library used by this project:
 * Copyright (c) 2016-2024, University of Cambridge.
 *
 * See the LICENSE_PCRE2 file for details: https://github.com/MAIPA01/pcre2cpp/blob/main/LICENSE_PCRE2
 */

#pragma once
#ifndef _PCRE2CPP_PCRE2CPP_HPP_
#define _PCRE2CPP_PCRE2CPP_HPP_

/**
 * @file
 * @brief The whole pcre2cpp library (C++20 module: import pcre2cpp;).
 * @ingroup pcre2cpp
 */

#include <pcre2cpp/config.hpp>

#include <pcre2cpp/types.hpp>

#include <pcre2cpp/convert/convert_pattern.hpp>
#include <pcre2cpp/errors/error.hpp>
#include <pcre2cpp/errors/error_codes.hpp>
#include <pcre2cpp/info/pcre2_config.hpp>
#include <pcre2cpp/match/callout.hpp>
#include <pcre2cpp/match/dfa_match_result.hpp>
#include <pcre2cpp/match/match_context.hpp>
#include <pcre2cpp/match/match_options.hpp>
#include <pcre2cpp/match/match_range.hpp>
#include <pcre2cpp/match/match_result.hpp>
#include <pcre2cpp/memory/allocator.hpp>
#include <pcre2cpp/memory/character_tables.hpp>
#include <pcre2cpp/memory/general_context.hpp>
#include <pcre2cpp/regex/compile_context.hpp>
#include <pcre2cpp/regex/compile_options.hpp>
#include <pcre2cpp/regex/jit_options.hpp>
#include <pcre2cpp/regex/regex.hpp>
#include <pcre2cpp/regex/regex_cache.hpp>
#include <pcre2cpp/substitute/substitute_options.hpp>
#include <pcre2cpp/substitute/substitute_result.hpp>
#include <pcre2cpp/text/utf_safe_string_view.hpp>
#include <pcre2cpp/utils/assert.hpp>
#include <pcre2cpp/utils/callbacks.hpp>
#include <pcre2cpp/utils/match_context_data.hpp>
#include <pcre2cpp/utils/match_offsets.hpp>
#include <pcre2cpp/utils/pattern_data.hpp>
#include <pcre2cpp/utils/pcre2_data.hpp>
#include <pcre2cpp/utils/ranges.hpp>
#include <pcre2cpp/utils/string_utils.hpp>
#include <pcre2cpp/utils/thread_object.hpp>

#endif // _PCRE2CPP_PCRE2CPP_HPP_
