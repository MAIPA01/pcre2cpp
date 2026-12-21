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
#pragma once
#ifndef _PCRE2CPP_MATCH_RANGE_HPP_
#define _PCRE2CPP_MATCH_RANGE_HPP_

#include <pcre2cpp/config.hpp>

#include <pcre2cpp/match/match_error_codes.hpp>
#include <pcre2cpp/match/match_options.hpp>
#include <pcre2cpp/match/match_result.hpp>
#include <pcre2cpp/regex/regex.hpp>
#include <pcre2cpp/types.hpp>
#include <pcre2cpp/utils/match_offsets.hpp>
#include <pcre2cpp/utils/pcre2_data.hpp>

#include <pcre2.h>

#include <cstddef>
#include <cstdint>
#include <iterator>
#include <memory>
#include <utility>

#if _PCRE2CPP_HAS_CXX20
#include <ranges>
#endif

/**
 * @defgroup pcre2cpp_match_match_range match_range
 * @ingroup pcre2cpp_match
 * @brief Lazy ranges of matches and of the parts of a split text (<pcre2cpp/match/match_range.hpp>).
 * @{
 */

namespace pcre2cpp {
	namespace utils {
#if _PCRE2CPP_HAS_CXX20
		/// @brief End of a lazy range.
		using range_sentinel = std::default_sentinel_t;

		/// @brief Base of a lazy range (a std::ranges::view since C++20).
		template<class Range>
		using range_base = std::ranges::view_interface<Range>;
#else
		/// @brief End of a lazy range.
		struct range_sentinel {};

		/// @brief Base of a lazy range (a std::ranges::view since C++20).
		template<class Range>
		struct range_base {};
#endif

		/**
		 * @brief Input iterator of a lazy range: the range keeps the current value and searches the next one.
		 * @tparam Range range with _current, _done and _advance()
		 * @tparam Value value type
		 */
		template<class Range, class Value>
		class range_iterator {
			/// @brief Iterated range (nullptr: the end).
			Range* _range = nullptr;

		public:
			/// @brief Single pass iterator.
			using iterator_category	  = std::input_iterator_tag;
			/// @brief Value of the range.
			using value_type		  = Value;
			/// @brief Difference of iterators.
			using difference_type	  = std::ptrdiff_t;
			/// @brief Reference to the current value.
			using reference			  = const Value&;
			/// @brief Pointer to the current value.
			using pointer			  = const Value*;

			/// @brief End iterator.
			range_iterator() noexcept = default;

			/// @brief Iterator of a range.
			explicit range_iterator(Range* const range) noexcept : _range(range) {}

			/// @brief Returns the current value (valid until the iterator is advanced).
			[[nodiscard]] reference operator*() const noexcept { return _range->_current; }

			/// @brief Returns the current value (valid until the iterator is advanced).
			[[nodiscard]] pointer operator->() const noexcept { return &_range->_current; }

			/// @brief Searches the next value.
			range_iterator& operator++() {
				_range->_advance();
				return *this;
			}

			/// @brief Searches the next value.
			void operator++(int) { ++*this; }

			/// @brief Returns true at the end of the range.
			[[nodiscard]] friend bool operator==(const range_iterator& iterator, range_sentinel /*end*/) noexcept {
				return iterator._range == nullptr || iterator._range->_done;
			}

			/// @brief Returns true for two ends or two iterators of the same range (it is iterated once).
			[[nodiscard]] friend bool operator==(const range_iterator& left, const range_iterator& right) noexcept {
				const bool left_end = left == range_sentinel();
				return left_end == (right == range_sentinel()) && (left_end || left._range == right._range);
			}

#if !_PCRE2CPP_HAS_CXX20
			/// @brief Returns true for iterators of different positions.
			[[nodiscard]] friend bool operator!=(const range_iterator& left, const range_iterator& right) noexcept {
				return !(left == right);
			}

			/// @brief Returns true at the end of the range.
			[[nodiscard]] friend bool operator==(range_sentinel end, const range_iterator& iterator) noexcept {
				return iterator == end;
			}

			/// @brief Returns true before the end of the range.
			[[nodiscard]] friend bool operator!=(const range_iterator& iterator, range_sentinel end) noexcept {
				return !(iterator == end);
			}

			/// @brief Returns true before the end of the range.
			[[nodiscard]] friend bool operator!=(range_sentinel end, const range_iterator& iterator) noexcept {
				return !(iterator == end);
			}
#endif
		};
	} // namespace utils

