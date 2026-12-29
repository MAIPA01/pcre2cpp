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
#ifndef _PCRE2CPP_ERROR_HPP_
#define _PCRE2CPP_ERROR_HPP_

#include <pcre2cpp/config.hpp>

#include <pcre2cpp/errors/error_codes.hpp>
#include <pcre2cpp/types.hpp>
#include <pcre2cpp/utils/pcre2_data.hpp>
#include <pcre2cpp/utils/string_utils.hpp>

#include <array>
#include <cstddef>
#include <limits>
#include <string>
#include <string_view>

/**
 * @defgroup pcre2cpp_errors_error error
 * @ingroup pcre2cpp_errors
 * @brief Error of a function: the code, its offset and the message (<pcre2cpp/errors/error.hpp>).
 * @{
 */
namespace pcre2cpp {
	/**
	 * @brief Returns the message of a PCRE2 error code (see error_codes).
	 * @tparam Utf UTF type of the message
	 * @param error_code PCRE2 error code
	 * @return message in the string type of Utf, empty for an unknown error code
	 */
	template<utf_type Utf>
	[[nodiscard]] typename utils::pcre2_data<Utf>::string_type generate_error_message(const int error_code) {
		using pcre2_data_t			 = utils::pcre2_data<Utf>;
		using string_type			 = typename pcre2_data_t::string_type;
		using uchar_type			 = typename pcre2_data_t::uchar_type;
		using char_type				 = typename pcre2_data_t::string_char_type;

		// the longest message of PCRE2 has about 130 code units
		constexpr size_t buffer_size = 256;
		std::array<uchar_type, buffer_size> buffer {};
		const int size = pcre2_data_t::get_error_message(error_code, buffer.data(), buffer.size());
			// PCRE2_ERROR_BADDATA: unknown error code, PCRE2_ERROR_NOMEMORY: truncated (and terminated) message
			if (size == PCRE2_ERROR_BADDATA) { return string_type(); }
			if (size < 0) { return string_type(reinterpret_cast<const char_type*>(buffer.data())); }
		return string_type(reinterpret_cast<const char_type*>(buffer.data()), static_cast<size_t>(size));
	}

	/**
	 * @brief Returns the message of a PCRE2 error code with the offset of the error ("error at <offset> <message>").
	 * @tparam Utf UTF type of the message
	 * @param error_code PCRE2 error code
	 * @param error_offset offset of the error (e.g. in the pattern)
	 * @return message in the string type of Utf
	 */
	template<utf_type Utf>
	[[nodiscard]] typename utils::pcre2_data<Utf>::string_type generate_error_message(const int error_code,
	  const size_t error_offset) {
		using char_type = typename utils::pcre2_data<Utf>::string_char_type;
		return utils::widen_ascii<char_type>("error at " + std::to_string(error_offset) + " ") +
			   generate_error_message<Utf>(error_code);
	}

	/**
	 * @brief Converts a message of any UTF type to UTF-8 (std::string).
	 * @tparam Utf UTF type of the message
	 * @param message message to convert
	 * @return UTF-8 message (invalid code units are written as U+FFFD)
	 */
	template<utf_type Utf>
	[[nodiscard]] std::string convert_any_utf_to_utf8(const typename utils::pcre2_data<Utf>::string_view_type message) {
		return utils::to_utf8(message);
	}

	/**
	 * @brief Error of a function of pcre2cpp: the code of PCRE2 with the offset of the error.
	 * @details The message is created only when it is needed (get_message()).
	 * @tparam Utf UTF type of the message
	 */
	template<utf_type Utf>
	struct basic_error {
		/// @brief Offset of an error without a position.
		static constexpr size_t bad_offset = std::numeric_limits<size_t>::max();

		/// @brief Error code (error_codes::None: no error).
		error_codes code				   = error_codes::None;
		/// @brief Offset of the error in the text of the function, e.g. in the pattern (bad_offset without a position).
		size_t offset					   = bad_offset;

		/// @brief Returns the message, with the offset when the error has it (empty without an error).
		[[nodiscard]] typename utils::pcre2_data<Utf>::string_type get_message() const {
				if (code == error_codes::None) { return {}; }
			return offset == bad_offset ? generate_error_message<Utf>(static_cast<int>(code)) :
										  generate_error_message<Utf>(static_cast<int>(code), offset);
		}

		/// @brief Returns true for the same code and offset.
		[[nodiscard]] friend constexpr bool operator==(const basic_error& left, const basic_error& right) noexcept {
			return left.code == right.code && left.offset == right.offset;
		}

		/// @brief Returns true when the error has the code (also mstd::expected == error_codes, false for a value).
		[[nodiscard]] friend constexpr bool operator==(const basic_error& error, const error_codes error_code) noexcept {
			return error.code == error_code;
		}

		/// @brief Returns true when the error has another code.
		[[nodiscard]] friend constexpr bool operator!=(const basic_error& error, const error_codes error_code) noexcept {
			return !(error == error_code);
		}

		/// @brief Returns true for another code or offset.
		[[nodiscard]] friend constexpr bool operator!=(const basic_error& left, const basic_error& right) noexcept {
			return !(left == right);
		}
	};

	/// @brief basic_error for the default UTF type (also u8error, u16error and u32error).
	_PCRE2CPP_UTF_ALIASES(basic_error, error);
} // namespace pcre2cpp

/// @}
#endif // _PCRE2CPP_ERROR_HPP_
