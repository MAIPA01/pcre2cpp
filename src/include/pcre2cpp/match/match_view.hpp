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
#ifndef _PCRE2CPP_MATCH_VIEW_HPP_
#define _PCRE2CPP_MATCH_VIEW_HPP_

#include <pcre2cpp/config.hpp>

#include <pcre2cpp/exceptions/exceptions.hpp>
#include <pcre2cpp/match/match_result.hpp>
#include <pcre2cpp/types.hpp>
#include <pcre2cpp/utils/pattern_data.hpp>
#include <pcre2cpp/utils/pcre2_data.hpp>
#include <pcre2cpp/utils/string_utils.hpp>
#if _PCRE2CPP_HAS_ASSERTS
#include <pcre2cpp/utils/assert.hpp>
#endif

#include <pcre2.h>

#include <cstddef>
#include <iterator>
#include <limits>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

/**
 * @defgroup pcre2cpp_match_match_view match_view
 * @ingroup pcre2cpp_match
 * @brief Views of matches: no copies of the matched text (<pcre2cpp/match/match_view.hpp>).
 * @details A view refers to the searched text, so the text has to outlive it. Offsets are the same as in
 * basic_match_result (global, relative and in result offsets).
 * @{
 */
namespace pcre2cpp {
	/**
	 * @brief View of one match: the matched value and its groups are string views of the searched text.
	 * @details Created by basic_regex::for_each_match (valid only in the function) and by basic_match_views (valid while
	 * the views and the text exist). to_match_result() makes an owning copy. Functions taking the name of a group
	 * report an unknown name like basic_match_result (assert or basic_match_result_exception).
	 * @tparam Utf UTF type
	 */
	template<utf_type Utf>
	class basic_match_view {
	public:
		/// @brief Offset returned when there is no value.
		static constexpr size_t BadOffset = std::numeric_limits<size_t>::max();

		/// @brief String type of the UTF type.
		using string_type				  = typename utils::pcre2_data<Utf>::string_type;
		/// @brief String view type of the UTF type.
		using string_view_type			  = typename utils::pcre2_data<Utf>::string_view_type;
		/// @brief Owning result of a match.
		using match_result_type			  = basic_match_result<Utf>;

	private:
		friend class basic_regex<Utf>;
		friend class basic_match_views<Utf>;

		using _pattern_ptr = std::shared_ptr<const utils::basic_pattern_data<Utf>>;
#if _PCRE2CPP_HAS_EXCEPTIONS
		using _match_result_exception = basic_match_result_exception<Utf>;
#endif

		/// @brief Searched text.
		string_view_type _text;
		/// @brief Offsets of PCRE2 (pairs: the whole match and the groups).
		const size_t* _offsets;
		/// @brief Number of pairs.
		size_t _pairs;
		/// @brief Search offset.
		size_t _search_offset;
		/// @brief Compiled pattern (named groups).
		const _pattern_ptr* _pattern;

		/// @brief View of offsets of PCRE2.
		basic_match_view(const string_view_type text, const size_t* const offsets, const size_t pairs, const size_t search_offset,
		  const _pattern_ptr& pattern) noexcept
			: _text(text), _offsets(offsets), _pairs(pairs), _search_offset(search_offset), _pattern(&pattern) {}

		/// @brief Returns the end of the match (\K in a lookahead can set the start after the end).
		[[nodiscard]] size_t _match_end() const noexcept { return _offsets[1] < _offsets[0] ? _offsets[0] : _offsets[1]; }

		/// @brief Returns true when the group has a value (false for an index out of range).
		[[nodiscard]] bool _has_sub_value(const size_t idx) const noexcept {
				if (idx + 1 >= _pairs) { return false; }
			const size_t start = _offsets[2 * (idx + 1)];
			const size_t end   = _offsets[(2 * (idx + 1)) + 1];
			return start != PCRE2_UNSET && end != PCRE2_UNSET && start >= _offsets[0];
		}

		/// @brief Returns the index of the group with the name (BadOffset and assert or exception for an unknown name).
		[[nodiscard]] size_t _get_named_sub_result_idx(const string_view_type name) const _PCRE2CPP_NOEXCEPT {
			const auto& named_sub_values = (*_pattern)->get_named_sub_values();
			const auto found			 = named_sub_values.find(name);
				if (found == named_sub_values.end()) {
#if _PCRE2CPP_HAS_EXCEPTIONS
					using char_type = typename string_type::value_type;
					throw _match_result_exception(utils::widen_ascii<char_type>("Subexpression with provided name '") +
												  string_type(name) + utils::widen_ascii<char_type>("' not found"));
#else
					pcre2cpp_assert(false, "Subexpression with provided name '{}' not found", utils::to_utf8(name));
					return BadOffset;
#endif
				}
			return found->second;
		}