	/**
	 * @brief Lazy range of all matches of a text (basic_regex::matches): a match is searched when the range is advanced.
	 * @details The current result is read from the match data of the range (nothing is copied, the start character and
	 * the mark are read only when they are asked for). A copy of the current result keeps its value: the next match then
	 * gets new match data. The regex and the text have to outlive the range, the iterators refer to the range.
	 * @tparam Utf UTF type
	 */
	template<utf_type Utf>
	class basic_match_range : public utils::range_base<basic_match_range<Utf>> {
	public:
		/// @brief Regex type.
		using regex_type		= basic_regex<Utf>;
		/// @brief Match result type.
		using match_result_type = basic_match_result<Utf>;
		/// @brief String view type of the UTF type.
		using string_view_type	= typename utils::pcre2_data<Utf>::string_view_type;
		/// @brief Iterator of the matches.
		using iterator			= utils::range_iterator<basic_match_range, match_result_type>;
		/// @brief End of the matches.
		using sentinel			= utils::range_sentinel;

	private:
		friend class basic_regex<Utf>;
		friend class basic_split_range<Utf>;
		friend iterator;
		using _offsets_type		 = utils::basic_match_offsets<Utf>;

		/// @brief Searching regex.
		const regex_type* _regex = nullptr;
		/// @brief Searched text.
		string_view_type _text;
		/// @brief Offset where the search started.
		size_t _search_offset	 = 0;
		/// @brief Offset of the next search.
		size_t _offset			 = 0;
		/// @brief Match options.
		uint32_t _options		 = 0;
		/// @brief Options of the next search (pcre2_next_match).
		uint32_t _next_options	 = 0;
		/// @brief Error which ended the search (None: no more matches).
		match_error_codes _error = match_error_codes::None;
		/// @brief True after the first search.
		bool _started			 = false;
		/// @brief True at the end.
		bool _done				 = false;
		/// @brief Current match.
		match_result_type _current;

		/// @brief Range of the matches of a regex.
		basic_match_range(const regex_type& regex, const string_view_type text, const size_t offset,
		  const uint32_t options) noexcept
			: _regex(&regex), _text(text), _search_offset(offset), _offset(offset), _options(options) {}

		/// @brief Ends the search with an error (None: no more matches).
		void _finish(const match_error_codes error) noexcept {
			_done  = true;
			_error = error;
		}

		/// @brief Searches the next match.
		void _advance() {
				if (_done) { return; }
			_offsets_type* block = _current._offsets.get();
				if (_started) {
						if (!regex_type::_next(block->ovector, block->match_data.get(), _offset, _next_options)) {
							_finish(match_error_codes::None);
							return;
						}
					// the next matches need not check the UTF again (it also allows the JIT fast path)
					_options |= PCRE2_NO_UTF_CHECK;
				}
			_started = true;

				if (block == nullptr || _current._offsets.use_count() != 1) {
					auto offsets = std::make_shared<_offsets_type>();
					offsets->reset(_regex->_pattern, _text, _search_offset, _options);
						if (!offsets->make_live()) {
							_finish(match_error_codes::NoMemory);
							return;
						}
					block	 = offsets.get();
					_current = match_result_type(std::move(offsets), 0);
				}

			block->live_offset	 = _offset;
			block->live_options	 = _options | _next_options;
			const int match_code = _regex->_match(_text, _offset, block->live_options, block->match_data.get());
				if (match_code < 0) {
					_finish(match_code == PCRE2_ERROR_NOMATCH ? match_error_codes::None :
																static_cast<match_error_codes>(match_code));
				}
				// \K in a lookahead can set the start after the end: such a match has no value
				else if (block->ovector[1] < block->ovector[0]) { _finish(match_error_codes::None); }
			_regex->_rethrow_callout_exception();
		}

	public:
		/// @brief Empty range.
		basic_match_range() noexcept = default;

		/// @brief Searches the first match and returns the iterator of the matches (the range is iterated once).
		[[nodiscard]] iterator begin() {
				if (!_started) {
						if (_regex == nullptr || !_regex->is_valid()) { _finish(match_error_codes::Null); }
						else { _advance(); }
				}
			return iterator(this);
		}

		/// @brief Returns the end of the matches.
		[[nodiscard]] sentinel end() const noexcept { return {}; }

		/// @brief Returns the error which ended the search (match_error_codes::None: there are no more matches).
		[[nodiscard]] match_error_codes get_error_code() const noexcept { return _error; }
	};

	/**
	 * @brief Lazy range of the parts of a text between the matches (basic_regex::split), like re.split of Python.
	 * @details A match at the start or at the end gives an empty part, an empty match splits too. With a maximum number
	 * of splits the rest of the text is the last part, split_options_bits::KeepGroups adds the groups of the separators
	 * and split_options_bits::SkipEmpty skips the empty parts. The regex and the text have to outlive the range.
	 * @tparam Utf UTF type
	 */
	template<utf_type Utf>
	class basic_split_range : public utils::range_base<basic_split_range<Utf>> {
	public:
		/// @brief String view type of the UTF type.
		using string_view_type = typename utils::pcre2_data<Utf>::string_view_type;
		/// @brief Iterator of the parts.
		using iterator		   = utils::range_iterator<basic_split_range, string_view_type>;
		/// @brief End of the parts.
		using sentinel		   = utils::range_sentinel;

