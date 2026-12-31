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
#ifndef _PCRE2CPP_CALLOUT_HPP_
#define _PCRE2CPP_CALLOUT_HPP_

#include <pcre2cpp/config.hpp>

#include <pcre2cpp/types.hpp>
#include <pcre2cpp/utils/pcre2_data.hpp>
#include <pcre2cpp/utils/ranges.hpp>

#include <mstd/flags.hpp>

#include <pcre2.h>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <string_view>

/**
 * @defgroup pcre2cpp_match_callout callout
 * @ingroup pcre2cpp_match
 * @brief Data of callouts: (?C) in a pattern during a match and the callouts of a substitution
 * (<pcre2cpp/match/callout.hpp>).
 * @details A callout function returns an int: 0 continues the match, a positive value fails the match at the current
 * point (other possibilities are still tried), PCRE2_ERROR_NOMATCH abandons the match, a value less than or equal to
 * PCRE2_ERROR_CALLOUT_MAX (-1000) abandons it with this error code, any other negative value with
 * error_codes::Callout (PCRE2 older than 10.50: every negative value is the error code). A substitution callout returns
 * 0 to accept the replacement, a positive value to keep the matched text instead and a negative value to keep the
 * matched text and stop (the rest of the text is copied).
 * @{
 */
namespace pcre2cpp {
	/// @brief Flags of a callout during a match (basic_callout_block::get_flags), combined into callout_flags with operator|.
	// uint32_t like the callout flags of PCRE2
	enum class callout_flags_bits : uint32_t { // NOLINT(performance-enum-size)
		/// @brief No flags
		None	   = 0u,
		/// @brief The first callout after a new start of the match (bumpalong), not with JIT
		StartMatch = PCRE2_CALLOUT_STARTMATCH,
		/// @brief The first callout after a backtrack, not with JIT
		Backtrack  = PCRE2_CALLOUT_BACKTRACK,
		/// @brief Every value of the enum (all bits which have a name, e.g. to check or to iterate them).
		All		   = StartMatch | Backtrack
	};

	/// @brief Returns the name of the value ("UNKNOWN" for a value without a name, e.g. more than one flag).
	[[nodiscard]] constexpr std::string_view to_string(const callout_flags_bits value) noexcept {
			switch (value) {
			case callout_flags_bits::None:		 return "None";
			case callout_flags_bits::StartMatch: return "StartMatch";
			case callout_flags_bits::Backtrack:	 return "Backtrack";
			case callout_flags_bits::All:		 return "All";
			}
		return "UNKNOWN";
	}

	/// @brief Set of callout flags (mstd::flags of callout_flags_bits).
	using callout_flags = mstd::flags<callout_flags_bits>;

	MSTD_FLAGS_OPERATORS(callout_flags_bits)

