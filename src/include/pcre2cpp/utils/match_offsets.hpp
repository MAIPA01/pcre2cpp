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
#ifndef _PCRE2CPP_MATCH_OFFSETS_HPP_
#define _PCRE2CPP_MATCH_OFFSETS_HPP_

#include <pcre2cpp/config.hpp>

#include <pcre2cpp/types.hpp>
#include <pcre2cpp/utils/pattern_data.hpp>
#include <pcre2cpp/utils/pcre2_data.hpp>

#include <cstddef>
#include <memory>
#include <vector>

/**
 * @defgroup pcre2cpp_utils_match_offsets match_offsets
 * @ingroup pcre2cpp_utils
 * @brief Offsets of matches shared by match results (<pcre2cpp/utils/match_offsets.hpp>).
 * @{
 */
namespace pcre2cpp::utils {
	/**
	 * @brief Offsets of one or more matches of one text: the results of basic_regex::match and match_all refer to it.
	 * @details One block for all matches of match_all, so a result costs only a std::shared_ptr. Every match has 2 offsets
	 * for every pair (the whole match and the groups) and the start character (pcre2_get_startchar); the marks
	 * (pcre2_get_mark) are kept only when a match has a mark.
	 * @tparam Utf UTF type
	 */
	template<utf_type Utf>
	struct basic_match_offsets {
		/// @brief Code unit type of PCRE2.
		using uchar_type	   = typename pcre2_data<Utf>::uchar_type;
		/// @brief String view type of the UTF type.
		using string_view_type = typename pcre2_data<Utf>::string_view_type;

		/// @brief Searched text.
		string_view_type text;
		/// @brief Search offset.
		size_t search_offset = 0;

		/// @brief Compiled pattern (named groups, marks point into it).
		std::shared_ptr<const basic_pattern_data<Utf>> pattern;
		/// @brief Pairs of offsets of a match (the whole match and the groups).
		size_t pairs = 1;
		/// @brief Offsets of all matches (stride() values for every match).
		std::vector<size_t> offsets;
		/// @brief Marks of the matches (empty when no match has a mark).
		std::vector<const uchar_type*> marks;

		/// @brief Returns the number of values of one match.
		[[nodiscard]] size_t stride() const noexcept { return (2 * pairs) + 1; }

		/// @brief Returns the number of matches.
		[[nodiscard]] size_t size() const noexcept { return offsets.size() / stride(); }

		/// @brief Returns the offsets of a match.
		[[nodiscard]] const size_t* get(const size_t idx) const noexcept { return offsets.data() + (idx * stride()); }

		/// @brief Returns the mark of a match (nullptr without mark).
		[[nodiscard]] const uchar_type* get_mark(const size_t idx) const noexcept {
			return idx < marks.size() ? marks[idx] : nullptr;
		}

		/// @brief Removes all matches and sets the pattern, the text and the search offset.
		void reset(std::shared_ptr<const basic_pattern_data<Utf>> new_pattern, const size_t new_pairs,
		  const string_view_type new_text, const size_t new_search_offset) noexcept {
			pattern		  = std::move(new_pattern);
			pairs		  = new_pairs;
			text		  = new_text;
			search_offset = new_search_offset;
			offsets.clear();
			marks.clear();
		}

		/**
		 * @brief Adds a match.
		 * @param ovector offsets of PCRE2 (2 * pairs)
		 * @param start_char offset of the start character
		 * @param mark mark of the match (nullptr without mark)
		 */
		void append(const size_t* const ovector, const size_t start_char, const uchar_type* const mark) {
			const size_t idx = size();
				for (size_t i = 0; i != 2 * pairs; ++i) { offsets.push_back(ovector[i]); }
			offsets.push_back(start_char);
				if (mark != nullptr) {
					marks.resize(idx, nullptr);
					marks.push_back(mark);
				}
		}
	};
} // namespace pcre2cpp::utils

/// @}
#endif // _PCRE2CPP_MATCH_OFFSETS_HPP_