	private:
		friend class basic_regex<Utf>;
		friend iterator;

		/// @brief Matches of the separator.
		basic_match_range<Utf> _matches;
		/// @brief Current match.
		typename basic_match_range<Utf>::iterator _match;
		/// @brief Maximum number of splits (0: no limit).
		size_t _max_splits = 0;
		/// @brief Number of the separators used.
		size_t _splits	   = 0;
		/// @brief Offset of the next part.
		size_t _position   = 0;
		/// @brief Index of the next group of the current separator (KeepGroups).
		size_t _group	   = 0;
		/// @brief Split options.
		uint32_t _options  = 0;
		/// @brief True after the first part.
		bool _started	   = false;
		/// @brief True while the groups of the current separator are the parts.
		bool _in_groups	   = false;
		/// @brief True when the last part is the current one.
		bool _last		   = false;
		/// @brief True at the end.
		bool _done		   = false;
		/// @brief Current part.
		string_view_type _current;

		/// @brief Range of the parts between the matches.
		basic_split_range(basic_match_range<Utf> matches, const size_t max_splits, const split_options options) noexcept
			: _matches(std::move(matches)), _max_splits(max_splits), _options(options.value()) {}

		/// @brief Moves to the next separator.
		void _next_separator() {
			_in_groups = false;
			++_splits;
			++_match;
		}

		/// @brief Moves to the next part (also an empty one).
		void _step() {
				if (_last) {
					_done = true;
					return;
				}
				if (!_started) {
					_started = true;
					_match	 = _matches.begin();
						// no parts without a regex
						if (_matches.get_error_code() == match_error_codes::Null) {
							_done = true;
							return;
						}
				}
				if (_in_groups) {
						if (_group < _match->get_sub_results_count()) {
							_current = _match->get_sub_result_value(_group++);
							return;
						}
					_next_separator();
				}
			const string_view_type text = _matches._text;
				if (_match == _matches.end() || (_max_splits != 0 && _splits == _max_splits)) {
					_current = text.substr(_position);
					_last	 = true;
					return;
				}
			const size_t start = _match->get_result_global_offset();
			_current		   = text.substr(_position, start - _position);
			_position		   = start + _match->get_result_size();
				if ((_options & static_cast<uint32_t>(split_options_bits::KeepGroups)) != 0) {
					_in_groups = true;
					_group	   = 0;
				}
				else { _next_separator(); }
		}

		/// @brief Moves to the next part (SkipEmpty skips the empty ones).
		void _advance() {
			const bool skip_empty = (_options & static_cast<uint32_t>(split_options_bits::SkipEmpty)) != 0;
				do { _step(); } while (skip_empty && !_done && _current.empty());
		}

	public:
		/// @brief Empty range.
		basic_split_range() noexcept = default;

		/// @brief Finds the first part and returns the iterator of the parts (the range is iterated once).
		[[nodiscard]] iterator begin() {
				if (!_started) { _advance(); }
			return iterator(this);
		}

		/// @brief Returns the end of the parts.
		[[nodiscard]] sentinel end() const noexcept { return {}; }

		/// @brief Returns the error which ended the search of the separator (match_error_codes::None without error).
		[[nodiscard]] match_error_codes get_error_code() const noexcept { return _matches.get_error_code(); }
	};

#if _PCRE2CPP_HAS_UTF8
	/// @brief basic_match_range for UTF-8.
	using u8match_range = basic_match_range<utf_type::Utf8>;
	/// @brief basic_split_range for UTF-8.
	using u8split_range = basic_split_range<utf_type::Utf8>;
#endif
#if _PCRE2CPP_HAS_UTF16
	/// @brief basic_match_range for UTF-16.
	using u16match_range = basic_match_range<utf_type::Utf16>;
	/// @brief basic_split_range for UTF-16.
	using u16split_range = basic_split_range<utf_type::Utf16>;
#endif
#if _PCRE2CPP_HAS_UTF32
	/// @brief basic_match_range for UTF-32.
	using u32match_range = basic_match_range<utf_type::Utf32>;
	/// @brief basic_split_range for UTF-32.
	using u32split_range = basic_split_range<utf_type::Utf32>;
#endif
	/// @brief basic_match_range for the default UTF type.
	using match_range = basic_match_range<DefaultUtfType>;
	/// @brief basic_split_range for the default UTF type.
	using split_range = basic_split_range<DefaultUtfType>;
} // namespace pcre2cpp

/// @}

#endif // _PCRE2CPP_MATCH_RANGE_HPP_