	public:
		/// @brief Returns the search offset.
		[[nodiscard]] size_t get_search_offset() const noexcept { return _search_offset; }

		/// @brief Returns the offset of the matched value from the beginning of the text.
		[[nodiscard]] size_t get_result_global_offset() const noexcept { return _offsets[0]; }

		/// @brief Returns the offset of the matched value relative to the search offset.
		[[nodiscard]] size_t get_result_relative_offset() const noexcept { return _offsets[0] - _search_offset; }

		/// @brief Returns the size of the matched value.
		[[nodiscard]] size_t get_result_size() const noexcept { return _match_end() - _offsets[0]; }

		/// @brief Returns the matched value.
		[[nodiscard]] string_view_type get_result_value() const noexcept { return _text.substr(_offsets[0], get_result_size()); }

		/// @brief Returns the number of groups of the pattern.
		[[nodiscard]] size_t get_sub_results_count() const noexcept { return _pairs - 1; }

		/**
		 * @brief Returns true when the group with the index has a value.
		 * @param idx index of the group (0 is the first group, not the whole match)
		 */
		[[nodiscard]] bool has_sub_value(const size_t idx) const noexcept { return _has_sub_value(idx); }

		/**
		 * @brief Returns true when the group with the name has a value (false for an unknown name).
		 * @param name name of the group
		 */
		[[nodiscard]] bool has_sub_value(const string_view_type name) const noexcept {
			const auto& named_sub_values = (*_pattern)->get_named_sub_values();
			const auto found			 = named_sub_values.find(name);
			return found != named_sub_values.end() && _has_sub_value(found->second);
		}

		/**
		 * @brief Returns the offset of the group from the beginning of the text.
		 * @param idx index of the group
		 * @return offset (BadOffset when the group has no value)
		 */
		[[nodiscard]] size_t get_sub_result_global_offset(const size_t idx) const noexcept {
			return _has_sub_value(idx) ? _offsets[2 * (idx + 1)] : BadOffset;
		}

		/**
		 * @brief Returns the offset of the group relative to the search offset.
		 * @param idx index of the group
		 * @return offset (BadOffset when the group has no value)
		 */
		[[nodiscard]] size_t get_sub_result_relative_offset(const size_t idx) const noexcept {
			return _has_sub_value(idx) ? _offsets[2 * (idx + 1)] - _search_offset : BadOffset;
		}

		/**
		 * @brief Returns the offset of the group in the matched value.
		 * @param idx index of the group
		 * @return offset (BadOffset when the group has no value)
		 */
		[[nodiscard]] size_t get_sub_result_in_result_offset(const size_t idx) const noexcept {
			return _has_sub_value(idx) ? _offsets[2 * (idx + 1)] - _offsets[0] : BadOffset;
		}

		/**
		 * @brief Returns the size of the group.
		 * @param idx index of the group
		 * @return size (0 when the group has no value)
		 */
		[[nodiscard]] size_t get_sub_result_size(const size_t idx) const noexcept {
				if (!_has_sub_value(idx)) { return 0; }
			const size_t start = _offsets[2 * (idx + 1)];
			const size_t end   = _offsets[(2 * (idx + 1)) + 1];
			return end < start ? 0 : end - start;
		}

		/**
		 * @brief Returns the value of the group.
		 * @param idx index of the group
		 * @return value (empty when the group has no value)
		 */
		[[nodiscard]] string_view_type get_sub_result_value(const size_t idx) const noexcept {
				if (!_has_sub_value(idx)) { return string_view_type(); }
			return _text.substr(_offsets[2 * (idx + 1)], get_sub_result_size(idx));
		}

		/**
		 * @brief Returns the offset of the group from the beginning of the text.
		 * @param name name of the group
		 * @return offset (BadOffset when the group has no value, assert for an unknown name)
		 * @throws basic_match_result_exception for an unknown name (PCRE2CPP_CHANGE_ASSERTS_TO_EXCEPTIONS)
		 */
		[[nodiscard]] size_t get_sub_result_global_offset(const string_view_type name) const _PCRE2CPP_NOEXCEPT {
			return get_sub_result_global_offset(_get_named_sub_result_idx(name));
		}

