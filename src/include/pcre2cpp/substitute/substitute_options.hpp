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
#ifndef _PCRE2CPP_SUBSTITUTE_OPTIONS_HPP_
#define _PCRE2CPP_SUBSTITUTE_OPTIONS_HPP_

#include <pcre2cpp/config.hpp>

#include <mstd/flags.hpp>

#include <pcre2.h>

#include <cstdint>
#include <string_view>

/**
 * @defgroup pcre2cpp_substitute substitute
 * @ingroup pcre2cpp
 * @brief Substitution of matches (pcre2_substitute): options and results.
 */

/**
 * @defgroup pcre2cpp_substitute_substitute_options substitute_options
 * @ingroup pcre2cpp_substitute
 * @brief Options of a substitution (<pcre2cpp/substitute/substitute_options.hpp>).
 * @{
 */
namespace pcre2cpp {
	/**
	 * @brief Options of a substitution (basic_regex::substitute), combined into substitute_options with operator|.
	 * @details The options of the match are given separately (match_options). PCRE2_SUBSTITUTE_OVERFLOW_LENGTH is
	 * always used by pcre2cpp (the output grows as needed), so it is not an option here.
	 */
	enum class substitute_options_bits : uint32_t {
		/// @brief No options set (default): the first match is replaced
		None			= 0u,
		/// @brief Replace all matches (like the /g modifier of Perl)
		Global			= PCRE2_SUBSTITUTE_GLOBAL,
		/// @brief Extended replacement: \\ escapes, ${n:-default}, ${n:+set:unset} and case forcing (\\U, \\L, \\u, \\l, \\E)
		Extended		= PCRE2_SUBSTITUTE_EXTENDED,
		/// @brief A group which is not set is inserted as an empty string (otherwise match_error_codes::Unset)
		UnsetEmpty		= PCRE2_SUBSTITUTE_UNSET_EMPTY,
		/// @brief An unknown group is treated as an unset group (otherwise match_error_codes::NoSubstring)
		UnknownUnset	= PCRE2_SUBSTITUTE_UNKNOWN_UNSET,
		/// @brief The replacement is a literal string ($ is not special)
		Literal			= PCRE2_SUBSTITUTE_LITERAL,
		/// @brief Use the last match of the same regex object (match or match_at on the same text with the same offset
		/// and options) instead of matching again
		Matched			= PCRE2_SUBSTITUTE_MATCHED,
		/// @brief The output contains only the replacements (not the text between the matches)
		ReplacementOnly = PCRE2_SUBSTITUTE_REPLACEMENT_ONLY,
		/// @brief Every value of the enum (all bits which have a name, e.g. to check or to iterate them).
		All				= Global | Extended | UnsetEmpty | UnknownUnset | Literal | Matched | ReplacementOnly
	};

	/// @brief Returns the name of the value ("UNKNOWN" for a value without a name, e.g. more than one flag).
	[[nodiscard]] constexpr std::string_view to_string(const substitute_options_bits value) noexcept {
			switch (value) {
			case substitute_options_bits::None:			   return "None";
			case substitute_options_bits::Global:		   return "Global";
			case substitute_options_bits::Extended:		   return "Extended";
			case substitute_options_bits::UnsetEmpty:	   return "UnsetEmpty";
			case substitute_options_bits::UnknownUnset:	   return "UnknownUnset";
			case substitute_options_bits::Literal:		   return "Literal";
			case substitute_options_bits::Matched:		   return "Matched";
			case substitute_options_bits::ReplacementOnly: return "ReplacementOnly";
			case substitute_options_bits::All:			   return "All";
			}
		return "UNKNOWN";
	}

	/// @brief Set of substitute options (mstd::flags of substitute_options_bits).
	using substitute_options = mstd::flags<substitute_options_bits>;

	/**
	 * @brief Combines two substitute options.
	 * @param opt0 first option
	 * @param opt1 second option
	 * @return set of both options
	 */
	[[nodiscard]] constexpr substitute_options operator|(const substitute_options_bits opt0,
	  const substitute_options_bits opt1) noexcept {
		return mstd::operator|(opt0, opt1);
	}

	/// @brief Case transformation asked from the case callout of a substitution (basic_match_context::set_substitute_case_callout).
	enum class substitute_case : uint8_t {
		/// @brief Whole input to lower case (\\L)
		Lower	   = PCRE2_SUBSTITUTE_CASE_LOWER,
		/// @brief Whole input to upper case (\\U)
		Upper	   = PCRE2_SUBSTITUTE_CASE_UPPER,
		/// @brief First character to title case (\\u), the rest to lower case
		TitleFirst = PCRE2_SUBSTITUTE_CASE_TITLE_FIRST,
		/// @brief The lowest value (for loops from MinNum to MaxNum, every value between them has a name).
		MinNum	   = Lower,
		/// @brief The highest value.
		MaxNum	   = TitleFirst
	};

	/// @brief Returns the name of the value ("UNKNOWN" for a value without a name, e.g. a value out of range).
	[[nodiscard]] constexpr std::string_view to_string(const substitute_case value) noexcept {
			switch (value) {
			case substitute_case::Lower:	  return "Lower";
			case substitute_case::Upper:	  return "Upper";
			case substitute_case::TitleFirst: return "TitleFirst";
			}
		return "UNKNOWN";
	}
} // namespace pcre2cpp

/// @}
#endif // _PCRE2CPP_SUBSTITUTE_OPTIONS_HPP_
