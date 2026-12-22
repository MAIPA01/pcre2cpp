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
#ifndef _PCRE2CPP_JIT_OPTIONS_HPP_
#define _PCRE2CPP_JIT_OPTIONS_HPP_

#include <pcre2cpp/config.hpp>

#include <mstd/flags.hpp>

#include <pcre2.h>

#include <cstdint>
#include <string_view>

/**
 * @defgroup pcre2cpp_regex_jit_options jit_options
 * @ingroup pcre2cpp_regex
 * @brief Options of the JIT compilation of a pattern (<pcre2cpp/regex/jit_options.hpp>).
 * @{
 */
namespace pcre2cpp {
	/**
	 * @brief Match modes compiled by basic_regex::jit_compile, combined into jit_options with operator|.
	 * @details A match uses JIT only when its mode was compiled (full match: Complete, match_options_bits::PartialSoft:
	 * PartialSoft, match_options_bits::PartialHard: PartialHard), otherwise the interpreter is used.
	 */
	// uint32_t like the JIT options of PCRE2
	enum class jit_options_bits : uint32_t { // NOLINT(performance-enum-size)
		/// @brief No mode (basic_regex::jit_compile returns false)
		None		= 0u,
		/// @brief Compile code for full matching (default)
		Complete	= PCRE2_JIT_COMPLETE,
		/// @brief Compile code for soft partial matching
		PartialSoft = PCRE2_JIT_PARTIAL_SOFT,
		/// @brief Compile code for hard partial matching
		PartialHard = PCRE2_JIT_PARTIAL_HARD,
		/// @brief Every value of the enum (all bits which have a name, e.g. to check or to iterate them).
		All			= Complete | PartialSoft | PartialHard
	};

	/// @brief Returns the name of the value ("UNKNOWN" for a value without a name, e.g. more than one flag).
	[[nodiscard]] constexpr std::string_view to_string(const jit_options_bits value) noexcept {
			switch (value) {
			case jit_options_bits::None:		return "None";
			case jit_options_bits::Complete:	return "Complete";
			case jit_options_bits::PartialSoft: return "PartialSoft";
			case jit_options_bits::PartialHard: return "PartialHard";
			case jit_options_bits::All:			return "All";
			}
		return "UNKNOWN";
	}

	/// @brief Set of JIT options (mstd::flags of jit_options_bits).
	using jit_options = mstd::flags<jit_options_bits>;

	/**
	 * @brief Combines two JIT options.
	 * @param opt0 first option
	 * @param opt1 second option
	 * @return set of both options
	 */
	[[nodiscard]] constexpr jit_options operator|(const jit_options_bits opt0, const jit_options_bits opt1) noexcept {
		return mstd::operator|(opt0, opt1);
	}
} // namespace pcre2cpp

/// @}
#endif // _PCRE2CPP_JIT_OPTIONS_HPP_
