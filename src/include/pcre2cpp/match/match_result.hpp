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
#ifndef _PCRE2CPP_MATCH_RESULT_HPP_
#define _PCRE2CPP_MATCH_RESULT_HPP_

#include <pcre2cpp/config.hpp>

#include <mstd/hash.hpp>

#include <pcre2cpp/exceptions/exceptions.hpp>
#include <pcre2cpp/match/match_error_codes.hpp>
#include <pcre2cpp/types.hpp>
#include <pcre2cpp/utils/match_offsets.hpp>
#include <pcre2cpp/utils/pattern_data.hpp>
#include <pcre2cpp/utils/pcre2_data.hpp>
#include <pcre2cpp/utils/ranges.hpp>
#include <pcre2cpp/utils/result_comparisons.hpp>
#include <pcre2cpp/utils/string_utils.hpp>
#if _PCRE2CPP_HAS_ASSERTS
#include <pcre2cpp/utils/assert.hpp>
#endif

#include <pcre2.h>

#include <fmt/format.h>

#include <algorithm>
#include <cstddef>
#include <functional>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

/**
 * @defgroup pcre2cpp_match_match_result match_result
 * @ingroup pcre2cpp_match
 * @brief Result of a match: views of the matched value and its groups, their offsets (<pcre2cpp/match/match_result.hpp>).
 * @details Offsets (in code units of the UTF type):
 * - global offset: from the beginning of the searched text,
 * - relative offset: from the search offset (the offset passed to match),
 * - in result offset: from the beginning of the matched value (only groups).
 * @{
 */
namespace pcre2cpp {
#pragma region MATCH_VALUE

	/**
	 * @brief Matched value (a view of the searched text) and its offset.
	 * @tparam Utf UTF type
	 */
	template<utf_type Utf>
	struct basic_match_value {
		/// @brief String view type of the UTF type.
		using string_view_type = typename utils::pcre2_data<Utf>::string_view_type;

		/// @brief Offset of the value relative to the search offset.
		size_t relative_offset;
		/// @brief Matched value (a view of the searched text).
		string_view_type value;
	};

#if _PCRE2CPP_HAS_UTF8
	/// @brief basic_match_value for UTF-8.
	using u8match_value = basic_match_value<utf_type::Utf8>;
#endif
#if _PCRE2CPP_HAS_UTF16
	/// @brief basic_match_value for UTF-16.
	using u16match_value = basic_match_value<utf_type::Utf16>;
#endif
#if _PCRE2CPP_HAS_UTF32
	/// @brief basic_match_value for UTF-32.
	using u32match_value = basic_match_value<utf_type::Utf32>;
#endif
	/// @brief basic_match_value for the default UTF type.
	using match_value = basic_match_value<DefaultUtfType>;
#pragma endregion

#pragma region SUB_MATCH_VALUE

	/// @brief Matched group: its offset in the matched value and its size.
	struct sub_match_value {
		/// @brief Offset of the group relative to the beginning of the matched value.
		size_t relative_offset;
		/// @brief Size of the group.
		size_t size;
	};

#pragma endregion

