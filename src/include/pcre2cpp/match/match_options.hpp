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
#ifndef _PCRE2CPP_MATCH_OPTIONS_HPP_
#define _PCRE2CPP_MATCH_OPTIONS_HPP_

#include <pcre2cpp/config.hpp>

#include <mstd/flags.hpp>

#include <pcre2.h>

#include <cstdint>
#include <string_view>

/**
 * @defgroup pcre2cpp_match_match_options match_options
 * @ingroup pcre2cpp_match
 * @brief Options of a match (<pcre2cpp/match/match_options.hpp>).
 * @{
 */
namespace pcre2cpp {
	/// @brief Options of a match (PCRE2 match options), combined into match_options with operator|.
	enum class match_options_bits : uint32_t {
		/// @brief No options set (default)
		None					= 0u,
		/// @brief Match only at the first position
		Anchored				= PCRE2_ANCHORED,
		/// @brief On success, make a private subject copy
		CopyMatchedSubject		= PCRE2_COPY_MATCHED_SUBJECT,
		/// @brief Only useful in rare cases; use with care
		DisableRecurseLoopCheck = PCRE2_DISABLE_RECURSELOOP_CHECK,
		/// @brief Pattern can match only at end of subject
		EndAnchored				= PCRE2_ENDANCHORED,
		/// @brief Subject string is not the beginning of a line
		NotBOL					= PCRE2_NOTBOL,
		/// @brief Subject string is not the end of a line
		NotEOL					= PCRE2_NOTEOL,
		/// @brief An empty string is not a valid match
		NotEmpty				= PCRE2_NOTEMPTY,
		/// @brief An empty string at the start of the subject is not a valid match
		NotEmptyAtStart			= PCRE2_NOTEMPTY_ATSTART,
		/// @brief Do not use JIT matching
		NoJIT					= PCRE2_NO_JIT,
		/// @brief Do not check the subject for UTF validity(only relevant if compile_options::UTF was set at compile time)
		NoUTFCheck				= PCRE2_NO_UTF_CHECK,
		/// @brief Return match_error_codes::Partial for a partial match even if there is a full match
		PartialHard				= PCRE2_PARTIAL_HARD,
		/// @brief Return match_error_codes::Partial for a partial match if no full matches are found
		PartialSoft				= PCRE2_PARTIAL_SOFT,
		/// @brief Every value of the enum (all bits which have a name, e.g. to check or to iterate them).
		All = Anchored | CopyMatchedSubject | DisableRecurseLoopCheck | EndAnchored | NotBOL | NotEOL | NotEmpty |
		  NotEmptyAtStart | NoJIT | NoUTFCheck | PartialHard | PartialSoft
	};

	/// @brief Returns the name of the value ("UNKNOWN" for a value without a name, e.g. more than one flag).
	[[nodiscard]] constexpr std::string_view to_string(const match_options_bits value) noexcept {
			switch (value) {
			case match_options_bits::None:					  return "None";
			case match_options_bits::Anchored:				  return "Anchored";
			case match_options_bits::CopyMatchedSubject:	  return "CopyMatchedSubject";
			case match_options_bits::DisableRecurseLoopCheck: return "DisableRecurseLoopCheck";
			case match_options_bits::EndAnchored:			  return "EndAnchored";
			case match_options_bits::NotBOL:				  return "NotBOL";
			case match_options_bits::NotEOL:				  return "NotEOL";
			case match_options_bits::NotEmpty:				  return "NotEmpty";
			case match_options_bits::NotEmptyAtStart:		  return "NotEmptyAtStart";
			case match_options_bits::NoJIT:					  return "NoJIT";
			case match_options_bits::NoUTFCheck:			  return "NoUTFCheck";
			case match_options_bits::PartialHard:			  return "PartialHard";
			case match_options_bits::PartialSoft:			  return "PartialSoft";
			case match_options_bits::All:					  return "All";
			}
		return "UNKNOWN";
	}

	/// @brief Set of match options (mstd::flags of match_options_bits).
	using match_options = mstd::flags<match_options_bits>;