	/**
	 * @brief Data of a callout during a match (only valid in the callout function, see basic_match_context::set_callout).
	 * @details Offsets are global (from the beginning of the text) in code units of the UTF type. Groups have the
	 * indexes of match results: 0 is the first group, not the whole match.
	 * @tparam Utf UTF type
	 */
	template<utf_type Utf>
	class basic_callout_block
		: public utils::sub_results_access<basic_callout_block<Utf>, typename utils::pcre2_data<Utf>::string_view_type> {
	public:
		/// @brief String view type of the UTF type.
		using string_view_type = typename utils::pcre2_data<Utf>::string_view_type;
		/// @brief Callout block of PCRE2.
		using native_type	   = typename utils::pcre2_data<Utf>::callout_block_type;

	private:
		using _char_type = typename utils::pcre2_data<Utf>::string_char_type;

		/// @brief Callout block of PCRE2.
		const native_type* _block;

		/// @brief String view of a PCRE2 string (empty for nullptr).
		[[nodiscard]] static string_view_type _view(const void* const data, const size_t size) noexcept {
				if (data == nullptr) { return string_view_type(); }
			return string_view_type(static_cast<const _char_type*>(data), size);
		}

		friend struct utils::sub_results_access<basic_callout_block, string_view_type>;

		/// @brief Returns the offsets of the pairs (the first pair is not set).
		[[nodiscard]] const size_t* _group_offsets() const noexcept { return _block->offset_vector; }

		/// @brief Returns the number of the pairs (with the groups set before the callout).
		[[nodiscard]] size_t _group_pairs() const noexcept { return _block->capture_top; }

		/// @brief Returns the text.
		[[nodiscard]] string_view_type _group_text() const noexcept { return get_subject(); }

	public:
		/**
		 * @brief Data of a callout block of PCRE2.
		 * @param block callout block of PCRE2
		 */
		explicit basic_callout_block(const native_type& block) noexcept : _block(&block) {}

		/// @brief Returns the callout block of PCRE2.
		[[nodiscard]] const native_type& get_native() const noexcept { return *_block; }

		/// @brief Returns the number of the callout ((?Cn), 0 for a callout with a string, 255 for automatic callouts).
		[[nodiscard]] uint32_t get_callout_number() const noexcept { return _block->callout_number; }

		/// @brief Returns the string of the callout ((?C"text"), empty for a numbered callout).
		[[nodiscard]] string_view_type get_callout_string() const noexcept {
			return _view(_block->callout_string, _block->callout_string_length);
		}

		/// @brief Returns the offset of the string of the callout in the pattern (0 for a numbered callout).
		[[nodiscard]] size_t get_callout_string_offset() const noexcept { return _block->callout_string_offset; }

		/// @brief Returns the text being matched.
		[[nodiscard]] string_view_type get_subject() const noexcept { return _view(_block->subject, _block->subject_length); }

		/// @brief Returns the offset where the current match attempt started.
		[[nodiscard]] size_t get_start_match() const noexcept { return _block->start_match; }

		/// @brief Returns the current offset in the text.
		[[nodiscard]] size_t get_current_position() const noexcept { return _block->current_position; }

		/// @brief Returns the offset of the next item of the pattern.
		[[nodiscard]] size_t get_pattern_position() const noexcept { return _block->pattern_position; }

		/// @brief Returns the length of the next item of the pattern.
		[[nodiscard]] size_t get_next_item_length() const noexcept { return _block->next_item_length; }

		/// @brief Returns the number of the highest group set so far plus one (1 when no group is set).
		[[nodiscard]] uint32_t get_capture_top() const noexcept { return _block->capture_top; }

		/// @brief Returns the number of the most recently closed group (0 when no group was closed).
		[[nodiscard]] uint32_t get_capture_last() const noexcept { return _block->capture_last; }

		/// @brief Returns the name of the most recent (*MARK) (empty when there is none).
		[[nodiscard]] string_view_type get_mark() const noexcept {
				if (_block->mark == nullptr) { return string_view_type(); }
			return string_view_type(reinterpret_cast<const _char_type*>(_block->mark));
		}

		/// @brief Returns the flags of the callout.
		[[nodiscard]] callout_flags get_flags() const noexcept {
			return callout_flags(static_cast<callout_flags_bits>(_block->callout_flags));
		}
	};

	/// @brief basic_callout_block for the default UTF type (also u8callout_block, u16callout_block and
	/// u32callout_block).
	_PCRE2CPP_UTF_ALIASES(basic_callout_block, callout_block);

	/**
	 * @brief A callout of a compiled pattern (basic_regex::get_callouts).
	 * @tparam Utf UTF type
	 */
	template<utf_type Utf>
	struct basic_callout_info {
		/// @brief String type of the UTF type.
		using string_type = typename utils::pcre2_data<Utf>::string_type;

		/// @brief Number of the callout (0 for a callout with a string).
		uint32_t callout_number;
		/// @brief String of the callout (empty for a numbered callout).
		string_type callout_string;
		/// @brief Offset of the string of the callout in the pattern (0 for a numbered callout).
		size_t callout_string_offset;
		/// @brief Offset of the next item of the pattern.
		size_t pattern_position;
		/// @brief Length of the next item of the pattern.
		size_t next_item_length;
	};