	/**
	 * @brief Result of basic_regex::match: an error code, no value (match_at did not find a match at the offset) or the
	 * matched value with its groups.
	 * @details The values are views of the searched text: the text has to outlive the result (copy a value with
	 * string_type(view) to keep it). The offsets are kept in a block shared by all results of one match_all, and the
	 * result keeps the compiled pattern alive, so it can outlive the regex that created it. Functions taking the index or
	 * the name of a group report a missing group with pcre2cpp_assert (they return an empty value then) or throw
	 * basic_match_result_exception with PCRE2CPP_CHANGE_ASSERTS_TO_EXCEPTIONS. With compile_options_bits::DupNames a name
	 * refers to the first group with the name which has a value (the first group with the name when none has).
	 * @tparam Utf UTF type
	 * A UTF-8 result can be formatted with fmt: {} is the match, {:1} the group 1, {:name} a named group and a format
	 * of the string can follow after a second colon ({:name:>6}); a group without a value is empty, an unknown group is a
	 * fmt::format_error.
	 */
	template<utf_type Utf>
	class basic_match_result
		: public utils::result_comparisons<basic_match_result<Utf>, typename utils::pcre2_data<Utf>::string_view_type> {
	public:
		/// @brief Offset returned when there is no value (or an error).
		static constexpr size_t BadOffset								   = std::numeric_limits<size_t>::max();

		/// @brief Deprecated name of BadOffset.
		[[deprecated("use BadOffset")]] static constexpr size_t bad_offset = BadOffset; // NOLINT(readability-identifier-naming)

		/// @brief String type of the UTF type.
		using string_type												   = typename utils::pcre2_data<Utf>::string_type;
		/// @brief String view type of the UTF type.
		using string_view_type											   = typename utils::pcre2_data<Utf>::string_view_type;
		/// @brief Matched value.
		using match_value_type											   = basic_match_value<Utf>;
		/// @brief Lazy view of the groups of a match (values of the type T).
		template<class T>
		using sub_results_view = utils::sub_results_view<basic_match_result, T>;
		/// @brief Groups of a match (std::nullopt for a group without value).
		using sub_match_values = sub_results_view<std::optional<sub_match_value>>;

	private:
		friend class basic_regex<Utf>;
		friend class basic_match_range<Utf>;
		friend struct utils::result_comparisons<basic_match_result, typename utils::pcre2_data<Utf>::string_view_type>;

		using _offsets_type = utils::basic_match_offsets<Utf>;
		using _offsets_ptr	= std::shared_ptr<_offsets_type>;
		using _char_type	= typename utils::pcre2_data<Utf>::string_char_type;
#if _PCRE2CPP_HAS_EXCEPTIONS
		using _match_result_exception = basic_match_result_exception<Utf>;
#endif

		/// @brief Index of a result without value.
		static constexpr size_t NoIndex = std::numeric_limits<size_t>::max();

		/// @brief Offsets of the match with the text and the search offset (shared by the results of one match_all, nullptr
		/// for an error and a default result).
		_offsets_ptr _offsets;
		/// @brief Index of the match in the offsets (NoIndex without value).
		size_t _index				  = NoIndex;
		/// @brief Error code (match_error_codes::None without error).
		match_error_codes _error_code = match_error_codes::None;

		/// @brief Result of a match in the offsets (NoIndex: no value).
		basic_match_result(_offsets_ptr offsets, const size_t idx) noexcept : _offsets(std::move(offsets)), _index(idx) {}

		/// @brief Returns the searched text (empty without offsets).
		[[nodiscard]] string_view_type _text() const noexcept {
			const auto* const offsets = _offsets.get();
			return offsets != nullptr ? offsets->text : string_view_type();
		}

		/// @brief Returns the search offset (BadOffset without offsets).
		[[nodiscard]] size_t _search_offset() const noexcept {
			const auto* const offsets = _offsets.get();
			return offsets != nullptr ? offsets->search_offset : BadOffset;
		}

		/// @brief Returns the offsets of the match (only when has_value() is true).
		[[nodiscard]] const size_t* _pair_offsets() const noexcept { return _offsets->get(_index); }

		/// @brief Returns the start of the match.
		[[nodiscard]] size_t _match_start() const noexcept { return _pair_offsets()[0]; }

		/// @brief Returns the end of the match (\K in a lookahead can set the start after the end).
		[[nodiscard]] size_t _match_end() const noexcept {
			const size_t* const offsets = _pair_offsets();
			return offsets[1] < offsets[0] ? offsets[0] : offsets[1];
		}

		/// @brief Returns true when the group has a value (false for an index out of range, groups before the start of
		/// the match have no value).
		[[nodiscard]] bool _has_sub_value(const size_t idx) const noexcept {
				// idx >= pairs - 1 instead of idx + 1 >= pairs: BadOffset (an unknown name) would overflow
				if (!has_value() || idx >= _offsets->pairs - 1) { return false; }
			const size_t* const offsets = _pair_offsets();
			const size_t start			= offsets[2 * (idx + 1)];
			const size_t end			= offsets[(2 * (idx + 1)) + 1];
			return start != PCRE2_UNSET && end != PCRE2_UNSET && start >= offsets[0];
		}

		/// @brief Returns the start of the group (only when it has a value).
		[[nodiscard]] size_t _sub_start(const size_t idx) const noexcept { return _pair_offsets()[2 * (idx + 1)]; }

		/// @brief Returns the size of the group (only when it has a value).
		[[nodiscard]] size_t _sub_size(const size_t idx) const noexcept {
			const size_t start = _sub_start(idx);
			const size_t end   = _pair_offsets()[(2 * (idx + 1)) + 1];
			return end < start ? 0 : end - start;
		}

		/// @brief Returns true for the same match of the same text (the same offsets of a view of the same text) or the same
		/// error.
		[[nodiscard]] static bool _equals(const basic_match_result& left, const basic_match_result& right) noexcept {
				if (left._error_code != right._error_code || left.has_value() != right.has_value()) { return false; }
				if (!left.has_value() || (left._offsets == right._offsets && left._index == right._index)) { return true; }
			const string_view_type left_text  = left._text();
			const string_view_type right_text = right._text();
				if (left_text.data() != right_text.data() || left_text.size() != right_text.size() ||
					left._offsets->pairs != right._offsets->pairs) {
					return false;
				}
			const size_t* const offsets = left._pair_offsets();
			return std::equal(offsets, offsets + (2 * left._offsets->pairs), right._pair_offsets());
		}

		/// @brief Returns the indexes of the groups with the name (empty for an unknown name or without a pattern).
		[[nodiscard]] std::pair<const size_t*, const size_t*> _named_indexes(const string_view_type name) const noexcept {
				if (_offsets == nullptr || _offsets->pattern == nullptr) { return { nullptr, nullptr }; }
			return _offsets->pattern->find_named_sub_indexes(name);
		}

		/// @brief Returns the index of the group with the name (BadOffset and assert or exception for an unknown name).
		[[nodiscard]] size_t _get_named_sub_result_idx(const string_view_type name) const _PCRE2CPP_NOEXCEPT {
			const size_t idx = get_sub_result_index(name);
				if (idx == BadOffset) {
#if _PCRE2CPP_HAS_EXCEPTIONS
					using char_type = typename string_type::value_type;
					throw _match_result_exception(utils::widen_ascii<char_type>("Subexpression with provided name '") +
												  string_type(name) + utils::widen_ascii<char_type>("' not found"));
#else
					pcre2cpp_assert(false, "Subexpression with provided name '{}' not found", utils::to_utf8(name));
					return BadOffset;
#endif
				}
			return idx;
		}

		/// @brief Returns the group with the index (assert or exception when it has no value).
		[[nodiscard]] sub_match_value _get_sub_value(const size_t idx) const _PCRE2CPP_NOEXCEPT {
				if (!_has_sub_value(idx)) {
#if _PCRE2CPP_HAS_EXCEPTIONS
					using char_type = typename string_type::value_type;
					throw _match_result_exception(
					  utils::widen_ascii<char_type>("Subexpression index out of bounds or has no value")
					);
#else
					pcre2cpp_assert(false, "Subexpression index {} out of bounds or has no value", idx);
					return sub_match_value { BadOffset, 0 };
#endif
				}
			return sub_match_value { _sub_start(idx) - _match_start(), _sub_size(idx) };
		}

	public:
#pragma region CONSTRUCTORS
		/// @brief Result without error and without value.
		basic_match_result() noexcept = default;

		/**
		 * @brief Result with an error.
		 * @param error_code error of the match
		 */
		explicit basic_match_result(const match_error_codes error_code) noexcept : _error_code(error_code) {}

#pragma endregion

#pragma region ERRORS

		/// @brief Returns true when the result holds an error.
		[[nodiscard]] bool has_error() const noexcept { return _error_code != match_error_codes::None; }

		/// @brief Returns the error code (match_error_codes::None without error).
		[[nodiscard]] match_error_codes get_error_code() const noexcept { return _error_code; }

		/// @brief Returns the message of the error (empty without error).
		[[nodiscard]] string_type get_error_message() const {
				if (!has_error()) { return string_type(); }
			return generate_error_message<Utf>(static_cast<int>(get_error_code()));
		}

#if _PCRE2CPP_HAS_EXCEPTIONS
		/**
		 * @brief Throws the error of the result (does nothing without error).
		 * @throws basic_match_result_exception with the message of the error code
		 */
		void throw_error() const {
				if (!has_error()) { return; }
			throw _match_result_exception(static_cast<int>(get_error_code()));
		}
#endif
#pragma endregion

#pragma region RESULTS

		/// @brief Returns true when the result holds no error (it can still have no value).
		[[nodiscard]] bool has_result() const noexcept { return !has_error(); }

		/// @brief Returns true when the result has a matched value.
		[[nodiscard]] bool has_value() const noexcept { return _offsets != nullptr && _index != NoIndex; }

		/**
		 * @brief Returns true when the group with the index has a value.
		 * @param idx index of the group (0 is the first group, not the whole match)
		 */
		[[nodiscard]] bool has_sub_value(const size_t idx) const noexcept { return _has_sub_value(idx); }

		/**
		 * @brief Returns true when a group with the name has a value (false for an unknown name).
		 * @param name name of the group
		 */
		[[nodiscard]] bool has_sub_value(const string_view_type name) const noexcept {
			const auto [first, last] = _named_indexes(name);
				for (const size_t* idx = first; idx != last; ++idx) {
						if (_has_sub_value(*idx)) { return true; }
				}
			return false;
		}

		/// @brief Returns the search offset (BadOffset for an error).
		[[nodiscard]] size_t get_search_offset() const noexcept { return _search_offset(); }

		/// @brief Returns the searched text (empty for an error).
		[[nodiscard]] string_view_type get_text() const noexcept { return _text(); }

#pragma region RESULT

		/// @brief Returns the matched value with its relative offset ({BadOffset, ""} without value).
		[[nodiscard]] match_value_type get_result() const noexcept {
				if (!has_value()) { return match_value_type { BadOffset, string_view_type() }; }
			return match_value_type { get_result_relative_offset(), get_result_value() };
		}

		/// @brief Returns the offset of the matched value from the beginning of the text (BadOffset without value).
		[[nodiscard]] size_t get_result_global_offset() const noexcept { return has_value() ? _match_start() : BadOffset; }

		/// @brief Returns the offset of the matched value relative to the search offset (BadOffset without value).
		[[nodiscard]] size_t get_result_relative_offset() const noexcept {
			return has_value() ? _match_start() - _search_offset() : BadOffset;
		}

		/// @brief Returns the size of the matched value (0 without value).
		[[nodiscard]] size_t get_result_size() const noexcept { return has_value() ? _match_end() - _match_start() : 0; }

		/// @brief Returns the matched value, a view of the text (empty without value).
		[[nodiscard]] string_view_type get_result_value() const noexcept {
			return has_value() ? _text().substr(_match_start(), get_result_size()) : string_view_type();
		}

		/**
		 * @brief Returns the offset where the match started before \\K moved its start (pcre2_get_startchar).
		 * @return offset from the beginning of the text (BadOffset without value)
		 */
		[[nodiscard]] size_t get_start_char_global_offset() const noexcept {
			return has_value() ? _offsets->get_start_char(_index) : BadOffset;
		}

		/**
		 * @brief Returns the name of the last (*MARK), (*PRUNE) or (*THEN) passed by the match (pcre2_get_mark).
		 * @return name, a view of the compiled pattern which the result keeps alive (empty without mark)
		 */
		[[nodiscard]] string_view_type get_mark() const noexcept {
				if (!has_value()) { return string_view_type(); }
			const auto* const mark = _offsets->get_mark(_index);
			return mark != nullptr ? string_view_type(reinterpret_cast<const _char_type*>(mark)) : string_view_type();
		}

#pragma endregion

#pragma region ALL_SUB_RESULTS

		/// @brief Returns all groups: a lazy view (std::nullopt for a group without value, empty without value).
		[[nodiscard]] sub_match_values get_sub_results() const noexcept {
			return { *this, [](const basic_match_result& result, const size_t idx) -> std::optional<sub_match_value> {
						if (!result._has_sub_value(idx)) { return std::nullopt; }
					return sub_match_value { result._sub_start(idx) - result._match_start(), result._sub_size(idx) };
					} };
		}

		/// @brief Returns the number of groups of the pattern (0 without value).
		[[nodiscard]] size_t get_sub_results_count() const noexcept { return has_value() ? _offsets->pairs - 1 : 0; }

		/// @brief Returns the offsets of the groups from the beginning of the text: a lazy view (BadOffset for a group
		/// without value).
		[[nodiscard]] sub_results_view<size_t> get_sub_results_global_offsets() const noexcept {
			return { *this, [](const basic_match_result& result, const size_t idx) noexcept -> size_t {
						return result.get_sub_result_global_offset(idx);
					} };
		}

		/// @brief Returns the offsets of the groups relative to the search offset: a lazy view (BadOffset for a group
		/// without value).
		[[nodiscard]] sub_results_view<size_t> get_sub_results_relative_offsets() const noexcept {
			return { *this, [](const basic_match_result& result, const size_t idx) noexcept -> size_t {
						return result.get_sub_result_relative_offset(idx);
					} };
		}

		/// @brief Returns the offsets of the groups in the matched value: a lazy view (BadOffset for a group without
		/// value).
		[[nodiscard]] sub_results_view<size_t> get_sub_results_in_result_offsets() const noexcept {
			return { *this, [](const basic_match_result& result, const size_t idx) noexcept -> size_t {
						return result.get_sub_result_in_result_offset(idx);
					} };
		}

		/// @brief Returns the sizes of the groups: a lazy view (0 for a group without value).
		[[nodiscard]] sub_results_view<size_t> get_sub_results_sizes() const noexcept {
			return { *this, [](const basic_match_result& result, const size_t idx) noexcept -> size_t {
						return result.get_sub_result_size(idx);
					} };
		}

		/**
		 * @brief Returns the values of the groups, views of the text: a lazy view (empty for a group without value).
		 * @code
		 * for (std::string_view group : result.get_sub_results_values()) { use(group); } // no allocation
		 * std::vector<std::string_view> groups = result.get_sub_results_values().to_vector();
		 * @endcode
		 */
		[[nodiscard]] sub_results_view<string_view_type> get_sub_results_values() const noexcept {
			return { *this, [](const basic_match_result& result, const size_t idx) noexcept -> string_view_type {
						return result.get_sub_result_value(idx);
					} };
		}

#pragma endregion

#pragma region SUB_RESULTS_BY_IDX

		/**
		 * @brief Returns the group with the index.
		 * @param idx index of the group
		 * @return group ({BadOffset, 0} and assert when it has no value)
		 * @throws basic_match_result_exception when the group has no value (PCRE2CPP_CHANGE_ASSERTS_TO_EXCEPTIONS)
		 */
		[[nodiscard]] sub_match_value get_sub_result(const size_t idx) const _PCRE2CPP_NOEXCEPT { return _get_sub_value(idx); }

		/**
		 * @brief Returns the offset of the group from the beginning of the text.
		 * @param idx index of the group
		 * @return offset (BadOffset when the group has no value)
		 */
		[[nodiscard]] size_t get_sub_result_global_offset(const size_t idx) const noexcept {
			return _has_sub_value(idx) ? _sub_start(idx) : BadOffset;
		}

		/**
		 * @brief Returns the offset of the group relative to the search offset.
		 * @param idx index of the group
		 * @return offset (BadOffset when the group has no value)
		 */
		[[nodiscard]] size_t get_sub_result_relative_offset(const size_t idx) const noexcept {
			return _has_sub_value(idx) ? _sub_start(idx) - _search_offset() : BadOffset;
		}

		/**
		 * @brief Returns the offset of the group in the matched value.
		 * @param idx index of the group
		 * @return offset (BadOffset when the group has no value)
		 */
		[[nodiscard]] size_t get_sub_result_in_result_offset(const size_t idx) const noexcept {
			return _has_sub_value(idx) ? _sub_start(idx) - _match_start() : BadOffset;
		}

		/**
		 * @brief Returns the size of the group.
		 * @param idx index of the group
		 * @return size (0 when the group has no value)
		 */
		[[nodiscard]] size_t get_sub_result_size(const size_t idx) const noexcept {
			return _has_sub_value(idx) ? _sub_size(idx) : 0;
		}

		/**
		 * @brief Returns the value of the group, a view of the text.
		 * @param idx index of the group
		 * @return value (empty when the group has no value)
		 */
		[[nodiscard]] string_view_type get_sub_result_value(const size_t idx) const noexcept {
			return _has_sub_value(idx) ? _text().substr(_sub_start(idx), _sub_size(idx)) : string_view_type();
		}

#pragma endregion

#pragma region SUB_RESULTS_BY_NAME

		/**
		 * @brief Returns the group with the name.
		 * @param name name of the group
		 * @return group ({BadOffset, 0} and assert for an unknown name or a group without value)
		 * @throws basic_match_result_exception for an unknown name or a group without value
		 * (PCRE2CPP_CHANGE_ASSERTS_TO_EXCEPTIONS)
		 */
		[[nodiscard]] sub_match_value get_sub_result(const string_view_type name) const _PCRE2CPP_NOEXCEPT {
			return get_sub_result(_get_named_sub_result_idx(name));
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
		 * @brief Returns the value of the group, a view of the text.
		 * @param name name of the group
		 * @return value (empty when the group has no value, assert for an unknown name)
		 * @throws basic_match_result_exception for an unknown name (PCRE2CPP_CHANGE_ASSERTS_TO_EXCEPTIONS)
		 */
		[[nodiscard]] string_view_type get_sub_result_value(const string_view_type name) const _PCRE2CPP_NOEXCEPT {
			return get_sub_result_value(_get_named_sub_result_idx(name));
		}

		/**
		 * @brief Returns the hash of the result (equal results have equal hashes, see operator==): the error code, the
		 * text and the offsets of the match and of its groups.
		 */
		[[nodiscard]] size_t get_hash() const noexcept {
			size_t hash = std::hash<int>()(static_cast<int>(_error_code));
				if (!has_value()) { return hash; }
			const string_view_type text = _text();
			mstd::hash_append(hash, static_cast<const void*>(text.data()), text.size());
			const size_t* const offsets = _pair_offsets();
			mstd::hash_range(hash, offsets, offsets + (2 * _offsets->pairs));
			return hash;
		}

		/**
		 * @brief Returns the index of the group with the name (with duplicated names the first group with a value).
		 * @param name name of the group
		 * @return index of the group or BadOffset for an unknown name (without assert or exception)
		 */
		[[nodiscard]] size_t get_sub_result_index(const string_view_type name) const noexcept {
			const auto [first, last] = _named_indexes(name);
				for (const size_t* idx = first; idx != last; ++idx) {
						if (_has_sub_value(*idx)) { return *idx; }
				}
			return first != last ? *first : BadOffset;
		}

#pragma endregion
#pragma endregion
	};

#if _PCRE2CPP_HAS_UTF8
	/// @brief basic_match_result for UTF-8.
	using u8match_result = basic_match_result<utf_type::Utf8>;
#endif
#if _PCRE2CPP_HAS_UTF16
	/// @brief basic_match_result for UTF-16.
	using u16match_result = basic_match_result<utf_type::Utf16>;
#endif
#if _PCRE2CPP_HAS_UTF32
	/// @brief basic_match_result for UTF-32.
	using u32match_result = basic_match_result<utf_type::Utf32>;
#endif
	/// @brief basic_match_result for the default UTF type.
	using match_result = basic_match_result<DefaultUtfType>;
} // namespace pcre2cpp

/// @brief Hash of a match result (equal results have equal hashes), e.g. for std::unordered_set of results.
template<pcre2cpp::utf_type Utf>
struct std::hash<pcre2cpp::basic_match_result<Utf>> {
	/// @brief Returns the hash of the result.
	[[nodiscard]] size_t operator()(const pcre2cpp::basic_match_result<Utf>& result) const noexcept { return result.get_hash(); }
};

#if _PCRE2CPP_HAS_UTF8
/// @cond FMT_FORMATTER
/**
 * @brief Formatting of a UTF-8 match result with fmt: {} is the match, {:1} the group 1 ({:0} the match), {:name} a
 * named group; a format of a string can follow after a second colon ({:name:>6}).
 * @details A group without a value (and a result without a match) is empty, an unknown group is a fmt::format_error.
 */
template<>
struct fmt::formatter<pcre2cpp::basic_match_result<pcre2cpp::utf_type::Utf8>> : fmt::formatter<std::string_view> {
private:
	/// @brief Number or name of the group (empty: the match).
	std::string_view _group;