	/**
	 * @brief Combines two match options.
	 * @param opt0 first option
	 * @param opt1 second option
	 * @return set of both options
	 */
	[[nodiscard]] constexpr match_options operator|(const match_options_bits opt0, const match_options_bits opt1) noexcept {
		return mstd::operator|(opt0, opt1);
	}
	/**
	 * @brief Options of a DFA match (basic_regex::dfa_match), combined into dfa_match_options with operator|.
	 * @details The same values as match_options_bits (only the options accepted by pcre2_dfa_match) and the options of
	 * the DFA algorithm.
	 */
	enum class dfa_match_options_bits : uint32_t {
		/// @brief No options set (default)
		None			   = 0u,
		/// @brief Match only at the first position
		Anchored		   = PCRE2_ANCHORED,
		/// @brief On success, make a private subject copy
		CopyMatchedSubject = PCRE2_COPY_MATCHED_SUBJECT,
		/// @brief Pattern can match only at end of subject
		EndAnchored		   = PCRE2_ENDANCHORED,
		/// @brief Subject string is not the beginning of a line
		NotBOL			   = PCRE2_NOTBOL,
		/// @brief Subject string is not the end of a line
		NotEOL			   = PCRE2_NOTEOL,
		/// @brief An empty string is not a valid match
		NotEmpty		   = PCRE2_NOTEMPTY,
		/// @brief An empty string at the start of the subject is not a valid match
		NotEmptyAtStart	   = PCRE2_NOTEMPTY_ATSTART,
		/// @brief Do not check the subject for UTF validity (only relevant if compile_options_bits::UTF was set)
		NoUTFCheck		   = PCRE2_NO_UTF_CHECK,
		/// @brief Return match_error_codes::Partial for a partial match even if there is a full match
		PartialHard		   = PCRE2_PARTIAL_HARD,
		/// @brief Return match_error_codes::Partial for a partial match if no full matches are found
		PartialSoft		   = PCRE2_PARTIAL_SOFT,
		/// @brief Continue a partial match with more text (the workspace of the previous dfa_match kept by the result)
		Restart			   = PCRE2_DFA_RESTART,
		/// @brief Stop at the first (shortest) match
		Shortest		   = PCRE2_DFA_SHORTEST,
		/// @brief Every value of the enum (all bits which have a name, e.g. to check or to iterate them).
		All = Anchored | CopyMatchedSubject | EndAnchored | NotBOL | NotEOL | NotEmpty | NotEmptyAtStart | NoUTFCheck |
		  PartialHard | PartialSoft | Restart | Shortest
	};

	/// @brief Returns the name of the value ("UNKNOWN" for a value without a name, e.g. more than one flag).
	[[nodiscard]] constexpr std::string_view to_string(const dfa_match_options_bits value) noexcept {
			switch (value) {
			case dfa_match_options_bits::None:				 return "None";
			case dfa_match_options_bits::Anchored:			 return "Anchored";
			case dfa_match_options_bits::CopyMatchedSubject: return "CopyMatchedSubject";
			case dfa_match_options_bits::EndAnchored:		 return "EndAnchored";
			case dfa_match_options_bits::NotBOL:			 return "NotBOL";
			case dfa_match_options_bits::NotEOL:			 return "NotEOL";
			case dfa_match_options_bits::NotEmpty:			 return "NotEmpty";
			case dfa_match_options_bits::NotEmptyAtStart:	 return "NotEmptyAtStart";
			case dfa_match_options_bits::NoUTFCheck:		 return "NoUTFCheck";
			case dfa_match_options_bits::PartialHard:		 return "PartialHard";
			case dfa_match_options_bits::PartialSoft:		 return "PartialSoft";
			case dfa_match_options_bits::Restart:			 return "Restart";
			case dfa_match_options_bits::Shortest:			 return "Shortest";
			case dfa_match_options_bits::All:				 return "All";
			}
		return "UNKNOWN";
	}

	/// @brief Set of DFA match options (mstd::flags of dfa_match_options_bits).
	using dfa_match_options = mstd::flags<dfa_match_options_bits>;

	/**
	 * @brief Combines two DFA match options.
	 * @param opt0 first option
	 * @param opt1 second option
	 * @return set of both options
	 */
	[[nodiscard]] constexpr dfa_match_options operator|(const dfa_match_options_bits opt0,
	  const dfa_match_options_bits opt1) noexcept {
		return mstd::operator|(opt0, opt1);
	}

	/// @brief Options of basic_regex::split.
	enum class split_options_bits : uint8_t {
		/// @brief No options set (default)
		None	   = 0u,
		/// @brief The groups of every separator are parts too, after the part before it (like re.split of Python); a
		/// group without a value is an empty part
		KeepGroups = 1u << 0u,
		/// @brief Empty parts are skipped
		SkipEmpty  = 1u << 1u,
		/// @brief Every value of the enum (all bits which have a name, e.g. to check or to iterate them).
		All		   = KeepGroups | SkipEmpty
	};

	/// @brief Returns the name of the value ("UNKNOWN" for a value without a name, e.g. more than one flag).
	[[nodiscard]] constexpr std::string_view to_string(const split_options_bits value) noexcept {
			switch (value) {
			case split_options_bits::None:		 return "None";
			case split_options_bits::KeepGroups: return "KeepGroups";
			case split_options_bits::SkipEmpty:	 return "SkipEmpty";
			case split_options_bits::All:		 return "All";
			}
		return "UNKNOWN";
	}

	/// @brief Set of split options (mstd::flags of split_options_bits).
	using split_options = mstd::flags<split_options_bits>;

	/**
	 * @brief Combines two split options.
	 * @param opt0 first option
	 * @param opt1 second option
	 * @return set of both options
	 */
	[[nodiscard]] constexpr split_options operator|(const split_options_bits opt0, const split_options_bits opt1) noexcept {
		return mstd::operator|(opt0, opt1);
	}
} // namespace pcre2cpp

/// @}
#endif // _PCRE2CPP_MATCH_OPTIONS_HPP_
