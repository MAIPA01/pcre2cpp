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

#include <pcre2cpp/exceptions/exceptions.hpp>
#include <pcre2cpp/match/match_error_codes.hpp>
#include <pcre2cpp/types.hpp>
#include <pcre2cpp/utils/pattern_data.hpp>
#include <pcre2cpp/utils/pcre2_data.hpp>
#include <pcre2cpp/utils/string_utils.hpp>
#if _PCRE2CPP_HAS_ASSERTS
#include <pcre2cpp/utils/assert.hpp>
#endif

#include <cstddef>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

/**
 * @defgroup pcre2cpp_match_match_result match_result
 * @ingroup pcre2cpp_match
 * @brief Result of a match: the matched value, its groups and offsets (<pcre2cpp/match/match_result.hpp>).
 * @details Offsets (in code units of the UTF type):
 * - global offset: from the beginning of the searched text,
 * - relative offset: from the search offset (the offset passed to match),
 * - in result offset: from the beginning of the matched value (only groups).
 * @{
 */
namespace pcre2cpp {
#pragma region MATCH_VALUE

	/**
	 * @brief Matched value and its offset.
	 * @tparam Utf UTF type
	 */
	template<utf_type Utf>
	struct basic_match_value {
		/// @brief String type of the UTF type.
		using string_type = typename utils::pcre2_data<Utf>::string_type;

		/// @brief Offset of the value relative to the search offset.
		size_t relative_offset;
		/// @brief Matched value.
		string_type value;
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
	 * @details A result keeps the compiled pattern alive, so it can outlive the regex that created it. Functions taking
	 * the index or the name of a group report a missing group with pcre2cpp_assert (they return an empty value then) or
	 * throw basic_match_result_exception with PCRE2CPP_CHANGE_ASSERTS_TO_EXCEPTIONS.
	 * @tparam Utf UTF type
	 */
	template<utf_type Utf>
	class basic_match_result {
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
		/// @brief Groups of a match (std::nullopt for a group without value).
		using sub_match_values											   = std::vector<std::optional<sub_match_value>>;

	private:
		friend class basic_regex<Utf>;
		friend class basic_match_view<Utf>;

		using _pattern_ptr = std::shared_ptr<const utils::basic_pattern_data<Utf>>;
#if _PCRE2CPP_HAS_EXCEPTIONS
		using _match_result_exception = basic_match_result_exception<Utf>;
#endif

		/// @brief Data of a result without error.
		struct _value_result_data {
			/// @brief Search offset.
			size_t search_offset	= BadOffset;
			/// @brief Matched value (relative_offset is BadOffset when there is no value).
			match_value_type result = { BadOffset, string_type() };
			/// @brief Groups.
			sub_match_values sub_results;
			/// @brief Compiled pattern (named groups).
			_pattern_ptr pattern;
		};

		/// @brief Error code or result data.
		std::variant<match_error_codes, _value_result_data> _data = _value_result_data();

		/// @brief Result without value (match_at did not find a match at the search offset).
		basic_match_result(const size_t search_offset, _pattern_ptr pattern) noexcept
			: _data(_value_result_data {
				  search_offset, match_value_type { BadOffset, string_type() },
					   {},
					  std::move(pattern)
		}) {}

		/// @brief Result with value.
		basic_match_result(const size_t search_offset, match_value_type result, sub_match_values sub_results,
		  _pattern_ptr pattern) noexcept
			: _data(_value_result_data { search_offset, std::move(result), std::move(sub_results), std::move(pattern) }) {}

		/// @brief Returns an empty string (returned by reference when there is no value).
		[[nodiscard]] static const string_type& _empty_string() noexcept {
			static const string_type EmptyString;
			return EmptyString;
		}

		/// @brief Returns the data of a result without error (only when has_result() is true).
		[[nodiscard]] const _value_result_data& _value() const noexcept { return *std::get_if<_value_result_data>(&_data); }

		/// @brief Returns the data of a result without error or nullptr.
		[[nodiscard]] const _value_result_data* _value_data() const noexcept { return std::get_if<_value_result_data>(&_data); }

		/// @brief Returns true when the pattern has a group with the name.
		[[nodiscard]] bool _has_named_sub_result(const string_view_type name) const noexcept {
			const _value_result_data* const data = _value_data();
				if (data == nullptr || data->pattern == nullptr) { return false; }
			const auto& named_sub_values = data->pattern->get_named_sub_values();
			return named_sub_values.find(name) != named_sub_values.end();
		}

		/// @brief Returns true when the group has a value (false for an index out of range).
		[[nodiscard]] bool _has_sub_value(const size_t idx) const noexcept {
			const _value_result_data* const data = _value_data();
			return data != nullptr && idx < data->sub_results.size() && data->sub_results[idx].has_value();
		}