	/// @brief Returns the formatted value of the result.
	[[nodiscard]] std::string_view _value(const pcre2cpp::basic_match_result<pcre2cpp::utf_type::Utf8>& result) const {
			if (_group.empty() || !result.has_value()) { return result.get_result_value(); }
			if (_group.find_first_not_of("0123456789") == std::string_view::npos) {
				size_t idx = 0;
					for (const char digit : _group) { idx = (idx * 10) + static_cast<size_t>(digit - '0'); }
					if (idx == 0) { return result.get_result_value(); }
					if (idx > result.get_sub_results_count()) { fmt::report_error("pcre2cpp: group index out of range"); }
				return result.get_sub_result_value(idx - 1);
			}
		const size_t idx = result.get_sub_result_index(_group);
			if (idx == pcre2cpp::basic_match_result<pcre2cpp::utf_type::Utf8>::BadOffset) {
				fmt::report_error("pcre2cpp: unknown group name");
			}
		return result.get_sub_result_value(idx);
	}

public:
	/// @brief Reads the group and the format of the string.
	// NOLINTNEXTLINE(bugprone-derived-method-shadowing-base-method): parse and format of a fmt::formatter replace the base
	constexpr auto parse(fmt::format_parse_context& context) -> decltype(context.begin()) {
		const auto* const begin = context.begin();
		const auto* end			= begin;
			while (end != context.end() && *end != ':' && *end != '}') { ++end; }
		_group = std::string_view(begin, static_cast<size_t>(end - begin));
			if (end == context.end() || *end != ':') { return end; }
		context.advance_to(end + 1);
		return fmt::formatter<std::string_view>::parse(context);
	}

	/// @brief Formats the value of the group.
	template<class FormatContext>
	// NOLINTNEXTLINE(bugprone-derived-method-shadowing-base-method)
	auto format(const pcre2cpp::basic_match_result<pcre2cpp::utf_type::Utf8>& result, FormatContext& context) const
	  -> decltype(context.out()) {
		return fmt::formatter<std::string_view>::format(_value(result), context);
	}
};

/// @endcond
#endif

/// @}
#endif // _PCRE2CPP_MATCH_RESULT_HPP_
