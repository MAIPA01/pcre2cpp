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
#ifndef _PCRE2CPP_COMPILE_OPTIONS_HPP_
#define _PCRE2CPP_COMPILE_OPTIONS_HPP_

#include <pcre2cpp/config.hpp>

#include <mstd/flags.hpp>

#include <pcre2.h>

#include <cstdint>

/**
 * @defgroup pcre2cpp_regex regex
 * @ingroup pcre2cpp
 * @brief Compiled patterns and their options.
 */

/**
 * @defgroup pcre2cpp_regex_compile_options compile_options
 * @ingroup pcre2cpp_regex
 * @brief Options of a pattern (<pcre2cpp/regex/compile_options.hpp>).
 * @{
 */
namespace pcre2cpp {
	/// @brief Options of a pattern (PCRE2 compile options), combined into compile_options with operator|.
	enum class compile_options_bits : uint32_t {
		/// @brief No options set (default)
		None			  = 0u,
		/// @brief Force pattern anchoring
		Anchored		  = PCRE2_ANCHORED,
		/// @brief Allow empty classes
		AllowEmptyClass	  = PCRE2_ALLOW_EMPTY_CLASS,
		/// @brief Alternative handling of \\u, \\U, and \\x
		AltBSUX			  = PCRE2_ALT_BSUX,
		/// @brief Alternative handling of ^ in multiline mode
		AltCircumflex	  = PCRE2_ALT_CIRCUMFLEX,
		/// @brief Process backslashes in verb names
		AltVerbNames	  = PCRE2_ALT_VERBNAMES,
		/// @brief Compile automatic callouts
		AutoCallout		  = PCRE2_AUTO_CALLOUT,
		/// @brief Do caseless matching
		Caseless		  = PCRE2_CASELESS,
		/// @brief $ not to match newline at end
		DollarEndonly	  = PCRE2_DOLLAR_ENDONLY,
		/// @brief . matches anything including NL
		DotAll			  = PCRE2_DOTALL,
		/// @brief Allow duplicate names for subpatterns
		DupNames		  = PCRE2_DUPNAMES,
		/// @brief Pattern can match only at end of subject
		EndAnchored		  = PCRE2_ENDANCHORED,
		/// @brief Ignore white space and # comments
		Extended		  = PCRE2_EXTENDED,
		/// @brief Force matching to be before newline
		FirstLine		  = PCRE2_FIRSTLINE,
		/// @brief Pattern characters are all literal
		Literal			  = PCRE2_LITERAL,
		/// @brief Enable support for matching invalid UTF
		MatchInvalidUTF	  = PCRE2_MATCH_INVALID_UTF,
		/// @brief Match unset backreferences
		MatchUnsetBackRef = PCRE2_MATCH_UNSET_BACKREF,
		/// @brief ^ and $ match newlines within data
		Multiline		  = PCRE2_MULTILINE,
		/// @brief Lock out the use of \\C in patterns
		NeverBackslashC	  = PCRE2_NEVER_BACKSLASH_C,
		/// @brief Lock out PCRE2_UCP, e.g.via(*UCP)
		NeverUCP		  = PCRE2_NEVER_UCP,
		/// @brief Lock out PCRE2_UTF, e.g.via(*UTF)
		NeverUTF		  = PCRE2_NEVER_UTF,
		/// @brief Disable numbered capturing paren - theses(named ones available)
		NoAutoCapture	  = PCRE2_NO_AUTO_CAPTURE,
		/// @brief Disable auto - possessification
		NoAutoPossess	  = PCRE2_NO_AUTO_POSSESS,
		/// @brief Disable automatic anchoring for .*
		NoDotStarAnchor	  = PCRE2_NO_DOTSTAR_ANCHOR,
		/// @brief Disable match - time start optimizations
		NoStartOptimize	  = PCRE2_NO_START_OPTIMIZE,
		/// @brief Do not check the pattern for UTF validity (only relevant if PCRE2_UTF is set)
		NoUTFCheck		  = PCRE2_NO_UTF_CHECK,
		/// @brief Use Unicode properties for \\d, \\w, etc.
		UCP				  = PCRE2_UCP,
		/// @brief Invert greediness of quantifiers
		UnGreedy		  = PCRE2_UNGREEDY,
		/// @brief Enable offset limit for unanchored matching
		UseOffsetLimit	  = PCRE2_USE_OFFSET_LIMIT,
		/// @brief Treat pattern and subjects as UTF strings
		UTF				  = PCRE2_UTF
	};

	/// @brief Set of compile options (mstd::flags of compile_options_bits).
	using compile_options = mstd::flags<compile_options_bits>;

	/**
	 * @brief Combines two compile options.
	 * @param opt0 first option
	 * @param opt1 second option
	 * @return set of both options
	 */
	[[nodiscard]] constexpr compile_options operator|(const compile_options_bits opt0, const compile_options_bits opt1) noexcept {
		return mstd::operator|(opt0, opt1);
	}
} // namespace pcre2cpp

/// @}
#endif // _PCRE2CPP_COMPILE_OPTIONS_HPP_