		/**
		 * @brief Returns the offset of the group relative to the search offset.
		 * @param name name of the group
		 * @return offset (BadOffset when the group has no value, assert for an unknown name)
		 * @throws basic_match_result_exception for an unknown name (PCRE2CPP_CHANGE_ASSERTS_TO_EXCEPTIONS)
		 */
		[[nodiscard]] size_t get_sub_result_relative_offset(const string_view_type name) const _PCRE2CPP_NOEXCEPT {
			return get_sub_result_relative_offset(_get_named_sub_result_idx(name));
		}

		/**
		 * @brief Returns the offset of the group in the matched value.
		 * @param name name of the group
		 * @return offset (BadOffset when the group has no value, assert for an unknown name)
		 * @throws basic_match_result_exception for an unknown name (PCRE2CPP_CHANGE_ASSERTS_TO_EXCEPTIONS)
		 */
		[[nodiscard]] size_t get_sub_result_in_result_offset(const string_view_type name) const _PCRE2CPP_NOEXCEPT {
			return get_sub_result_in_result_offset(_get_named_sub_result_idx(name));
		}

		/**
		 * @brief Returns the size of the group.
		 * @param name name of the group
		 * @return size (0 when the group has no value, assert for an unknown name)
		 * @throws basic_match_result_exception for an unknown name (PCRE2CPP_CHANGE_ASSERTS_TO_EXCEPTIONS)
		 */
		[[nodiscard]] size_t get_sub_result_size(const string_view_type name) const _PCRE2CPP_NOEXCEPT {
			return get_sub_result_size(_get_named_sub_result_idx(name));
		}

		/**
		 * @brief Returns the value of the group.
		 * @param name name of the group
		 * @return value (empty when the group has no value, assert for an unknown name)
		 * @throws basic_match_result_exception for an unknown name (PCRE2CPP_CHANGE_ASSERTS_TO_EXCEPTIONS)
		 */
		[[nodiscard]] string_view_type get_sub_result_value(const string_view_type name) const _PCRE2CPP_NOEXCEPT {
			return get_sub_result_value(_get_named_sub_result_idx(name));
		}

		/// @brief Returns an owning copy of the match (the same as the result of basic_regex::match).
		[[nodiscard]] match_result_type to_match_result() const {
			typename match_result_type::sub_match_values sub_results;
			sub_results.reserve(_pairs - 1);
				for (size_t i = 0; i + 1 < _pairs; ++i) {
						if (_has_sub_value(i)) {
							sub_results.emplace_back(sub_match_value { get_sub_result_in_result_offset(i),
								get_sub_result_size(i) });
						}
						else { sub_results.emplace_back(); }
				}
			return match_result_type(_search_offset,
			  basic_match_value<Utf> { get_result_relative_offset(), string_type(get_result_value()) }, std::move(sub_results),
			  *_pattern);
		}
	};

#if _PCRE2CPP_HAS_UTF8
	/// @brief basic_match_view for UTF-8.
	using u8match_view = basic_match_view<utf_type::Utf8>;
#endif
#if _PCRE2CPP_HAS_UTF16
	/// @brief basic_match_view for UTF-16.
	using u16match_view = basic_match_view<utf_type::Utf16>;
#endif
#if _PCRE2CPP_HAS_UTF32
	/// @brief basic_match_view for UTF-32.
	using u32match_view = basic_match_view<utf_type::Utf32>;
#endif
	/// @brief basic_match_view for the default UTF type.
	using match_view = basic_match_view<DefaultUtfType>;

	/**
	 * @brief All matches of basic_regex::match_all_views: the offsets of every match in one vector and views of the text.
	 * @details The fastest way to keep all matches: no copies of the text and one growing vector of offsets for all
	 * matches. The views (operator[], iteration) refer to this object and to the searched text.
	 * @tparam Utf UTF type
	 */
	template<utf_type Utf>
	class basic_match_views {
	public:
		/// @brief String view type of the UTF type.
		using string_view_type = typename utils::pcre2_data<Utf>::string_view_type;
		/// @brief View of one match.
		using view_type		   = basic_match_view<Utf>;

		/// @brief Iterator of the views (input iterator returning views by value).
		class const_iterator {
		public:
			/// @brief Iterator category.
			using iterator_category = std::input_iterator_tag;
			/// @brief Value type.
			using value_type		= view_type;
			/// @brief Difference type.
			using difference_type	= std::ptrdiff_t;
			/// @brief Pointer type (views are returned by value).
			using pointer			= void;
			/// @brief Reference type (views are returned by value).
			using reference			= view_type;

		private:
			friend class basic_match_views;

