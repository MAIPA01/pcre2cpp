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
#include <pcre2cpp/utils/thread_object.hpp>

#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

/**
 * @defgroup pcre2cpp_utils_match_offsets match_offsets
 * @ingroup pcre2cpp_utils
 * @brief Match data of PCRE2: the match data of a thread, the offsets shared by match results and the state of DFA
 * matches (<pcre2cpp/utils/match_offsets.hpp>).
 * @{
 */

namespace pcre2cpp::utils {
	/// @brief Deleter of PCRE2 match data.
	template<utf_type Utf>
	struct match_data_deleter {
		/// @brief Frees the match data.
		void operator()(typename pcre2_data<Utf>::match_data_type* const match_data) const noexcept {
			pcre2_data<Utf>::match_data_free(match_data);
		}
	};

	/// @brief Owned PCRE2 match data.
	template<utf_type Utf>
	using match_data_ptr = std::unique_ptr<typename pcre2_data<Utf>::match_data_type, match_data_deleter<Utf>>;

	/// @brief Creates match data with the allocator of the pattern (nullptr when it cannot be allocated).
	template<utf_type Utf>
	[[nodiscard]] match_data_ptr<Utf> create_match_data(const basic_pattern_data<Utf>& pattern, const uint32_t pairs) {
		match_data_ptr<Utf> match_data(pcre2_data<Utf>::match_data_create(pairs,
		  pattern.get_general_context().template get_native<Utf>()));
		rethrow_pending_exception();
		return match_data;
	}

	/**
	 * @brief Match data for one call of a regex (a match whose result copies the offsets, match_all, substitute).
	 * @details With the allocator of PCRE2 every thread reuses one match data (PCRE2 keeps the memory of the interpreter
	 * in it, at least 20 KiB), so a call does not allocate and a regex can be used by many threads. A pattern with a
	 * custom allocator, or a nested call on the same thread (a match in a callout), gets its own match data.
	 * @tparam Utf UTF type
	 */
	template<utf_type Utf>
	class basic_match_scratch {
		/// @brief Match data of the thread.
		struct _slot {
			/// @brief Match data (nullptr before the first call).
			match_data_ptr<Utf> data;
			/// @brief Pairs of offsets of the match data.
			uint32_t pairs		 = 0;
			/// @brief True while a call uses the match data.
			bool busy			 = false;
			/// @brief The match data is freed when the call ends (release during a call).
			bool release_pending = false;
			/// @brief Workspace of DFA matches.
			std::vector<int> workspace;
		};

		/// @brief Returns the match data of this thread.
		[[nodiscard]] static _slot& _thread_slot() noexcept { return thread_object<_slot>(); }

		/// @brief Own match data (a custom allocator or a nested call).
		match_data_ptr<Utf> _own;
		/// @brief Own workspace of DFA matches.
		std::vector<int> _own_workspace;
		/// @brief Used slot of the thread (nullptr for own match data).
		_slot* _slot_ptr = nullptr;

	public:
		/**
		 * @brief Takes the match data of the thread or creates own match data.
		 * @param pattern compiled pattern
		 * @param pairs needed pairs of offsets
		 */
		basic_match_scratch(const basic_pattern_data<Utf>& pattern, const uint32_t pairs) {
				if (pattern.get_general_context().is_default()) {
					_slot& slot = _thread_slot();
						if (!slot.busy) {
								if (slot.pairs < pairs) {
									slot.data.reset(pcre2_data<Utf>::match_data_create(pairs, nullptr));
									slot.pairs = slot.data != nullptr ? pairs : 0;
								}
								if (slot.data != nullptr) {
									slot.busy = true;
									_slot_ptr = &slot;
									return;
								}
						}
				}
			_own = create_match_data(pattern, pairs);
		}

		basic_match_scratch(const basic_match_scratch&)			   = delete;
		basic_match_scratch(basic_match_scratch&&)				   = delete;
		basic_match_scratch& operator=(const basic_match_scratch&) = delete;
		basic_match_scratch& operator=(basic_match_scratch&&)	   = delete;

