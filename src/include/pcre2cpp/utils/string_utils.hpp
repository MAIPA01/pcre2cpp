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
#ifndef _PCRE2CPP_STRING_UTILS_HPP_
#define _PCRE2CPP_STRING_UTILS_HPP_

#include <pcre2cpp/config.hpp>

#include <cstddef>
#include <string>
#include <string_view>
#include <type_traits>

/**
 * @defgroup pcre2cpp_utils_string_utils string_utils
 * @ingroup pcre2cpp_utils
 * @brief Conversions between UTF-8, UTF-16 and UTF-32 used by messages (<pcre2cpp/utils/string_utils.hpp>).
 * @{
 */
namespace pcre2cpp::utils {
	/// @brief Replacement character written for invalid code units.
	inline constexpr char32_t replacement_character = U'\xFFFD';

	/**
	 * @brief Appends a code point to a UTF-8 string.
	 * @param out UTF-8 string
	 * @param code_point code point (invalid code points are written as U+FFFD)
	 */
	inline void append_utf8(std::string& out, char32_t code_point) {
			if (code_point > U'\x10FFFF' || (code_point >= U'\xD800' && code_point <= U'\xDFFF')) {
				code_point = replacement_character;
			}

			if (code_point < 0x80u) { out += static_cast<char>(code_point); }
			else if (code_point < 0x800u) {
				out += static_cast<char>(0xC0u | (code_point >> 6u));
				out += static_cast<char>(0x80u | (code_point & 0x3Fu));
			}
			else if (code_point < 0x1'0000u) {
				out += static_cast<char>(0xE0u | (code_point >> 12u));
				out += static_cast<char>(0x80u | ((code_point >> 6u) & 0x3Fu));
				out += static_cast<char>(0x80u | (code_point & 0x3Fu));
			}
			else {
				out += static_cast<char>(0xF0u | (code_point >> 18u));
				out += static_cast<char>(0x80u | ((code_point >> 12u) & 0x3Fu));
				out += static_cast<char>(0x80u | ((code_point >> 6u) & 0x3Fu));
				out += static_cast<char>(0x80u | (code_point & 0x3Fu));
			}
	}

	/**
	 * @brief Converts UTF-8, UTF-16 or UTF-32 text to UTF-8 (unpaired surrogates and invalid code points become U+FFFD).
	 * @tparam Char char, char16_t or char32_t
	 * @param text text to convert
	 * @return UTF-8 text
	 */
	template<class Char>
	[[nodiscard]] std::string to_utf8(const std::basic_string_view<Char> text) {
			if constexpr (std::is_same_v<Char, char>) { return std::string(text); }
			else {
				std::string result;
				result.reserve(text.size());
					for (size_t i = 0; i < text.size(); ++i) {
						auto code_point = static_cast<char32_t>(text[i]);
							if constexpr (std::is_same_v<Char, char16_t>) {
									// a high surrogate followed by a low surrogate is one code point
									if (code_point >= U'\xD800' && code_point <= U'\xDBFF' && i + 1 < text.size()) {
										const auto low = static_cast<char32_t>(text[i + 1]);
											if (low >= U'\xDC00' && low <= U'\xDFFF') {
												code_point = U'\x10000' + ((code_point - U'\xD800') << 10u) + (low - U'\xDC00');
												++i;
											}
									}
							}
						append_utf8(result, code_point);
					}
				return result;
			}
	}

	/**
	 * @brief Converts ASCII text to a string of another character type.
	 * @tparam Char character type of the result
	 * @param ascii ASCII text
	 * @return the same text as std::basic_string<Char>
	 */
	template<class Char>
	[[nodiscard]] std::basic_string<Char> widen_ascii(const std::string_view ascii) {
		std::basic_string<Char> result;
		result.reserve(ascii.size());
			for (const char character : ascii) { result += static_cast<Char>(static_cast<unsigned char>(character)); }
		return result;
	}
} // namespace pcre2cpp::utils

/// @}
#endif // _PCRE2CPP_STRING_UTILS_HPP_