			/// @brief Iterated views.
			const basic_match_views* _views = nullptr;
			/// @brief Index of the current match.
			size_t _idx						= 0;

			/// @brief Iterator at the index.
			const_iterator(const basic_match_views* const views, const size_t idx) noexcept : _views(views), _idx(idx) {}

		public:
			/// @brief Iterator of no views.
			const_iterator() noexcept = default;

			/// @brief Returns the view of the current match.
			[[nodiscard]] view_type operator*() const noexcept { return (*_views)[_idx]; }

			/// @brief Moves to the next match.
			const_iterator& operator++() noexcept {
				++_idx;
				return *this;
			}

			/// @brief Moves to the next match, returns the previous position.
			const_iterator operator++(int) noexcept {
				const const_iterator previous = *this;
				++_idx;
				return previous;
			}

			/// @brief Returns true for the same position.
			[[nodiscard]] bool operator==(const const_iterator& other) const noexcept {
				return _views == other._views && _idx == other._idx;
			}

			/// @brief Returns true for different positions.
			[[nodiscard]] bool operator!=(const const_iterator& other) const noexcept { return !(*this == other); }
		};

	private:
		friend class basic_regex<Utf>;

		using _pattern_ptr = std::shared_ptr<const utils::basic_pattern_data<Utf>>;

		/// @brief Searched text.
		string_view_type _text;
		/// @brief Search offset.
		size_t _search_offset = 0;
		/// @brief Pairs of offsets of every match (the whole match and the groups).
		size_t _pairs		  = 1;
		/// @brief Offsets of all matches.
		std::vector<size_t> _offsets;
		/// @brief Compiled pattern (named groups).
		_pattern_ptr _pattern;

		/// @brief Views of matches of a text.
		basic_match_views(const string_view_type text, const size_t search_offset, const size_t pairs,
		  _pattern_ptr pattern) noexcept
			: _text(text), _search_offset(search_offset), _pairs(pairs), _pattern(std::move(pattern)) {}

		/// @brief Appends the offsets of a match.
		void _append(const size_t* const offsets) {
			const size_t count = 2 * _pairs;
				for (size_t i = 0; i != count; ++i) { _offsets.push_back(offsets[i]); }
		}

	public:
		/// @brief No matches.
		basic_match_views() noexcept = default;

		/// @brief Returns the searched text.
		[[nodiscard]] string_view_type get_text() const noexcept { return _text; }

		/// @brief Returns the search offset.
		[[nodiscard]] size_t get_search_offset() const noexcept { return _search_offset; }

		/// @brief Returns the number of matches.
		[[nodiscard]] size_t size() const noexcept { return _offsets.size() / (2 * _pairs); }

		/// @brief Returns true when there are no matches.
		[[nodiscard]] bool empty() const noexcept { return _offsets.empty(); }

		/**
		 * @brief Returns the view of a match.
		 * @param idx index of the match (less than size())
		 * @return view of the match
		 */
		[[nodiscard]] view_type operator[](const size_t idx) const noexcept {
			return view_type(_text, _offsets.data() + (idx * 2 * _pairs), _pairs, _search_offset, _pattern);
		}

		/// @brief Returns an iterator to the first match.
		[[nodiscard]] const_iterator begin() const noexcept { return const_iterator(this, 0); }

		/// @brief Returns an iterator after the last match.
		[[nodiscard]] const_iterator end() const noexcept { return const_iterator(this, size()); }

		/// @brief Returns owning copies of all matches (the same as basic_regex::match_all with a vector of results).
		[[nodiscard]] std::vector<basic_match_result<Utf>> to_match_results() const {
			std::vector<basic_match_result<Utf>> results;
			results.reserve(size());
				for (const view_type view : *this) { results.push_back(view.to_match_result()); }
			return results;
		}
	};

#if _PCRE2CPP_HAS_UTF8
	/// @brief basic_match_views for UTF-8.
	using u8match_views = basic_match_views<utf_type::Utf8>;
#endif
#if _PCRE2CPP_HAS_UTF16
	/// @brief basic_match_views for UTF-16.
	using u16match_views = basic_match_views<utf_type::Utf16>;
#endif
#if _PCRE2CPP_HAS_UTF32
	/// @brief basic_match_views for UTF-32.
	using u32match_views = basic_match_views<utf_type::Utf32>;
#endif
	/// @brief basic_match_views for the default UTF type.
	using match_views = basic_match_views<DefaultUtfType>;
} // namespace pcre2cpp

/// @}
#endif // _PCRE2CPP_MATCH_VIEW_HPP_
