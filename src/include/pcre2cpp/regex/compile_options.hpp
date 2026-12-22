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
#include <string_view>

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
		/// @brief Extended character classes (?[...]) with the syntax of Perl inside [...] (UTS#18 operators)
		AltExtendedClass  = PCRE2_ALT_EXTENDED_CLASS,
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
		/// @brief Like Extended, also ignores spaces and tabs inside character classes
		ExtendedMore	  = PCRE2_EXTENDED_MORE,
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
		UTF				  = PCRE2_UTF,
		/// @brief Every value of the enum (all bits which have a name, e.g. to check or to iterate them).
		All = Anchored | AllowEmptyClass | AltBSUX | AltCircumflex | AltExtendedClass | AltVerbNames | AutoCallout | Caseless |
		  DollarEndonly | DotAll | DupNames | EndAnchored | Extended | ExtendedMore | FirstLine | Literal | MatchInvalidUTF |
		  MatchUnsetBackRef | Multiline | NeverBackslashC | NeverUCP | NeverUTF | NoAutoCapture | NoAutoPossess |
		  NoDotStarAnchor | NoStartOptimize | NoUTFCheck | UCP | UnGreedy | UseOffsetLimit | UTF
	};

	/// @brief Returns the name of the value ("UNKNOWN" for a value without a name, e.g. more than one flag).
	[[nodiscard]] constexpr std::string_view to_string(const compile_options_bits value) noexcept {
			switch (value) {
			case compile_options_bits::None:			  return "None";
			case compile_options_bits::Anchored:		  return "Anchored";
			case compile_options_bits::AllowEmptyClass:	  return "AllowEmptyClass";
			case compile_options_bits::AltBSUX:			  return "AltBSUX";
			case compile_options_bits::AltCircumflex:	  return "AltCircumflex";
			case compile_options_bits::AltExtendedClass:  return "AltExtendedClass";
			case compile_options_bits::AltVerbNames:	  return "AltVerbNames";
			case compile_options_bits::AutoCallout:		  return "AutoCallout";
			case compile_options_bits::Caseless:		  return "Caseless";
			case compile_options_bits::DollarEndonly:	  return "DollarEndonly";
			case compile_options_bits::DotAll:			  return "DotAll";
			case compile_options_bits::DupNames:		  return "DupNames";
			case compile_options_bits::EndAnchored:		  return "EndAnchored";
			case compile_options_bits::Extended:		  return "Extended";
			case compile_options_bits::ExtendedMore:	  return "ExtendedMore";
			case compile_options_bits::FirstLine:		  return "FirstLine";
			case compile_options_bits::Literal:			  return "Literal";
			case compile_options_bits::MatchInvalidUTF:	  return "MatchInvalidUTF";
			case compile_options_bits::MatchUnsetBackRef: return "MatchUnsetBackRef";
			case compile_options_bits::Multiline:		  return "Multiline";
			case compile_options_bits::NeverBackslashC:	  return "NeverBackslashC";
			case compile_options_bits::NeverUCP:		  return "NeverUCP";
			case compile_options_bits::NeverUTF:		  return "NeverUTF";
			case compile_options_bits::NoAutoCapture:	  return "NoAutoCapture";
			case compile_options_bits::NoAutoPossess:	  return "NoAutoPossess";
			case compile_options_bits::NoDotStarAnchor:	  return "NoDotStarAnchor";
			case compile_options_bits::NoStartOptimize:	  return "NoStartOptimize";
			case compile_options_bits::NoUTFCheck:		  return "NoUTFCheck";
			case compile_options_bits::UCP:				  return "UCP";
			case compile_options_bits::UnGreedy:		  return "UnGreedy";
			case compile_options_bits::UseOffsetLimit:	  return "UseOffsetLimit";
			case compile_options_bits::UTF:				  return "UTF";
			case compile_options_bits::All:				  return "All";
			}
		return "UNKNOWN";
	}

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

	/**
	 * @brief Extra options of a pattern (PCRE2_EXTRA_* compile options), combined into extra_compile_options with
	 * operator|.
	 * @details They are set in a compile_context (compile_context::set_extra_options), not with compile_options.
	 */
	enum class extra_compile_options_bits : uint32_t {
		/// @brief No options set (default)
		None				  = 0u,
		/// @brief Allow surrogate escapes (\\x{d800} ... \\x{dfff}) in UTF-8 and UTF-32 patterns
		AllowSurrogateEscapes = PCRE2_EXTRA_ALLOW_SURROGATE_ESCAPES,
		/// @brief Treat an unrecognized escape sequence as the literal character
		BadEscapeIsLiteral	  = PCRE2_EXTRA_BAD_ESCAPE_IS_LITERAL,
		/// @brief The pattern matches only whole words (like \\b(?:pattern)\\b)
		MatchWord			  = PCRE2_EXTRA_MATCH_WORD,
		/// @brief The pattern matches only whole lines (like ^(?:pattern)$)
		MatchLine			  = PCRE2_EXTRA_MATCH_LINE,
		/// @brief Interpret \\r in the pattern as \\n
		EscapedCrIsLf		  = PCRE2_EXTRA_ESCAPED_CR_IS_LF,
		/// @brief Alternative handling of \\u, \\U and \\x of ECMAScript 6 (\\u{hhh..})
		AltBSUX				  = PCRE2_EXTRA_ALT_BSUX,
		/// @brief Allow \\K in lookarounds
		AllowLookaroundBSK	  = PCRE2_EXTRA_ALLOW_LOOKAROUND_BSK,
		/// @brief Caseless matching does not mix ASCII and non-ASCII characters (e.g. k and the Kelvin sign)
		CaselessRestrict	  = PCRE2_EXTRA_CASELESS_RESTRICT,
		/// @brief \\d matches only ASCII digits when UCP is set
		AsciiBSD			  = PCRE2_EXTRA_ASCII_BSD,
		/// @brief \\s matches only ASCII white space when UCP is set
		AsciiBSS			  = PCRE2_EXTRA_ASCII_BSS,
		/// @brief \\w matches only ASCII word characters when UCP is set
		AsciiBSW			  = PCRE2_EXTRA_ASCII_BSW,
		/// @brief POSIX classes ([:alpha:] etc.) match only ASCII characters when UCP is set
		AsciiPosix			  = PCRE2_EXTRA_ASCII_POSIX,
		/// @brief [:digit:] and [:xdigit:] match only ASCII digits when UCP is set
		AsciiDigit			  = PCRE2_EXTRA_ASCII_DIGIT,
		/// @brief Octal escapes of Python (\\ddd is octal, never a back reference)
		PythonOctal			  = PCRE2_EXTRA_PYTHON_OCTAL,
		/// @brief Lock out \0 as an octal escape (only \\o{...})
		NoBS0				  = PCRE2_EXTRA_NO_BS0,
		/// @brief Lock out callouts in the pattern (compile error)
		NeverCallout		  = PCRE2_EXTRA_NEVER_CALLOUT,
		/// @brief Turkish and Azeri casing of i and I (requires UTF or UCP)
		TurkishCasing		  = PCRE2_EXTRA_TURKISH_CASING,
		/// @brief Every value of the enum (all bits which have a name, e.g. to check or to iterate them).
		All = AllowSurrogateEscapes | BadEscapeIsLiteral | MatchWord | MatchLine | EscapedCrIsLf | AltBSUX | AllowLookaroundBSK |
		  CaselessRestrict | AsciiBSD | AsciiBSS | AsciiBSW | AsciiPosix | AsciiDigit | PythonOctal | NoBS0 | NeverCallout |
		  TurkishCasing
	};

	/// @brief Returns the name of the value ("UNKNOWN" for a value without a name, e.g. more than one flag).
	[[nodiscard]] constexpr std::string_view to_string(const extra_compile_options_bits value) noexcept {
			switch (value) {
			case extra_compile_options_bits::None:					return "None";
			case extra_compile_options_bits::AllowSurrogateEscapes: return "AllowSurrogateEscapes";
			case extra_compile_options_bits::BadEscapeIsLiteral:	return "BadEscapeIsLiteral";
			case extra_compile_options_bits::MatchWord:				return "MatchWord";
			case extra_compile_options_bits::MatchLine:				return "MatchLine";
			case extra_compile_options_bits::EscapedCrIsLf:			return "EscapedCrIsLf";
			case extra_compile_options_bits::AltBSUX:				return "AltBSUX";
			case extra_compile_options_bits::AllowLookaroundBSK:	return "AllowLookaroundBSK";
			case extra_compile_options_bits::CaselessRestrict:		return "CaselessRestrict";
			case extra_compile_options_bits::AsciiBSD:				return "AsciiBSD";
			case extra_compile_options_bits::AsciiBSS:				return "AsciiBSS";
			case extra_compile_options_bits::AsciiBSW:				return "AsciiBSW";
			case extra_compile_options_bits::AsciiPosix:			return "AsciiPosix";
			case extra_compile_options_bits::AsciiDigit:			return "AsciiDigit";
			case extra_compile_options_bits::PythonOctal:			return "PythonOctal";
			case extra_compile_options_bits::NoBS0:					return "NoBS0";
			case extra_compile_options_bits::NeverCallout:			return "NeverCallout";
			case extra_compile_options_bits::TurkishCasing:			return "TurkishCasing";
			case extra_compile_options_bits::All:					return "All";
			}
		return "UNKNOWN";
	}

	/// @brief Set of extra compile options (mstd::flags of extra_compile_options_bits).
	using extra_compile_options = mstd::flags<extra_compile_options_bits>;

	/**
	 * @brief Combines two extra compile options.
	 * @param opt0 first option
	 * @param opt1 second option
	 * @return set of both options
	 */
	[[nodiscard]] constexpr extra_compile_options operator|(const extra_compile_options_bits opt0,
	  const extra_compile_options_bits opt1) noexcept {
		return mstd::operator|(opt0, opt1);
	}
} // namespace pcre2cpp

/// @}
#endif // _PCRE2CPP_COMPILE_OPTIONS_HPP_
