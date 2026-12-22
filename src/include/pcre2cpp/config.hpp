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
#ifndef _PCRE2CPP_CONFIG_HPP_
#define _PCRE2CPP_CONFIG_HPP_

/**
 * @defgroup pcre2cpp pcre2cpp
 * @brief C++ wrapper of the PCRE2 library (<pcre2cpp/pcre2cpp.hpp>, module pcre2cpp).
 */

/**
 * @defgroup pcre2cpp_main main
 * @ingroup pcre2cpp
 * @brief Configuration, version and forward declarations.
 */

/**
 * @defgroup pcre2cpp_main_config config
 * @ingroup pcre2cpp_main
 * @brief Version, standard detection and configuration macros (<pcre2cpp/config.hpp>).
 * @{
 */

/**
 * @namespace pcre2cpp
 * @brief Main namespace of the pcre2cpp library.
 */

/**
 * @namespace pcre2cpp::utils
 * @brief Implementation details of pcre2cpp (not a part of the public API).
 */

#pragma region VERSION
/// @brief Version of pcre2cpp (major, minor, patch).
/// @{
#define PCRE2CPP_VERSION_MAJOR 2
#define PCRE2CPP_VERSION_MINOR 0
#define PCRE2CPP_VERSION_PATCH 0
/// @}

#define _PCRE2CPP_STRINGIFY_HELPER(x) #x

#define _PCRE2CPP_VERSION_TO_STRING(major, minor, patch)                                                          \
	_PCRE2CPP_STRINGIFY_HELPER(major) "." _PCRE2CPP_STRINGIFY_HELPER(minor) "." _PCRE2CPP_STRINGIFY_HELPER(patch)
#define _PCRE2CPP_VERSION_TO_INT(major, minor, patch) (((major) * 10'000) + ((minor) * 100) + (patch))

/// @brief Version as "major.minor.patch".
#define PCRE2CPP_VERSION_STRING                                                                         \
	_PCRE2CPP_VERSION_TO_STRING(PCRE2CPP_VERSION_MAJOR, PCRE2CPP_VERSION_MINOR, PCRE2CPP_VERSION_PATCH)
/// @brief Version as major * 10000 + minor * 100 + patch.
#define PCRE2CPP_VERSION_INT _PCRE2CPP_VERSION_TO_INT(PCRE2CPP_VERSION_MAJOR, PCRE2CPP_VERSION_MINOR, PCRE2CPP_VERSION_PATCH)
/// @brief Same as PCRE2CPP_VERSION_STRING.
#define PCRE2CPP_VERSION PCRE2CPP_VERSION_STRING
#pragma endregion

#pragma region LAST_UPDATE
/// @brief Date of the last update (day, month, year).
/// @{
#define PCRE2CPP_LAST_UPDATE_DAY   19
#define PCRE2CPP_LAST_UPDATE_MONTH 12
#define PCRE2CPP_LAST_UPDATE_YEAR  2026
/// @}

#define _PCRE2CPP_LAST_UPDATE_DATE_HELPER(day, month, year)                                                    \
	_PCRE2CPP_STRINGIFY_HELPER(day) "." _PCRE2CPP_STRINGIFY_HELPER(month) "." _PCRE2CPP_STRINGIFY_HELPER(year)

/// @brief Date of the last update as "day.month.year".
#define PCRE2CPP_LAST_UPDATE_DATE                                                                                      \
	_PCRE2CPP_LAST_UPDATE_DATE_HELPER(PCRE2CPP_LAST_UPDATE_DAY, PCRE2CPP_LAST_UPDATE_MONTH, PCRE2CPP_LAST_UPDATE_YEAR)
#pragma endregion

#pragma region VERSION_CHECKS
// clang-format off
// value of __cplusplus (MSVC reports 199711L in __cplusplus unless /Zc:__cplusplus is used, _MSVC_LANG is correct).
#if defined(_MSVC_LANG) && _MSVC_LANG > __cplusplus
	#define _PCRE2CPP_CPLUSPLUS _MSVC_LANG
#else
	#define _PCRE2CPP_CPLUSPLUS __cplusplus
#endif

#if _PCRE2CPP_CPLUSPLUS < 201703L
	#error "pcre2cpp requires C++17 or newer"
#endif

#if __has_include(<version>)
	#include <version>
#endif
#include <type_traits>

// 1 in C++20 or newer (the newest available standard is used automatically, the API is the same).
#if _PCRE2CPP_CPLUSPLUS >= 202002L
	#define _PCRE2CPP_HAS_CXX20 1
#else
	#define _PCRE2CPP_HAS_CXX20 0
#endif

// 1 in C++23 or newer (GCC 13 reports 202100L and MSVC /std:c++latest 202004L for C++23).
#if _PCRE2CPP_CPLUSPLUS > 202002L
	#define _PCRE2CPP_HAS_CXX23 1
#else
	#define _PCRE2CPP_HAS_CXX23 0
#endif

// 1 in C++26 or newer. Compilers implement C++26 gradually: every feature of it also needs its own check (__cpp_*).
#if _PCRE2CPP_CPLUSPLUS > 202302L
	#define _PCRE2CPP_HAS_CXX26 1
#else
	#define _PCRE2CPP_HAS_CXX26 0
#endif

// 1 when the compiler supports the reflection of C++26 (GCC 16 with -std=c++26 -freflection)
#if defined(__cpp_impl_reflection) && defined(__cpp_lib_reflection) && defined(__cpp_expansion_statements)
	#define _PCRE2CPP_HAS_REFLECTION 1
