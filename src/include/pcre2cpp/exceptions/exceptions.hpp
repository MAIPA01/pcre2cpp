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
#ifndef _PCRE2CPP_EXCEPTIONS_HPP_
#define _PCRE2CPP_EXCEPTIONS_HPP_

#include <pcre2cpp/config.hpp>

#include <pcre2cpp/types.hpp>
#include <pcre2cpp/utils/pcre2_data.hpp>
#include <pcre2cpp/utils/string_utils.hpp>

#include <array>
#include <cstddef>
#include <string>
#include <string_view>

#if _PCRE2CPP_HAS_EXCEPTIONS
#include <stdexcept>
#endif

/**
 * @defgroup pcre2cpp_exceptions exceptions
 * @ingroup pcre2cpp
 * @brief Error messages of PCRE2 and exceptions of pcre2cpp.
 */

/**
 * @defgroup pcre2cpp_exceptions_exceptions exceptions
 * @ingroup pcre2cpp_exceptions
 * @brief Error messages of PCRE2 and exceptions thrown with PCRE2CPP_CHANGE_ASSERTS_TO_EXCEPTIONS
 * (<pcre2cpp/exceptions/exceptions.hpp>).
 * @{
 */
namespace pcre2cpp {
	/**
	 * @brief Returns the message of a PCRE2 error code (compile errors and match_error_codes).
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

#if _PCRE2CPP_HAS_EXCEPTIONS
#pragma region PCRE2CPP_EXCEPTION

	/**
	 * @brief Base class of the exceptions of pcre2cpp.
	 * @details what() returns the message in UTF-8, get_error() in the string type of the UTF type.
	 * @tparam Utf UTF type
	 */
	template<utf_type Utf>
	class basic_pcre2cpp_exception : public std::runtime_error {
	private:
		using _string_type		= typename utils::pcre2_data<Utf>::string_type;
		using _string_view_type = typename utils::pcre2_data<Utf>::string_view_type;

		/// @brief Error message.
		_string_type _message;

	public:
		/**
		 * @brief Exception with a message.
		 * @param message error message
		 */
		explicit basic_pcre2cpp_exception(const _string_view_type message)
			: std::runtime_error(convert_any_utf_to_utf8<Utf>(message)), _message(message) {}

		/**
		 * @brief Exception with the message of a PCRE2 error code.
		 * @param error_code PCRE2 error code
		 */
		explicit basic_pcre2cpp_exception(const int error_code)
			: basic_pcre2cpp_exception(_string_view_type(generate_error_message<Utf>(error_code))) {}

		/**
		 * @brief Exception with the message of a PCRE2 error code and the offset of the error.
		 * @param error_code PCRE2 error code
		 * @param error_offset offset of the error
		 */
		basic_pcre2cpp_exception(const int error_code, const size_t error_offset)
			: basic_pcre2cpp_exception(_string_view_type(generate_error_message<Utf>(error_code, error_offset))) {}

		/// @brief Returns the error message in the string type of the UTF type.
		[[nodiscard]] const _string_type& get_error() const noexcept { return _message; }
	};

	/// @brief basic_pcre2cpp_exception for the default UTF type (also u8pcre2cpp_exception, u16pcre2cpp_exception and
	/// u32pcre2cpp_exception).
	_PCRE2CPP_UTF_ALIASES(basic_pcre2cpp_exception, pcre2cpp_exception);
#pragma endregion

#pragma region REGEX_EXCEPTION

	/**
	 * @brief Exception thrown when a pattern cannot be compiled.
	 * @tparam Utf UTF type
	 */
	template<utf_type Utf>
	class basic_regex_exception : public basic_pcre2cpp_exception<Utf> {
	public:
		/// @brief Constructors of basic_pcre2cpp_exception (a message, an error code, an error code and its offset).
		using basic_pcre2cpp_exception<Utf>::basic_pcre2cpp_exception;
	};

	/// @brief basic_regex_exception for the default UTF type (also u8regex_exception, u16regex_exception and
	/// u32regex_exception).
	_PCRE2CPP_UTF_ALIASES(basic_regex_exception, regex_exception);
#pragma endregion

#pragma region MATCH_RESULT_EXCEPTION

	/**
	 * @brief Exception thrown by a match result: a missing group or the error of the match (throw_error()).
	 * @tparam Utf UTF type
	 */
	template<utf_type Utf>
	class basic_match_result_exception : public basic_pcre2cpp_exception<Utf> {
	public:
		/// @brief Constructors of basic_pcre2cpp_exception (a message, an error code, an error code and its offset).
		using basic_pcre2cpp_exception<Utf>::basic_pcre2cpp_exception;
	};

	/// @brief basic_match_result_exception for the default UTF type (also u8match_result_exception,
	/// u16match_result_exception and u32match_result_exception).
	_PCRE2CPP_UTF_ALIASES(basic_match_result_exception, match_result_exception);
#pragma endregion

#pragma region SUBSTITUTE_RESULT_EXCEPTION

	/**
	 * @brief Exception thrown by a substitute result: the error of the substitution (throw_error()).
	 * @tparam Utf UTF type
	 */
	template<utf_type Utf>
	class basic_substitute_result_exception : public basic_pcre2cpp_exception<Utf> {
	public:
		/// @brief Constructors of basic_pcre2cpp_exception (a message, an error code, an error code and its offset).
		using basic_pcre2cpp_exception<Utf>::basic_pcre2cpp_exception;
	};

	/// @brief basic_substitute_result_exception for the default UTF type (also u8substitute_result_exception,
	/// u16substitute_result_exception and u32substitute_result_exception).
	_PCRE2CPP_UTF_ALIASES(basic_substitute_result_exception, substitute_result_exception);
#pragma endregion
#endif
} // namespace pcre2cpp

/// @}
#endif // _PCRE2CPP_EXCEPTIONS_HPP_