	/// @brief basic_callout_info for the default UTF type (also u8callout_info, u16callout_info and u32callout_info).
	_PCRE2CPP_UTF_ALIASES(basic_callout_info, callout_info);

	/**
	 * @brief Data of a callout of a substitution, called after every replacement (only valid in the callout function,
	 * see basic_match_context::set_substitute_callout).
	 * @details Offsets are global (from the beginning of the text) in code units of the UTF type.
	 * @tparam Utf UTF type
	 */
	template<utf_type Utf>
	class basic_substitute_callout_block : public utils::sub_results_access<basic_substitute_callout_block<Utf>,
											 typename utils::pcre2_data<Utf>::string_view_type> {
	public:
		/// @brief String view type of the UTF type.
		using string_view_type = typename utils::pcre2_data<Utf>::string_view_type;
		/// @brief Substitute callout block of PCRE2.
		using native_type	   = typename utils::pcre2_data<Utf>::substitute_callout_block_type;

	private:
		using _char_type = typename utils::pcre2_data<Utf>::string_char_type;

		/// @brief Substitute callout block of PCRE2.
		const native_type* _block;
		/// @brief Length of the text.
		size_t _subject_length;

		friend struct utils::sub_results_access<basic_substitute_callout_block, string_view_type>;

		/// @brief Returns the offsets of the pairs (the first pair is the replaced match).
		[[nodiscard]] const size_t* _group_offsets() const noexcept { return _block->ovector; }

		/// @brief Returns the number of the pairs (with the groups which were set).
		[[nodiscard]] size_t _group_pairs() const noexcept { return _block->oveccount; }

		/// @brief Returns the text.
		[[nodiscard]] string_view_type _group_text() const noexcept { return get_input(); }

	public:
		/**
		 * @brief Data of a substitute callout block of PCRE2.
		 * @param block substitute callout block of PCRE2
		 * @param subject_length length of the text
		 */
		basic_substitute_callout_block(const native_type& block, const size_t subject_length) noexcept
			: _block(&block), _subject_length(subject_length) {}

		/// @brief Returns the substitute callout block of PCRE2.
		[[nodiscard]] const native_type& get_native() const noexcept { return *_block; }

		/// @brief Returns the text of the substitution.
		[[nodiscard]] string_view_type get_input() const noexcept {
			return string_view_type(reinterpret_cast<const _char_type*>(_block->input), _subject_length);
		}

		/// @brief Returns the output so far (it ends with the replacement).
		[[nodiscard]] string_view_type get_output() const noexcept {
			return string_view_type(reinterpret_cast<const _char_type*>(_block->output), _block->output_offsets[1]);
		}

		/// @brief Returns the replacement which was just inserted into the output.
		[[nodiscard]] string_view_type get_replacement() const noexcept { return get_output().substr(_block->output_offsets[0]); }

		/// @brief Returns the offset of the replacement in the output.
		[[nodiscard]] size_t get_replacement_offset() const noexcept { return _block->output_offsets[0]; }

		/// @brief Returns the number of the substitution (1 for the first one).
		[[nodiscard]] uint32_t get_substitution_number() const noexcept { return _block->subscount; }

		/// @brief Returns the offset of the replaced match from the beginning of the text.
		[[nodiscard]] size_t get_result_global_offset() const noexcept { return _block->ovector[0]; }

		/// @brief Returns the replaced match.
		[[nodiscard]] string_view_type get_result_value() const noexcept {
			const size_t start = _block->ovector[0];
			const size_t end   = _block->ovector[1];
			return get_input().substr(start, end < start ? 0 : end - start);
		}
	};

	/// @brief basic_substitute_callout_block for the default UTF type (also u8substitute_callout_block,
	/// u16substitute_callout_block and u32substitute_callout_block).
	_PCRE2CPP_UTF_ALIASES(basic_substitute_callout_block, substitute_callout_block);
} // namespace pcre2cpp

/// @}
#endif // _PCRE2CPP_CALLOUT_HPP_
