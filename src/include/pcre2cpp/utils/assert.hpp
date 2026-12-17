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
#ifndef _PCRE2CPP_ASSERT_HPP_
#define _PCRE2CPP_ASSERT_HPP_

#include <pcre2cpp/config.hpp>

#include <mstd/assert_base.hpp>

#include <cstdio>
#include <string_view>

/**
 * @defgroup pcre2cpp_utils_assert assert
 * @ingroup pcre2cpp_utils
 * @brief Checks of wrong use of pcre2cpp (<pcre2cpp/utils/assert.hpp>).
 * @details A failed assert writes a message to stderr and stops in the debugger (debug builds with _DEBUG), the program
 * continues and the function returns an empty value. With PCRE2CPP_CHANGE_ASSERTS_TO_EXCEPTIONS the same checks throw
 * exceptions (<pcre2cpp/exceptions/exceptions.hpp>).
 * @{
 */
namespace pcre2cpp::utils {
	/**
	 * @brief Writes the message of a failed assert to stderr.
	 * @param message message (expression, place and the text of the assert)
	 */
	inline void log_assert(const std::string_view message) noexcept {
		std::fwrite(message.data(), sizeof(char), message.size(), stderr);
		std::fputc('\n', stderr);
	}
} // namespace pcre2cpp::utils

// pcre2cpp_assert is the only lower case macro of the library: it is used like a function (like assert and mstd_assert).
// The message is required, so the macro works without __VA_OPT__ (C++17).
#if defined(NDEBUG) && defined(PCRE2CPP_DISABLE_ASSERT_ON_RELEASE)
/**
 * @brief Assert of pcre2cpp, (void)0 in release builds with PCRE2CPP_DISABLE_ASSERT_ON_RELEASE.
 * @param expression checked expression
 * @param ... fmt format string and its arguments
 */
#define pcre2cpp_assert(expression, ...) MSTD_EMPTY_ASSERT_BASE(expression)
#else
/**
 * @brief Assert of pcre2cpp: writes a message to stderr and stops in the debugger (debug builds with _DEBUG) when the
 * expression is false.
 * @param expression checked expression
 * @param ... fmt format string and its arguments
 */
#define pcre2cpp_assert(expression, ...)                                                                                \
	MSTD_STOP_ASSERT_BASE(                                                                                              \
	  expression, [](const std::string_view assert_message) -> void { ::pcre2cpp::utils::log_assert(assert_message); }, \
	  __VA_ARGS__                                                                                                       \
	)
#endif

/// @}
#endif // _PCRE2CPP_ASSERT_HPP_
