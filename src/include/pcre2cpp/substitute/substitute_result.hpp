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
#ifndef _PCRE2CPP_SUBSTITUTE_RESULT_HPP_
#define _PCRE2CPP_SUBSTITUTE_RESULT_HPP_

#include <pcre2cpp/config.hpp>

#include <pcre2cpp/types.hpp>
#include <pcre2cpp/utils/pcre2_data.hpp>

#include <cstddef>

/**
 * @defgroup pcre2cpp_substitute_substitute_result substitute_result
 * @ingroup pcre2cpp_substitute
 * @brief Result of a substitution: the new text and the number of replacements (<pcre2cpp/substitute/substitute_result.hpp>).
 * @{
 */
namespace pcre2cpp {
	/**
	 * @brief Value of basic_regex::substitute: the new text with the number of replacements.
	 * @details Without a match the text is unchanged and the number of replacements is 0.
	 * @tparam Utf UTF type
	 */
	template<utf_type Utf>
	struct basic_substitute_result {
		/// @brief New text.
		typename utils::pcre2_data<Utf>::string_type value;
		/// @brief Number of replacements.
		size_t substitutions_count = 0;
	};

	/// @brief basic_substitute_result for the default UTF type (also u8substitute_result, u16substitute_result and
	/// u32substitute_result).
	_PCRE2CPP_UTF_ALIASES(basic_substitute_result, substitute_result);
} // namespace pcre2cpp

/// @}
#endif // _PCRE2CPP_SUBSTITUTE_RESULT_HPP_
