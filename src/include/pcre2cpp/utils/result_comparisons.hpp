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

#include <pcre2cpp/match/match_error_codes.hpp>

#include <cstddef>

/**
 * @defgroup pcre2cpp_utils_result_comparisons result_comparisons
 * @ingroup pcre2cpp_utils
 * @brief Comparisons of match results (<pcre2cpp/utils/result_comparisons.hpp>).
 * @{
 */

namespace pcre2cpp::utils {
	/// @brief Adds a hash to a combined hash (like boost::hash_combine).
	constexpr void hash_combine(size_t& hash, const size_t value) noexcept {
		hash ^= value + 0x9E37'79B9u + (hash << 6u) + (hash >> 2u);
	}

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

	public:
		/// @brief Returns true for the same match of the same text or the same error.
		[[nodiscard]] friend bool operator==(const Result& left, const Result& right) noexcept {
			return Result::_equals(left, right);
		}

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
} // namespace pcre2cpp::utils

/// @}

#endif // _PCRE2CPP_RESULT_COMPARISONS_HPP_