		/// @brief Returns the index of the group with the name (BadOffset and assert or exception for an unknown name).
		[[nodiscard]] size_t _get_named_sub_result_idx(const string_view_type name) const _PCRE2CPP_NOEXCEPT {
				if (!_has_named_sub_result(name)) {
#if _PCRE2CPP_HAS_EXCEPTIONS
					using char_type = typename string_type::value_type;
					throw _match_result_exception(utils::widen_ascii<char_type>("Subexpression with provided name '") +
												  string_type(name) + utils::widen_ascii<char_type>("' not found"));
#else
					pcre2cpp_assert(false, "Subexpression with provided name '{}' not found", utils::to_utf8(name));
					return BadOffset;
#endif
				}
			return _value().pattern->get_named_sub_values().find(name)->second;
		}

		/// @brief Returns the group with the index (assert or exception when it has no value).
		[[nodiscard]] const sub_match_value& _get_sub_value(const size_t idx) const _PCRE2CPP_NOEXCEPT {
				if (!has_value() || !_has_sub_value(idx)) {
#if _PCRE2CPP_HAS_EXCEPTIONS
					using char_type = typename string_type::value_type;
					throw _match_result_exception(
					  utils::widen_ascii<char_type>("Subexpression index out of bounds or has no value")
					);
#else
					static constexpr sub_match_value Missing = { BadOffset, 0 };
					pcre2cpp_assert(false, "Subexpression index {} out of bounds or has no value", idx);
					return Missing;
#endif
				}
			return *_value().sub_results[idx];
		}

	public:
#pragma region CONSTRUCTORS
		/// @brief Result without error and without value.
		basic_match_result() noexcept = default;

		/**
		 * @brief Result with an error.
		 * @param error_code error of the match
		 */
		explicit basic_match_result(const match_error_codes error_code) noexcept : _data(error_code) {}

#pragma endregion

#pragma region ERRORS

		/// @brief Returns true when the result holds an error.
		[[nodiscard]] bool has_error() const noexcept { return std::holds_alternative<match_error_codes>(_data); }

		/// @brief Returns the error code (match_error_codes::None without error).
		[[nodiscard]] match_error_codes get_error_code() const noexcept {
				if (const auto* const error = std::get_if<match_error_codes>(&_data)) { return *error; }
			return match_error_codes::None;
		}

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
		[[nodiscard]] bool has_result() const noexcept { return _value_data() != nullptr; }

		/// @brief Returns true when the result has a matched value.
		[[nodiscard]] bool has_value() const noexcept {
			const _value_result_data* const data = _value_data();
			return data != nullptr && data->result.relative_offset != BadOffset;
		}

		/**
		 * @brief Returns true when the group with the index has a value.
		 * @param idx index of the group (0 is the first group, not the whole match)
		 */
		[[nodiscard]] bool has_sub_value(const size_t idx) const noexcept { return has_value() && _has_sub_value(idx); }

		/**
		 * @brief Returns true when the group with the name has a value (false for an unknown name).
		 * @param name name of the group
		 */
		[[nodiscard]] bool has_sub_value(const string_view_type name) const noexcept {
				if (!_has_named_sub_result(name)) { return false; }
			return has_sub_value(_value().pattern->get_named_sub_values().find(name)->second);
		}

		/// @brief Returns the search offset (BadOffset for an error).
		[[nodiscard]] size_t get_search_offset() const noexcept {
			const _value_result_data* const data = _value_data();
			return data != nullptr ? data->search_offset : BadOffset;
		}

#pragma region RESULT

		/// @brief Returns the matched value with its relative offset ({BadOffset, ""} without value).
		[[nodiscard]] const match_value_type& get_result() const noexcept {
			static const match_value_type NoValue = { BadOffset, string_type() };
			return has_value() ? _value().result : NoValue;
		}

		/// @brief Returns the offset of the matched value from the beginning of the text (BadOffset without value).
		[[nodiscard]] size_t get_result_global_offset() const noexcept {
				if (!has_value()) { return BadOffset; }
			const auto& data = _value();
			return data.search_offset + data.result.relative_offset;
		}

		/// @brief Returns the offset of the matched value relative to the search offset (BadOffset without value).
		[[nodiscard]] size_t get_result_relative_offset() const noexcept { return get_result().relative_offset; }

		/// @brief Returns the size of the matched value (0 without value).
		[[nodiscard]] size_t get_result_size() const noexcept { return get_result().value.size(); }

		/// @brief Returns the matched value (empty without value).
		[[nodiscard]] const string_type& get_result_value() const noexcept {
			return has_value() ? _value().result.value : _empty_string();
		}

#pragma endregion

#pragma region ALL_SUB_RESULTS