		/// @brief Gives the match data of the thread back.
		~basic_match_scratch() noexcept {
				if (_slot_ptr == nullptr) { return; }
			_slot_ptr->busy = false;
				if (_slot_ptr->release_pending) { release(); }
		}

		/// @brief Frees the match data of this thread (after the call which uses it when it is called during the call).
		static void release() noexcept {
			_slot& slot = _thread_slot();
				if (slot.busy) {
					slot.release_pending = true;
					return;
				}
			slot.release_pending = false;
			slot.data.reset();
			slot.pairs = 0;
			std::vector<int>().swap(slot.workspace);
		}

		/// @brief Returns the size of the heap memory of the interpreter in the match data of this thread.
		[[nodiscard]] static size_t get_heap_frames_size() noexcept {
			const _slot& slot = _thread_slot();
			return slot.data != nullptr ? pcre2_data<Utf>::get_match_data_heapframes_size(slot.data.get()) : 0;
		}

		/// @brief Returns the workspace of DFA matches (empty before the first DFA match).
		[[nodiscard]] std::vector<int>& get_workspace() noexcept {
			return _slot_ptr != nullptr ? _slot_ptr->workspace : _own_workspace;
		}

		/// @brief Returns the match data (nullptr when it could not be allocated).
		[[nodiscard]] typename pcre2_data<Utf>::match_data_type* get() const noexcept {
			return _slot_ptr != nullptr ? _slot_ptr->data.get() : _own.get();
		}
	};

	/**
	 * @brief Matches of one text: the results of basic_regex::match, match_all and matches refer to it.
	 * @details Copied matches (match, match_all): every match has 2 offsets for every pair (the whole match and the
	 * groups), the start character (pcre2_get_startchar) and the offset and the options of its search (substitute with
	 * a match searches it again); the marks (pcre2_get_mark) are kept only when a match has a mark. A live match
	 * (matches): the one match is read from the own match data, nothing is copied.
	 * @tparam Utf UTF type
	 */
	template<utf_type Utf>
	struct basic_match_offsets {
		/// @brief Code unit type of PCRE2.
		using uchar_type	   = typename pcre2_data<Utf>::uchar_type;
		/// @brief String view type of the UTF type.
		using string_view_type = typename pcre2_data<Utf>::string_view_type;

		/// @brief Compiled pattern (named groups, marks point into it, it owns the allocator of the match data).
		std::shared_ptr<const basic_pattern_data<Utf>> pattern;
		/// @brief Live match data (nullptr for copied matches).
		match_data_ptr<Utf> match_data;
		/// @brief Offsets of the live match data.
		const size_t* ovector = nullptr;
		/// @brief Searched text.
		string_view_type text;
		/// @brief Search offset.
		size_t search_offset  = 0;
		/// @brief Offset of the search of the live match.
		size_t live_offset	  = 0;
		/// @brief Match options of the search of the live match.
		uint32_t live_options = 0;
		/// @brief Pairs of offsets of a match (the whole match and the groups).
		size_t pairs		  = 1;
		/// @brief Offsets of the copied matches (stride() values for every match: the pairs, the start character, the
		/// offset and the options of the search).
		std::vector<size_t> offsets;
		/// @brief Marks of the copied matches (empty when no match has a mark).
		std::vector<const uchar_type*> marks;

		/// @brief Returns the number of values of one copied match.
		[[nodiscard]] size_t stride() const noexcept { return (2 * pairs) + 3; }

		/// @brief Returns the number of matches.
		[[nodiscard]] size_t size() const noexcept { return match_data != nullptr ? 1 : offsets.size() / stride(); }

		/// @brief Returns the offsets of a match.
		[[nodiscard]] const size_t* get(const size_t idx) const noexcept {
			return match_data != nullptr ? ovector : offsets.data() + (idx * stride());
		}

		/// @brief Returns the offset of the start character of a match.
		[[nodiscard]] size_t get_start_char(const size_t idx) const noexcept {
			return match_data != nullptr ? pcre2_data<Utf>::get_startchar(match_data.get()) : get(idx)[2 * pairs];
		}

