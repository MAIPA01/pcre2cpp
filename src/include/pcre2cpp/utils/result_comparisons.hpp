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
#ifndef _PCRE2CPP_RESULT_COMPARISONS_HPP_
#define _PCRE2CPP_RESULT_COMPARISONS_HPP_

#include <pcre2cpp/config.hpp>

#include <pcre2cpp/exceptions/exceptions.hpp>
#include <pcre2cpp/match/match_error_codes.hpp>
#include <pcre2cpp/types.hpp>
#include <pcre2cpp/utils/pcre2_data.hpp>

#include <type_traits>
#include <utility>

/**
 * @defgroup pcre2cpp_utils_result_comparisons result_comparisons
 * @ingroup pcre2cpp_utils
 * @brief Comparisons and errors of results (<pcre2cpp/utils/result_comparisons.hpp>).
 * @{
 */

namespace pcre2cpp::utils {
	/**
	 * @brief Comparisons of a result (base of a result type): with a result (Result::_equals: the same match of the same
	 * text or the same error), with an error code (get_error_code()) and with a text (the value of a match).
	 * @tparam Result result type with _equals, get_error_code, has_value and get_result_value
	 * @tparam StringView string view type of the result
	 */
	template<class Result, class StringView>
	struct result_comparisons {
	private:
		friend Result;

		/// @brief Only the result type derives from it.
		result_comparisons() noexcept = default;

		/// @brief Result::_equals (a function: friends of a friend cannot use private members).
		[[nodiscard]] static bool _is_same(const Result& left, const Result& right) noexcept {
			return Result::_equals(left, right);
		}

	public:
		/// @brief Returns true for the same match of the same text or the same error.
		[[nodiscard]] friend bool operator==(const Result& left, const Result& right) noexcept { return _is_same(left, right); }

		/// @brief Returns true when the result has the error code (match_error_codes::None: no error).
		[[nodiscard]] friend bool operator==(const Result& result, const match_error_codes error_code) noexcept {
			return result.get_error_code() == error_code;
		}

		/// @brief Returns true when the result has a match with the value (like std::optional and a value).
		[[nodiscard]] friend bool operator==(const Result& result, const StringView value) noexcept {
			return result.has_value() && result.get_result_value() == value;
		}

#if !_PCRE2CPP_HAS_CXX20
		/// @brief Returns true for different matches or errors.
		[[nodiscard]] friend bool operator!=(const Result& left, const Result& right) noexcept { return !(left == right); }

		/// @brief Returns true when the result has another error code.
		[[nodiscard]] friend bool operator!=(const Result& result, const match_error_codes error_code) noexcept {
			return !(result == error_code);
		}

		/// @brief Returns true when the result has no match with the value.
		[[nodiscard]] friend bool operator!=(const Result& result, const StringView value) noexcept { return !(result == value); }

		/// @brief Returns true when the result has the error code.
		[[nodiscard]] friend bool operator==(const match_error_codes error_code, const Result& result) noexcept {
			return result == error_code;
		}

		/// @brief Returns true when the result has a match with the value.
		[[nodiscard]] friend bool operator==(const StringView value, const Result& result) noexcept { return result == value; }

		/// @brief Returns true when the result has another error code.
		[[nodiscard]] friend bool operator!=(const match_error_codes error_code, const Result& result) noexcept {
			return !(result == error_code);
		}

		/// @brief Returns true when the result has no match with the value.
		[[nodiscard]] friend bool operator!=(const StringView value, const Result& result) noexcept { return !(result == value); }
#endif
	};

	/// @brief True when the result type has get_error_offset() (its error message has the offset of the error).
	template<class Result, class = void>
	inline constexpr bool has_error_offset_v = false;

	/// @brief True when the result type has get_error_offset() (its error message has the offset of the error).
	template<class Result>
	inline constexpr bool has_error_offset_v<Result, std::void_t<decltype(std::declval<const Result&>().get_error_offset())>> =
	  true;

	/**
	 * @brief Errors of a result (base of a result type): the message and the exception of the error.
	 * @tparam Result result type with has_error() and get_error_code() (and get_error_offset() returning
	 * Result::bad_offset for an error without offset, when the message can have the offset of the error)
	 * @tparam Utf UTF type of the message
	 * @tparam Exception exception thrown by throw_error()
	 */
	template<class Result, utf_type Utf, template<utf_type> class Exception>
	struct result_errors {
	private:
		friend Result;

		/// @brief Only the result type derives from it.
		result_errors() noexcept = default;

		/// @brief Returns the result.
		[[nodiscard]] const Result& _self() const noexcept { return static_cast<const Result&>(*this); }

	public:
		/// @brief Returns true when the result holds no error (it can still have no value).
		[[nodiscard]] bool has_result() const noexcept { return !_self().has_error(); }

		/// @brief Returns the message of the error (with the offset of the error when it has one, empty without error).
		[[nodiscard]] typename pcre2_data<Utf>::string_type get_error_message() const {
				if (!_self().has_error()) { return {}; }
			const int error_code = static_cast<int>(_self().get_error_code());
				if constexpr (has_error_offset_v<Result>) {
					const size_t offset = _self().get_error_offset();
						if (offset != Result::bad_offset) { return generate_error_message<Utf>(error_code, offset); }
				}
			return generate_error_message<Utf>(error_code);
		}

#if _PCRE2CPP_HAS_EXCEPTIONS
		/**
		 * @brief Throws the error of the result (does nothing without error).
		 * @throws Exception with the message of the error
		 */
		void throw_error() const {
				if (_self().has_error()) { throw Exception<Utf>(get_error_message()); }
		}
#endif
	};
} // namespace pcre2cpp::utils

/// @}

#endif // _PCRE2CPP_RESULT_COMPARISONS_HPP_
