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
#ifndef _PCRE2CPP_SUBSTITUTE_RESULT_HPP_
#define _PCRE2CPP_SUBSTITUTE_RESULT_HPP_

#include <pcre2cpp/config.hpp>

#include <pcre2cpp/exceptions/exceptions.hpp>
#include <pcre2cpp/match/match_error_codes.hpp>
#include <pcre2cpp/types.hpp>
#include <pcre2cpp/utils/pcre2_data.hpp>

#include <cstddef>
#include <limits>
#include <string>
#include <utility>
#include <variant>

/**
 * @defgroup pcre2cpp_substitute_substitute_result substitute_result
 * @ingroup pcre2cpp_substitute
 * @brief Result of a substitution: the new text and the number of replacements (<pcre2cpp/substitute/substitute_result.hpp>).
 * @{
 */
namespace pcre2cpp {
	/**
	 * @brief Result of basic_regex::substitute: an error code or the new text with the number of replacements.
	 * @details Without a match the result has no error, the text is unchanged and the number of replacements is 0.
	 * @tparam Utf UTF type
	 */
	template<utf_type Utf>
	class basic_substitute_result {
	public:
		/// @brief Offset returned when there is no offset of the error.
		static constexpr size_t BadOffset = std::numeric_limits<size_t>::max();

		/// @brief String type of the UTF type.
		using string_type				  = typename utils::pcre2_data<Utf>::string_type;

	private:
		friend class basic_regex<Utf>;

#if _PCRE2CPP_HAS_EXCEPTIONS
		using _substitute_result_exception = basic_substitute_result_exception<Utf>;
#endif

		/// @brief Data of a result without error.
		struct _value_result_data {
			/// @brief New text.
			string_type value;
			/// @brief Number of replacements.
			size_t substitutions_count = 0;
		};

		/// @brief Error code or result data.
		std::variant<match_error_codes, _value_result_data> _data = _value_result_data();
		/// @brief Offset of the error in the replacement (BadOffset when the error is not in the replacement).
		size_t _error_offset									  = BadOffset;

		/// @brief Result with the new text.
		basic_substitute_result(string_type value, const size_t substitutions_count) noexcept
			: _data(_value_result_data { std::move(value), substitutions_count }) {}

		/// @brief Result with an error and its offset in the replacement.
		basic_substitute_result(const match_error_codes error_code, const size_t error_offset) noexcept
			: _data(error_code), _error_offset(error_offset) {}

		/// @brief Returns an empty string (returned by reference for an error).
		[[nodiscard]] static const string_type& _empty_string() noexcept {
			static const string_type EmptyString;
			return EmptyString;
		}

	public:
		/// @brief Result without error: empty text, no replacements.
		basic_substitute_result() noexcept = default;

		/**
		 * @brief Result with an error.
		 * @param error_code error of the substitution
		 */
		explicit basic_substitute_result(const match_error_codes error_code) noexcept : _data(error_code) {}

		/// @brief Returns true when the result holds an error.
		[[nodiscard]] bool has_error() const noexcept { return std::holds_alternative<match_error_codes>(_data); }

		/// @brief Returns the error code (match_error_codes::None without error).
		[[nodiscard]] match_error_codes get_error_code() const noexcept {
				if (const auto* const error = std::get_if<match_error_codes>(&_data)) { return *error; }
			return match_error_codes::None;
		}

		/// @brief Returns the offset of a syntax error in the replacement (BadOffset for other errors and without error).
		[[nodiscard]] size_t get_error_offset() const noexcept { return has_error() ? _error_offset : BadOffset; }

		/// @brief Returns the message of the error (with its offset in the replacement when it has one, empty without error).
		[[nodiscard]] string_type get_error_message() const {
				if (!has_error()) { return string_type(); }
			const int error_code = static_cast<int>(get_error_code());
				if (_error_offset != BadOffset) { return generate_error_message<Utf>(error_code, _error_offset); }
			return generate_error_message<Utf>(error_code);
		}

#if _PCRE2CPP_HAS_EXCEPTIONS
		/**
		 * @brief Throws the error of the result (does nothing without error).
		 * @throws basic_substitute_result_exception with the message of the error
		 */
		void throw_error() const {
				if (!has_error()) { return; }
			throw _substitute_result_exception(get_error_message());
		}
#endif

		/// @brief Returns true when the result holds no error.
		[[nodiscard]] bool has_result() const noexcept { return !has_error(); }

		/// @brief Returns the new text (empty for an error).
		[[nodiscard]] const string_type& get_result_value() const noexcept {
			const auto* const data = std::get_if<_value_result_data>(&_data);
			return data != nullptr ? data->value : _empty_string();
		}

		/// @brief Returns the number of replacements (0 for an error).
		[[nodiscard]] size_t get_substitutions_count() const noexcept {
			const auto* const data = std::get_if<_value_result_data>(&_data);
			return data != nullptr ? data->substitutions_count : 0;
		}
	};

#if _PCRE2CPP_HAS_UTF8
	/// @brief basic_substitute_result for UTF-8.
	using u8substitute_result = basic_substitute_result<utf_type::Utf8>;
#endif
#if _PCRE2CPP_HAS_UTF16
	/// @brief basic_substitute_result for UTF-16.
	using u16substitute_result = basic_substitute_result<utf_type::Utf16>;
#endif
#if _PCRE2CPP_HAS_UTF32
	/// @brief basic_substitute_result for UTF-32.
	using u32substitute_result = basic_substitute_result<utf_type::Utf32>;
#endif
	/// @brief basic_substitute_result for the default UTF type.
	using substitute_result = basic_substitute_result<DefaultUtfType>;
} // namespace pcre2cpp

/// @}
#endif // _PCRE2CPP_SUBSTITUTE_RESULT_HPP_