		/// @brief Returns the offset and the options of the search of a match.
		[[nodiscard]] std::pair<size_t, uint32_t> get_search(const size_t idx) const noexcept {
				if (match_data != nullptr) { return { live_offset, live_options }; }
			const size_t* const values = get(idx) + (2 * pairs);
			return { values[1], static_cast<uint32_t>(values[2]) };
		}

		/// @brief Returns the mark of a match (nullptr without mark).
		[[nodiscard]] const uchar_type* get_mark(const size_t idx) const noexcept {
				if (match_data != nullptr) { return pcre2_data<Utf>::get_mark(match_data.get()); }
			return idx < marks.size() ? marks[idx] : nullptr;
		}

		/// @brief Removes all copied matches and sets the pattern, the text and the search offset.
		void reset(std::shared_ptr<const basic_pattern_data<Utf>> new_pattern, const string_view_type new_text,
		  const size_t new_search_offset) noexcept {
			pairs		  = new_pattern->get_pairs();
			pattern		  = std::move(new_pattern);
			text		  = new_text;
			search_offset = new_search_offset;
			offsets.clear();
			marks.clear();
		}

		/// @brief Makes the matches live: creates own match data (false when it cannot be allocated).
		[[nodiscard]] bool make_live() {
				if (match_data == nullptr) {
					match_data = create_match_data(*pattern, static_cast<uint32_t>(pairs));
						if (match_data == nullptr) { return false; }
					ovector = pcre2_data<Utf>::get_ovector_ptr(match_data.get());
				}
			return true;
		}

		/**
		 * @brief Copies the match of match data.
		 * @param data match data after a successful match
		 * @param offset offset of the search
		 * @param search_options match options of the search
		 */
		void append(typename pcre2_data<Utf>::match_data_type* const data, const size_t offset, const uint32_t search_options) {
			const size_t idx		   = size();
			const size_t* const vector = pcre2_data<Utf>::get_ovector_ptr(data);
			offsets.insert(offsets.end(), vector, vector + (2 * pairs));
			offsets.push_back(pcre2_data<Utf>::get_startchar(data));
			offsets.push_back(offset);
			offsets.push_back(search_options);
				if (const uchar_type* const mark = pcre2_data<Utf>::get_mark(data)) {
					marks.resize(idx, nullptr);
					marks.push_back(mark);
				}
		}
	};

	/**
	 * @brief Match data and workspace of DFA matches (kept by a DFA result for dfa_match_options_bits::Restart).
	 * @tparam Utf UTF type
	 */
	template<utf_type Utf>
	struct basic_dfa_state {
		/// @brief Initial pairs of the match data.
		static constexpr uint32_t initial_pairs		   = 16;
		/// @brief Initial size of the workspace.
		static constexpr size_t initial_workspace_size = 1000;

		/// @brief Compiled pattern (it owns the allocator of the match data).
		std::shared_ptr<const basic_pattern_data<Utf>> pattern;
		/// @brief Match data (the matches, not the groups).
		match_data_ptr<Utf> match_data;
		/// @brief Pairs of the match data.
		uint32_t pairs			   = initial_pairs;
		/// @brief Workspace of the DFA algorithm.
		std::vector<int> workspace = std::vector<int>(initial_workspace_size);

		/// @brief Creates the state of a pattern (match_data is nullptr when it cannot be allocated).
		explicit basic_dfa_state(std::shared_ptr<const basic_pattern_data<Utf>> compiled)
			: pattern(std::move(compiled)), match_data(create_match_data(*pattern, initial_pairs)) {}

		/// @brief Creates match data with twice as many pairs (false when it cannot be allocated).
		[[nodiscard]] bool grow() {
			pairs *= 2;
			match_data = create_match_data(*pattern, pairs);
			return match_data != nullptr;
		}
	};
} // namespace pcre2cpp::utils

/// @}

#endif // _PCRE2CPP_MATCH_OFFSETS_HPP_