#else
	#define _PCRE2CPP_HAS_REFLECTION 0
#endif

/**
 * @brief Template with a constraint: a requires clause (C++20 concepts) or std::enable_if (C++17).
 * @param class_name name of the template parameter
 * @param condition constraint of the parameter
 */
#if _PCRE2CPP_HAS_CXX20
	#define _PCRE2CPP_ENABLE_IF_TEMPLATE(class_name, condition) \
		template<class class_name>                              \
		requires (condition)
	/// @brief constexpr since C++20.
	#define _PCRE2CPP_CONSTEXPR20 constexpr
#else
	#define _PCRE2CPP_ENABLE_IF_TEMPLATE(class_name, condition) \
		template<class class_name, std::enable_if_t<(condition), bool> = true>
	#define _PCRE2CPP_CONSTEXPR20
#endif

#if _PCRE2CPP_HAS_CXX23
	/// @brief constexpr since C++23.
	#define _PCRE2CPP_CONSTEXPR23 constexpr
#else
	#define _PCRE2CPP_CONSTEXPR23
#endif

/**
 * @brief Definition of a deleted function with a reason shown by the compiler (C++26, GCC 15 and Clang 19).
 * @param reason string literal
 */
#if _PCRE2CPP_HAS_CXX26 && defined(__cpp_deleted_function)
	#define _PCRE2CPP_DELETE(reason) delete (reason)
#else
	#define _PCRE2CPP_DELETE(reason) delete
#endif
// clang-format on
#pragma endregion

#pragma region ERROR_HANDLING
// wrong use of pcre2cpp (e.g. a compile error of a pattern, a missing named group) throws exceptions with
// PCRE2CPP_CHANGE_ASSERTS_TO_EXCEPTIONS, otherwise it is reported by pcre2cpp_assert; _PCRE2CPP_NOEXCEPT is noexcept
// without exceptions
#ifdef PCRE2CPP_CHANGE_ASSERTS_TO_EXCEPTIONS
#define _PCRE2CPP_HAS_EXCEPTIONS 1
#define _PCRE2CPP_HAS_ASSERTS	 0
#define _PCRE2CPP_NOEXCEPT
#else
#define _PCRE2CPP_HAS_EXCEPTIONS 0
#define _PCRE2CPP_HAS_ASSERTS	 1
#define _PCRE2CPP_NOEXCEPT		 noexcept
#endif

// 1 when the compiler supports exceptions (not -fno-exceptions): exceptions thrown by callouts and the recursion guard
// are caught and rethrown after PCRE2 returns (they cannot pass through the C code of PCRE2)
#if defined(__cpp_exceptions) || defined(__EXCEPTIONS) || defined(_CPPUNWIND)
#define _PCRE2CPP_HAS_TRY_CATCH 1
#else
#define _PCRE2CPP_HAS_TRY_CATCH 0
#endif
#pragma endregion

#pragma region UTF_SUPPORT
// supported code unit widths of PCRE2: UTF-8 (8-bit library), UTF-16 (16-bit) and UTF-32 (32-bit), every one can be
// disabled with PCRE2CPP_DISABLE_UTF8/16/32
#ifdef PCRE2CPP_DISABLE_UTF8
#define _PCRE2CPP_HAS_UTF8 0
#define _PCRE2CPP_UTF8_ALIAS(basic_type, name)
#else
#define _PCRE2CPP_HAS_UTF8					   1
#define _PCRE2CPP_UTF8_ALIAS(basic_type, name) using u8##name = basic_type<utf_type::Utf8>;
#endif

#ifdef PCRE2CPP_DISABLE_UTF16
#define _PCRE2CPP_HAS_UTF16 0
#define _PCRE2CPP_UTF16_ALIAS(basic_type, name)
#else
#define _PCRE2CPP_HAS_UTF16						1
#define _PCRE2CPP_UTF16_ALIAS(basic_type, name) using u16##name = basic_type<utf_type::Utf16>;
#endif

#ifdef PCRE2CPP_DISABLE_UTF32
#define _PCRE2CPP_HAS_UTF32 0
#define _PCRE2CPP_UTF32_ALIAS(basic_type, name)
#else
#define _PCRE2CPP_HAS_UTF32						1
#define _PCRE2CPP_UTF32_ALIAS(basic_type, name) using u32##name = basic_type<utf_type::Utf32>;
#endif

#if !_PCRE2CPP_HAS_UTF8 && !_PCRE2CPP_HAS_UTF16 && !_PCRE2CPP_HAS_UTF32
#error "pcre2cpp: at least one of UTF-8, UTF-16 and UTF-32 has to be enabled"
#endif

// aliases of a template of pcre2cpp: u8<name>, u16<name> and u32<name> of the enabled UTF types and <name> of the
// default UTF type, e.g. _PCRE2CPP_UTF_ALIASES(basic_regex, regex);
#define _PCRE2CPP_UTF_ALIASES(basic_type, name) \
	_PCRE2CPP_UTF8_ALIAS(basic_type, name)      \
	_PCRE2CPP_UTF16_ALIAS(basic_type, name)     \
	_PCRE2CPP_UTF32_ALIAS(basic_type, name)     \
	using name = basic_type<DefaultUtfType>

// pcre2.h declares the functions of every code unit width (pcre2_compile_8, pcre2_compile_16, ...) with 0
#ifndef PCRE2_CODE_UNIT_WIDTH
#define PCRE2_CODE_UNIT_WIDTH 0
#endif
#pragma endregion

/// @}
#endif // _PCRE2CPP_CONFIG_HPP_
