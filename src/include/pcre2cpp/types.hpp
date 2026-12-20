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
#ifndef _PCRE2CPP_TYPES_HPP_
#define _PCRE2CPP_TYPES_HPP_

#include <pcre2cpp/config.hpp>

#include <cstdint>

/**
 * @defgroup pcre2cpp_main_types types
 * @ingroup pcre2cpp_main
 * @brief Forward declarations of the types of pcre2cpp (<pcre2cpp/types.hpp>).
 * @{
 */
namespace pcre2cpp {
	enum class utf_type : uint8_t;

	namespace utils {
		template<utf_type Utf>
		struct pcre2_data;

		template<utf_type Utf>
		class basic_pattern_data;
		template<utf_type Utf>
		class basic_match_context_data;
	} // namespace utils

#if _PCRE2CPP_HAS_EXCEPTIONS
	template<utf_type Utf>
	class basic_pcre2cpp_exception;
	template<utf_type Utf>
	class basic_regex_exception;
	template<utf_type Utf>
	class basic_match_result_exception;
	template<utf_type Utf>
	class basic_substitute_result_exception;
#endif

	template<utf_type Utf>
	struct basic_match_value;
	struct sub_match_value;
	template<utf_type Utf>
	class basic_match_result;
	template<utf_type Utf>
	class basic_dfa_match_result;
	template<utf_type Utf>
	class basic_substitute_result;
	template<utf_type Utf>
	class basic_callout_block;
	template<utf_type Utf>
	struct basic_callout_info;
	template<utf_type Utf>
	class basic_substitute_callout_block;
	template<utf_type Utf>
	class basic_match_context;
	class compile_context;
	template<utf_type Utf>
	class basic_regex;
	template<utf_type Utf>
	class basic_match_range;
	template<utf_type Utf>
	class basic_split_range;
	template<utf_type Utf>
	class basic_utf_safe_string_view;
} // namespace pcre2cpp

/// @}
#endif // _PCRE2CPP_TYPES_HPP_
