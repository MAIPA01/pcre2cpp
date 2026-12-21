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
#ifndef _PCRE2CPP_DFA_MATCH_RESULT_HPP_
#define _PCRE2CPP_DFA_MATCH_RESULT_HPP_

#include <pcre2cpp/config.hpp>

#include <mstd/hash.hpp>

#include <pcre2cpp/exceptions/exceptions.hpp>
#include <pcre2cpp/match/match_error_codes.hpp>
#include <pcre2cpp/types.hpp>
#include <pcre2cpp/utils/match_offsets.hpp>
#include <pcre2cpp/utils/pcre2_data.hpp>
#include <pcre2cpp/utils/result_comparisons.hpp>

#include <cstddef>
#include <functional>
#include <limits>
#include <memory>
#include <string>
#include <utility>
#include <variant>
#include <vector>

/**
 * @defgroup pcre2cpp_match_dfa_match_result dfa_match_result
 * @ingroup pcre2cpp_match
 * @brief Result of a DFA match: every match starting at the first matching offset (<pcre2cpp/match/dfa_match_result.hpp>).
 * @{
 */
namespace pcre2cpp {
	/**
	 * @brief Result of basic_regex::dfa_match: an error code or every match found at the first offset where the pattern
	 * matches, the longest first.
	 * @details The DFA algorithm finds all matches which start at the same offset (the shorter ones are prefixes of the
	 * longest one) and does not set groups. The values are views of the searched text: the text has to outlive the
	 * result. Offsets are in code units of the UTF type: global from the beginning of the text, relative from the search
	 * offset.
	 * @tparam Utf UTF type
	 */
	template<utf_type Utf>
	class basic_dfa_match_result
		: public utils::result_comparisons<basic_dfa_match_result<Utf>, typename utils::pcre2_data<Utf>::string_view_type> {
	public:
		/// @brief Offset returned when there is no value (or an error).
		static constexpr size_t BadOffset = std::numeric_limits<size_t>::max();

		/// @brief String type of the UTF type.
		using string_type				  = typename utils::pcre2_data<Utf>::string_type;
		/// @brief String view type of the UTF type.
		using string_view_type			  = typename utils::pcre2_data<Utf>::string_view_type;

	private:
		friend class basic_regex<Utf>;
		friend struct utils::result_comparisons<basic_dfa_match_result, typename utils::pcre2_data<Utf>::string_view_type>;

#if _PCRE2CPP_HAS_EXCEPTIONS
		using _match_result_exception = basic_match_result_exception<Utf>;
#endif

		/// @brief Data of a result without error.
		struct _value_result_data {
			/// @brief Search offset.
			size_t search_offset   = BadOffset;
			/// @brief Offset of the matches relative to the search offset.
			size_t relative_offset = BadOffset;
			/// @brief The longest match, a view of the text (the other matches are its prefixes).
			string_view_type value;
			/// @brief Sizes of the matches, the longest first.
			std::vector<size_t> sizes;
		};

		/// @brief Error code or result data.
		std::variant<match_error_codes, _value_result_data> _data = _value_result_data();
		/// @brief Match data and workspace of the match (kept for dfa_match_options_bits::Restart and used again).
		std::shared_ptr<utils::basic_dfa_state<Utf>> _state;

		/// @brief Result with matches.
		basic_dfa_match_result(const size_t search_offset, const size_t relative_offset, const string_view_type value,
		  std::vector<size_t> sizes) noexcept
			: _data(_value_result_data { search_offset, relative_offset, value, std::move(sizes) }) {}

		/// @brief Returns the data of a result with value or nullptr.
		/// @brief Returns true for the same matches of the same text (a view of the same text) or the same error.
		[[nodiscard]] static bool _equals(const basic_dfa_match_result& left, const basic_dfa_match_result& right) noexcept {
				if (left.get_error_code() != right.get_error_code() || left.has_value() != right.has_value()) { return false; }
				if (!left.has_value()) { return true; }
			const _value_result_data& left_data	 = *left._value_data();
			const _value_result_data& right_data = *right._value_data();
			return left_data.value.data() == right_data.value.data() && left_data.sizes == right_data.sizes;
		}

		[[nodiscard]] const _value_result_data* _value_data() const noexcept {
			const auto* const data = std::get_if<_value_result_data>(&_data);
			return data != nullptr && !data->sizes.empty() ? data : nullptr;
		}

	public:
		/// @brief Result without error and without value.
		basic_dfa_match_result() noexcept = default;

		/**
		 * @brief Result with an error.
		 * @param error_code error of the match
		 */
		explicit basic_dfa_match_result(const match_error_codes error_code) noexcept : _data(error_code) {}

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

		/// @brief Returns true when the result holds no error.
		[[nodiscard]] bool has_result() const noexcept { return !has_error(); }

		/// @brief Returns true when the result has at least one match.
		[[nodiscard]] bool has_value() const noexcept { return _value_data() != nullptr; }

		/**
		 * @brief Returns the hash of the result (equal results have equal hashes, see operator==): the error code, the
		 * position in the text and the sizes of the matches.
		 */
		[[nodiscard]] size_t get_hash() const noexcept {
			size_t hash = std::hash<int>()(static_cast<int>(get_error_code()));
				if (!has_value()) { return hash; }
			const _value_result_data& data = *_value_data();
			mstd::hash_append(hash, static_cast<const void*>(data.value.data()));
			mstd::hash_range(hash, data.sizes.begin(), data.sizes.end());
			return hash;
		}

		/// @brief Returns the search offset (BadOffset without value).
		[[nodiscard]] size_t get_search_offset() const noexcept {
			const _value_result_data* const data = _value_data();
			return data != nullptr ? data->search_offset : BadOffset;
		}

		/// @brief Returns the number of matches (0 without value).
		[[nodiscard]] size_t get_matches_count() const noexcept {
			const _value_result_data* const data = _value_data();
			return data != nullptr ? data->sizes.size() : 0;
		}

		/// @brief Returns the offset of the matches from the beginning of the text (BadOffset without value).
		[[nodiscard]] size_t get_result_global_offset() const noexcept {
			const _value_result_data* const data = _value_data();
			return data != nullptr ? data->search_offset + data->relative_offset : BadOffset;
		}

		/// @brief Returns the offset of the matches relative to the search offset (BadOffset without value).
		[[nodiscard]] size_t get_result_relative_offset() const noexcept {
			const _value_result_data* const data = _value_data();
			return data != nullptr ? data->relative_offset : BadOffset;
		}

		/// @brief Returns the longest match, a view of the text (empty without value).
		[[nodiscard]] string_view_type get_result_value() const noexcept {
			const _value_result_data* const data = _value_data();
			return data != nullptr ? data->value : string_view_type();
		}

		/// @brief Returns the size of the longest match (0 without value).
		[[nodiscard]] size_t get_result_size() const noexcept { return get_result_value().size(); }

		/**
		 * @brief Returns the size of a match.
		 * @param idx index of the match (0 is the longest)
		 * @return size (0 for an index out of range)
		 */
		[[nodiscard]] size_t get_match_size(const size_t idx) const noexcept {
			const _value_result_data* const data = _value_data();
			return data != nullptr && idx < data->sizes.size() ? data->sizes[idx] : 0;
		}

		/**
		 * @brief Returns the value of a match, a view of the text.
		 * @param idx index of the match (0 is the longest)
		 * @return value (empty for an index out of range)
		 */
		[[nodiscard]] string_view_type get_match_value(const size_t idx) const noexcept {
			return get_result_value().substr(0, get_match_size(idx));
		}

		/// @brief Returns the sizes of all matches, the longest first (empty without value).
		[[nodiscard]] const std::vector<size_t>& get_matches_sizes() const noexcept {
			static const std::vector<size_t> NoSizes;
			const _value_result_data* const data = _value_data();
			return data != nullptr ? data->sizes : NoSizes;
		}

		/// @brief Returns the values of all matches (views of the text), the longest first (empty without value).
		[[nodiscard]] std::vector<string_view_type> get_matches_values() const {
			std::vector<string_view_type> values;
			values.reserve(get_matches_count());
				for (size_t i = 0; i != get_matches_count(); ++i) { values.push_back(get_match_value(i)); }
			return values;
		}
	};

#if _PCRE2CPP_HAS_UTF8
	/// @brief basic_dfa_match_result for UTF-8.
	using u8dfa_match_result = basic_dfa_match_result<utf_type::Utf8>;
#endif
#if _PCRE2CPP_HAS_UTF16
	/// @brief basic_dfa_match_result for UTF-16.
	using u16dfa_match_result = basic_dfa_match_result<utf_type::Utf16>;
#endif
#if _PCRE2CPP_HAS_UTF32
	/// @brief basic_dfa_match_result for UTF-32.
	using u32dfa_match_result = basic_dfa_match_result<utf_type::Utf32>;
#endif
	/// @brief basic_dfa_match_result for the default UTF type.
	using dfa_match_result = basic_dfa_match_result<DefaultUtfType>;
} // namespace pcre2cpp

/// @brief Hash of a DFA match result (equal results have equal hashes), e.g. for std::unordered_set of results.
template<pcre2cpp::utf_type Utf>
struct std::hash<pcre2cpp::basic_dfa_match_result<Utf>> {
	/// @brief Returns the hash of the result.
	[[nodiscard]] size_t operator()(const pcre2cpp::basic_dfa_match_result<Utf>& result) const noexcept {
		return result.get_hash();
	}
};

/// @}
#endif // _PCRE2CPP_DFA_MATCH_RESULT_HPP_