		/// @brief Returns all groups (empty without value).
		[[nodiscard]] const sub_match_values& get_sub_results() const noexcept {
			static const sub_match_values NoSubResults;
			return has_value() ? _value().sub_results : NoSubResults;
		}

		/// @brief Returns the number of groups of the pattern (0 without value).
		[[nodiscard]] size_t get_sub_results_count() const noexcept { return get_sub_results().size(); }

		/// @brief Returns the offsets of the groups from the beginning of the text (BadOffset for a group without value).
		[[nodiscard]] std::vector<size_t> get_sub_results_global_offsets() const {
			const size_t base = has_value() ? get_result_global_offset() : 0;
			return _map_sub_results([base](const sub_match_value& sub) -> size_t { return base + sub.relative_offset; },
			  BadOffset);
		}

		/// @brief Returns the offsets of the groups relative to the search offset (BadOffset for a group without value).
		[[nodiscard]] std::vector<size_t> get_sub_results_relative_offsets() const {
			const size_t base = get_result_relative_offset();
			return _map_sub_results([base](const sub_match_value& sub) -> size_t { return base + sub.relative_offset; },
			  BadOffset);
		}

		/// @brief Returns the offsets of the groups in the matched value (BadOffset for a group without value).
		[[nodiscard]] std::vector<size_t> get_sub_results_in_result_offsets() const {
			return _map_sub_results([](const sub_match_value& sub) -> size_t { return sub.relative_offset; }, BadOffset);
		}

		/// @brief Returns the sizes of the groups (0 for a group without value).
		[[nodiscard]] std::vector<size_t> get_sub_results_sizes() const {
			return _map_sub_results([](const sub_match_value& sub) -> size_t { return sub.size; }, size_t { 0 });
		}

		/// @brief Returns the values of the groups (empty for a group without value).
		[[nodiscard]] std::vector<string_type> get_sub_results_values() const {
			const string_type& value = get_result_value();
			return _map_sub_results(
			  [&value](const sub_match_value& sub) -> string_type { return value.substr(sub.relative_offset, sub.size); },
			  string_type()
			);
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
				if (!has_sub_value(idx)) { return BadOffset; }
			return get_result_global_offset() + _value().sub_results[idx]->relative_offset;
		}

		/**
		 * @brief Returns the offset of the group relative to the search offset.
		 * @param idx index of the group
		 * @return offset (BadOffset when the group has no value)
		 */
		[[nodiscard]] size_t get_sub_result_relative_offset(const size_t idx) const noexcept {
				if (!has_sub_value(idx)) { return BadOffset; }
			return get_result_relative_offset() + _value().sub_results[idx]->relative_offset;
		}

		/**
		 * @brief Returns the offset of the group in the matched value.
		 * @param idx index of the group
		 * @return offset (BadOffset when the group has no value)
		 */
		[[nodiscard]] size_t get_sub_result_in_result_offset(const size_t idx) const noexcept {
				if (!has_sub_value(idx)) { return BadOffset; }
			return _value().sub_results[idx]->relative_offset;
		}

		/**
		 * @brief Returns the size of the group.
		 * @param idx index of the group
		 * @return size (0 when the group has no value)
		 */
		[[nodiscard]] size_t get_sub_result_size(const size_t idx) const noexcept {
				if (!has_sub_value(idx)) { return 0; }
			return _value().sub_results[idx]->size;
		}

		/**
		 * @brief Returns the value of the group.
		 * @param idx index of the group
		 * @return value (empty when the group has no value)
		 */
		[[nodiscard]] string_type get_sub_result_value(const size_t idx) const {
				if (!has_sub_value(idx)) { return string_type(); }
			const sub_match_value& sub = *_value().sub_results[idx];
			return get_result_value().substr(sub.relative_offset, sub.size);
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
		 * @brief Returns the value of the group.
		 * @param name name of the group
		 * @return value (empty when the group has no value, assert for an unknown name)
		 * @throws basic_match_result_exception for an unknown name (PCRE2CPP_CHANGE_ASSERTS_TO_EXCEPTIONS)
		 */
		[[nodiscard]] string_type get_sub_result_value(const string_view_type name) const {
			return get_sub_result_value(_get_named_sub_result_idx(name));
		}

#pragma endregion
#pragma endregion

	private:
		/// @brief Maps every group with value with the function, groups without value become the default value.
		template<class T, class Func>
		[[nodiscard]] std::vector<T> _map_sub_results(const Func& func, const T& default_value) const {
			const sub_match_values& sub_results = get_sub_results();
			std::vector<T> values;
			values.reserve(sub_results.size());
				for (const auto& sub_result : sub_results) {
					values.push_back(sub_result.has_value() ? func(*sub_result) : default_value);
				}
			return values;
		}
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

/// @}
#endif // _PCRE2CPP_MATCH_RESULT_HPP_
