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
#ifndef _PCRE2CPP_PCRE2_DATA_HPP_
#define _PCRE2CPP_PCRE2_DATA_HPP_

#include <pcre2cpp/config.hpp>

#include <pcre2cpp/types.hpp>

#include <pcre2.h>

// clang-format off
#if !defined(PCRE2_MAJOR) || !defined(PCRE2_MINOR) || PCRE2_MAJOR < 10 || (PCRE2_MAJOR == 10 && PCRE2_MINOR < 47)
	#error "pcre2cpp requires PCRE2 10.47 or newer"
#endif
// clang-format on

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

/**
 * @defgroup pcre2cpp_utils utils
 * @ingroup pcre2cpp
 * @brief UTF types and the translation of PCRE2 types and functions for every code unit width.
 */

/**
 * @defgroup pcre2cpp_utils_pcre2_data pcre2_data
 * @ingroup pcre2cpp_utils
 * @brief UTF types and PCRE2 types and functions for every code unit width (<pcre2cpp/utils/pcre2_data.hpp>).
 * @{
 */
namespace pcre2cpp {
	/**
	 * @brief Supported UTF types: code unit widths of the PCRE2 library.
	 * @details The values without the deprecated names are available only when the UTF type is enabled
	 * (PCRE2CPP_DISABLE_UTF8, PCRE2CPP_DISABLE_UTF16 and PCRE2CPP_DISABLE_UTF32 disable them).
	 */
	enum class utf_type : uint8_t {
#if _PCRE2CPP_HAS_UTF8
		/// @brief UTF-8 (8-bit PCRE2 library, std::string).
		Utf8									   = 8,
		/// @brief Deprecated name of Utf8.
		UTF_8 [[deprecated("use utf_type::Utf8")]] = Utf8, // NOLINT(readability-identifier-naming)
#endif
#if _PCRE2CPP_HAS_UTF16
		/// @brief UTF-16 (16-bit PCRE2 library, std::u16string).
		Utf16										 = 16,
		/// @brief Deprecated name of Utf16.
		UTF_16 [[deprecated("use utf_type::Utf16")]] = Utf16, // NOLINT(readability-identifier-naming)
#endif
#if _PCRE2CPP_HAS_UTF32
		/// @brief UTF-32 (32-bit PCRE2 library, std::u32string).
		Utf32										 = 32,
		/// @brief Deprecated name of Utf32.
		UTF_32 [[deprecated("use utf_type::Utf32")]] = Utf32, // NOLINT(readability-identifier-naming)
#endif
	/// @brief The lowest enabled value (between MinNum and MaxNum are gaps: loops skip the values whose to_string is "UNKNOWN").
#if _PCRE2CPP_HAS_UTF8
		MinNum = Utf8,
#elif _PCRE2CPP_HAS_UTF16
		MinNum = Utf16,
#else
		MinNum = Utf32,
#endif
	/// @brief The highest enabled value.
#if _PCRE2CPP_HAS_UTF32
		MaxNum = Utf32
#elif _PCRE2CPP_HAS_UTF16
		MaxNum = Utf16
#else
		MaxNum = Utf8
#endif
	};

	/// @brief Returns the name of the value ("UNKNOWN" for a value without a name, e.g. a value out of range).
	[[nodiscard]] constexpr std::string_view to_string(const utf_type value) noexcept {
			// one case when only one UTF type is enabled
			// NOLINTNEXTLINE(readability-trivial-switch)
			switch (value) {
#if _PCRE2CPP_HAS_UTF8
			case utf_type::Utf8: return "Utf8";
#endif
#if _PCRE2CPP_HAS_UTF16
			case utf_type::Utf16: return "Utf16";
#endif
#if _PCRE2CPP_HAS_UTF32
			case utf_type::Utf32: return "Utf32";
#endif
			}
		return "UNKNOWN";
	}

	/// @brief Default UTF type of regex, match_result, ...: UTF-8 if it is enabled, otherwise UTF-16, otherwise UTF-32.
	inline constexpr utf_type DefaultUtfType =
#if _PCRE2CPP_HAS_UTF8
	  utf_type::Utf8;
#elif _PCRE2CPP_HAS_UTF16
	  utf_type::Utf16;
#else
	  utf_type::Utf32;
#endif

	/// @brief Deprecated name of DefaultUtfType.
	[[deprecated("use DefaultUtfType")]] inline constexpr utf_type default_utf_type = // NOLINT(readability-identifier-naming)
	  DefaultUtfType;
} // namespace pcre2cpp

namespace pcre2cpp::utils {
	/**
	 * @brief Types and functions of the PCRE2 library for the code unit width of a UTF type.
	 * @details Specializations exist for every enabled UTF type. The functions call the functions of PCRE2 with the
	 * suffix of the width (pcre2_compile_8, pcre2_compile_16, ...), so they work with static and shared PCRE2 and can be
	 * inlined.
	 * @tparam Utf UTF type
	 */
	template<utf_type Utf>
	struct pcre2_data {};

	/**
	 * @brief Calls the function for every enabled UTF type with std::integral_constant<utf_type, Utf> (e.g. to free the
	 * memory of every PCRE2 library).
	 * @param func function called with the UTF type as its argument
	 */
	template<class Func>
	constexpr void for_each_utf(Func&& func) {
#if _PCRE2CPP_HAS_UTF8
		func(std::integral_constant<utf_type, utf_type::Utf8>());
#endif
#if _PCRE2CPP_HAS_UTF16
		func(std::integral_constant<utf_type, utf_type::Utf16>());
#endif
#if _PCRE2CPP_HAS_UTF32
		func(std::integral_constant<utf_type, utf_type::Utf32>());
#endif
	}

// Specialization of pcre2_data for one code unit width (the same code for 8, 16 and 32 bits).
// NOLINTBEGIN(bugprone-macro-parentheses)
#define _PCRE2CPP_PCRE2_DATA(UTF, WIDTH, STRING, NAME_TABLE_OFFSET)                                                              \
	template<>                                                                                                                   \
	struct pcre2_data<UTF> {                                                                                                     \
		/** @brief Compiled pattern. */                                                                                          \
		using code_type							= pcre2_code_##WIDTH;                                                            \
		/** @brief Compile context. */                                                                                           \
		using compile_ctx_type					= pcre2_compile_context_##WIDTH;                                                 \
		/** @brief General context. */                                                                                           \
		using general_ctx_type					= pcre2_general_context_##WIDTH;                                                 \
		/** @brief Convert context. */                                                                                           \
		using convert_ctx_type					= pcre2_convert_context_##WIDTH;                                                 \
		/** @brief Match data (offsets of the match and its groups). */                                                          \
		using match_data_type					= pcre2_match_data_##WIDTH;                                                      \
		/** @brief Match context. */                                                                                             \
		using match_ctx_type					= pcre2_match_context_##WIDTH;                                                   \
		/** @brief Data of a callout during a match. */                                                                          \
		using callout_block_type				= pcre2_callout_block_##WIDTH;                                                   \
		/** @brief Data of a callout of a compiled pattern (pcre2_callout_enumerate). */                                         \
		using callout_enumerate_block_type		= pcre2_callout_enumerate_block_##WIDTH;                                         \
		/** @brief Data of a callout of a substitution. */                                                                       \
		using substitute_callout_block_type		= pcre2_substitute_callout_block_##WIDTH;                                        \
		/** @brief JIT stack. */                                                                                                 \
		using jit_stack_type					= pcre2_jit_stack_##WIDTH;                                                       \
		/** @brief Pointer to a PCRE2 string. */                                                                                 \
		using sptr_type							= PCRE2_SPTR##WIDTH;                                                             \
		/** @brief Code unit of PCRE2. */                                                                                        \
		using uchar_type						= PCRE2_UCHAR##WIDTH;                                                            \
		/** @brief C++ string. */                                                                                                \
		using string_type						= STRING;                                                                        \
		/** @brief C++ string view. */                                                                                           \
		using string_view_type					= std::basic_string_view<string_type::value_type>;                               \
		/** @brief C++ character. */                                                                                             \
		using string_char_type					= string_type::value_type;                                                       \
                                                                                                                                 \
		/** @brief UTF type. */                                                                                                  \
		static constexpr utf_type Utf			= UTF;                                                                           \
		/** @brief Code unit width in bits. */                                                                                   \
		static constexpr size_t UtfSize			= WIDTH;                                                                         \
		/** @brief Code units before the name in an entry of the name table (the number of the group). */                        \
		static constexpr size_t NameTableOffset = NAME_TABLE_OFFSET;                                                             \
                                                                                                                                 \
		/** @brief pcre2_compile. */                                                                                             \
		static code_type* compile(const sptr_type pattern, const size_t length, const uint32_t options, int* const error_code,   \
		  size_t* const error_offset, compile_ctx_type* const context) noexcept {                                                \
			return pcre2_compile_##WIDTH(pattern, length, options, error_code, error_offset, context);                           \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_code_free. */                                                                                           \
		static void code_free(code_type* const code) noexcept { pcre2_code_free_##WIDTH(code); }                                 \
                                                                                                                                 \
		/** @brief pcre2_match_data_create_from_pattern. */                                                                      \
		static match_data_type* match_data_from_pattern(const code_type* const code, general_ctx_type* const context) noexcept { \
			return pcre2_match_data_create_from_pattern_##WIDTH(code, context);                                                  \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_match_data_free. */                                                                                     \
		static void match_data_free(match_data_type* const match_data) noexcept { pcre2_match_data_free_##WIDTH(match_data); }   \
                                                                                                                                 \
		/** @brief pcre2_match. */                                                                                               \
		static int match(const code_type* const code, const sptr_type subject, const size_t length, const size_t start_offset,   \
		  const uint32_t options, match_data_type* const match_data, match_ctx_type* const context) noexcept {                   \
			return pcre2_match_##WIDTH(code, subject, length, start_offset, options, match_data, context);                       \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_get_ovector_pointer. */                                                                                 \
		static size_t* get_ovector_ptr(match_data_type* const match_data) noexcept {                                             \
			return pcre2_get_ovector_pointer_##WIDTH(match_data);                                                                \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_get_ovector_count. */                                                                                   \
		static uint32_t get_ovector_count(match_data_type* const match_data) noexcept {                                          \
			return pcre2_get_ovector_count_##WIDTH(match_data);                                                                  \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_get_error_message. */                                                                                   \
		static int get_error_message(const int error_code, uchar_type* const buffer, const size_t size) noexcept {               \
			return pcre2_get_error_message_##WIDTH(error_code, buffer, size);                                                    \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_pattern_info. */                                                                                        \
		static int get_info(const code_type* const code, const uint32_t what, void* const where) noexcept {                      \
			return pcre2_pattern_info_##WIDTH(code, what, where);                                                                \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_next_match: the offset and the options of the next match after a match, false when there is no next     \
		 * match. */                                                                                                             \
		static bool next_match(match_data_type* const match_data, size_t* const offset, uint32_t* const options) noexcept {      \
			return pcre2_next_match_##WIDTH(match_data, offset, options) != 0;                                                   \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_get_startchar. */                                                                                       \
		static size_t get_startchar(match_data_type* const match_data) noexcept {                                                \
			return pcre2_get_startchar_##WIDTH(match_data);                                                                      \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_get_mark. */                                                                                            \
		static sptr_type get_mark(match_data_type* const match_data) noexcept { return pcre2_get_mark_##WIDTH(match_data); }     \
                                                                                                                                 \
		/** @brief pcre2_get_match_data_size. */                                                                                 \
		static size_t get_match_data_size(match_data_type* const match_data) noexcept {                                          \
			return pcre2_get_match_data_size_##WIDTH(match_data);                                                                \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_get_match_data_heapframes_size. */                                                                      \
		static size_t get_match_data_heapframes_size(match_data_type* const match_data) noexcept {                               \
			return pcre2_get_match_data_heapframes_size_##WIDTH(match_data);                                                     \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_jit_match. */                                                                                           \
		static int jit_match(const code_type* const code, const sptr_type subject, const size_t length,                          \
		  const size_t start_offset, const uint32_t options, match_data_type* const match_data,                                  \
		  match_ctx_type* const context) noexcept {                                                                              \
			return pcre2_jit_match_##WIDTH(code, subject, length, start_offset, options, match_data, context);                   \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_jit_free_unused_memory. */                                                                              \
		static void jit_free_unused_memory(general_ctx_type* const context) noexcept {                                           \
			pcre2_jit_free_unused_memory_##WIDTH(context);                                                                       \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_maketables. */                                                                                          \
		static const uint8_t* maketables(general_ctx_type* const context) noexcept { return pcre2_maketables_##WIDTH(context); } \
                                                                                                                                 \
		/** @brief pcre2_maketables_free. */                                                                                     \
		static void maketables_free(general_ctx_type* const context, const uint8_t* const tables) noexcept {                     \
			pcre2_maketables_free_##WIDTH(context, tables);                                                                      \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_set_character_tables. */                                                                                \
		static int set_character_tables(compile_ctx_type* const context, const uint8_t* const tables) noexcept {                 \
			return pcre2_set_character_tables_##WIDTH(context, tables);                                                          \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_general_context_create. */                                                                              \
		static general_ctx_type* general_context_create(void* (*const allocate)(size_t, void*),                                  \
		  void (*const deallocate)(void*, void*), void* const data) noexcept {                                                   \
			return pcre2_general_context_create_##WIDTH(allocate, deallocate, data);                                             \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_general_context_free. */                                                                                \
		static void general_context_free(general_ctx_type* const context) noexcept {                                             \
			pcre2_general_context_free_##WIDTH(context);                                                                         \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_convert_context_create. */                                                                              \
		static convert_ctx_type* convert_context_create(general_ctx_type* const context) noexcept {                              \
			return pcre2_convert_context_create_##WIDTH(context);                                                                \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_convert_context_free. */                                                                                \
		static void convert_context_free(convert_ctx_type* const context) noexcept {                                             \
			pcre2_convert_context_free_##WIDTH(context);                                                                         \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_set_glob_escape. */                                                                                     \
		static int set_glob_escape(convert_ctx_type* const context, const uint32_t value) noexcept {                             \
			return pcre2_set_glob_escape_##WIDTH(context, value);                                                                \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_set_glob_separator. */                                                                                  \
		static int set_glob_separator(convert_ctx_type* const context, const uint32_t value) noexcept {                          \
			return pcre2_set_glob_separator_##WIDTH(context, value);                                                             \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_pattern_convert. */                                                                                     \
		static int pattern_convert(const sptr_type pattern, const size_t length, const uint32_t options,                         \
		  uchar_type** const buffer, size_t* const buffer_length, convert_ctx_type* const context) noexcept {                    \
			return pcre2_pattern_convert_##WIDTH(pattern, length, options, buffer, buffer_length, context);                      \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_converted_pattern_free. */                                                                              \
		static void converted_pattern_free(uchar_type* const pattern) noexcept {                                                 \
			pcre2_converted_pattern_free_##WIDTH(pattern);                                                                       \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_code_copy_with_tables. */                                                                               \
		static code_type* code_copy_with_tables(const code_type* const code) noexcept {                                          \
			return pcre2_code_copy_with_tables_##WIDTH(code);                                                                    \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_code_copy. */                                                                                           \
		static code_type* code_copy(const code_type* const code) noexcept { return pcre2_code_copy_##WIDTH(code); }              \
                                                                                                                                 \
		/** @brief pcre2_match_data_create. */                                                                                   \
		static match_data_type* match_data_create(const uint32_t pairs, general_ctx_type* const context) noexcept {              \
			return pcre2_match_data_create_##WIDTH(pairs, context);                                                              \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_dfa_match. */                                                                                           \
		static int dfa_match(const code_type* const code, const sptr_type subject, const size_t length,                          \
		  const size_t start_offset, const uint32_t options, match_data_type* const match_data, match_ctx_type* const context,   \
		  int* const workspace, const size_t workspace_size) noexcept {                                                          \
			return pcre2_dfa_match_##WIDTH(code, subject, length, start_offset, options, match_data, context, workspace,         \
			  workspace_size);                                                                                                   \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_substitute. */                                                                                          \
		static int substitute(const code_type* const code, const sptr_type subject, const size_t length,                         \
		  const size_t start_offset, const uint32_t options, match_data_type* const match_data, match_ctx_type* const context,   \
		  const sptr_type replacement, const size_t replacement_length, uchar_type* const buffer,                                \
		  size_t* const buffer_length) noexcept {                                                                                \
			return pcre2_substitute_##WIDTH(code, subject, length, start_offset, options, match_data, context, replacement,      \
			  replacement_length, buffer, buffer_length);                                                                        \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_callout_enumerate. */                                                                                   \
		static int callout_enumerate(const code_type* const code, int (*const callback)(callout_enumerate_block_type*, void*),   \
		  void* const data) noexcept {                                                                                           \
			return pcre2_callout_enumerate_##WIDTH(code, callback, data);                                                        \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_config. */                                                                                              \
		static int config(const uint32_t what, void* const where) noexcept { return pcre2_config_##WIDTH(what, where); }         \
                                                                                                                                 \
		/** @brief pcre2_compile_context_create. */                                                                              \
		static compile_ctx_type* compile_context_create(general_ctx_type* const context) noexcept {                              \
			return pcre2_compile_context_create_##WIDTH(context);                                                                \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_compile_context_free. */                                                                                \
		static void compile_context_free(compile_ctx_type* const context) noexcept {                                             \
			pcre2_compile_context_free_##WIDTH(context);                                                                         \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_set_newline. */                                                                                         \
		static int set_newline(compile_ctx_type* const context, const uint32_t value) noexcept {                                 \
			return pcre2_set_newline_##WIDTH(context, value);                                                                    \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_set_bsr. */                                                                                             \
		static int set_bsr(compile_ctx_type* const context, const uint32_t value) noexcept {                                     \
			return pcre2_set_bsr_##WIDTH(context, value);                                                                        \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_set_max_pattern_length. */                                                                              \
		static int set_max_pattern_length(compile_ctx_type* const context, const size_t value) noexcept {                        \
			return pcre2_set_max_pattern_length_##WIDTH(context, value);                                                         \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_set_max_pattern_compiled_length. */                                                                     \
		static int set_max_pattern_compiled_length(compile_ctx_type* const context, const size_t value) noexcept {               \
			return pcre2_set_max_pattern_compiled_length_##WIDTH(context, value);                                                \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_set_max_varlookbehind. */                                                                               \
		static int set_max_varlookbehind(compile_ctx_type* const context, const uint32_t value) noexcept {                       \
			return pcre2_set_max_varlookbehind_##WIDTH(context, value);                                                          \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_set_parens_nest_limit. */                                                                               \
		static int set_parens_nest_limit(compile_ctx_type* const context, const uint32_t value) noexcept {                       \
			return pcre2_set_parens_nest_limit_##WIDTH(context, value);                                                          \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_set_compile_extra_options. */                                                                           \
		static int set_compile_extra_options(compile_ctx_type* const context, const uint32_t value) noexcept {                   \
			return pcre2_set_compile_extra_options_##WIDTH(context, value);                                                      \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_set_optimize. */                                                                                        \
		static int set_optimize(compile_ctx_type* const context, const uint32_t value) noexcept {                                \
			return pcre2_set_optimize_##WIDTH(context, value);                                                                   \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_set_compile_recursion_guard. */                                                                         \
		static int set_compile_recursion_guard(compile_ctx_type* const context, int (*const guard)(uint32_t, void*),             \
		  void* const data) noexcept {                                                                                           \
			return pcre2_set_compile_recursion_guard_##WIDTH(context, guard, data);                                              \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_match_context_create. */                                                                                \
		static match_ctx_type* match_context_create(general_ctx_type* const context) noexcept {                                  \
			return pcre2_match_context_create_##WIDTH(context);                                                                  \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_match_context_free. */                                                                                  \
		static void match_context_free(match_ctx_type* const context) noexcept { pcre2_match_context_free_##WIDTH(context); }    \
                                                                                                                                 \
		/** @brief pcre2_set_match_limit. */                                                                                     \
		static int set_match_limit(match_ctx_type* const context, const uint32_t value) noexcept {                               \
			return pcre2_set_match_limit_##WIDTH(context, value);                                                                \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_set_depth_limit. */                                                                                     \
		static int set_depth_limit(match_ctx_type* const context, const uint32_t value) noexcept {                               \
			return pcre2_set_depth_limit_##WIDTH(context, value);                                                                \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_set_heap_limit. */                                                                                      \
		static int set_heap_limit(match_ctx_type* const context, const uint32_t value) noexcept {                                \
			return pcre2_set_heap_limit_##WIDTH(context, value);                                                                 \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_set_offset_limit. */                                                                                    \
		static int set_offset_limit(match_ctx_type* const context, const size_t value) noexcept {                                \
			return pcre2_set_offset_limit_##WIDTH(context, value);                                                               \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_set_callout. */                                                                                         \
		static int set_callout(match_ctx_type* const context, int (*const callout)(callout_block_type*, void*),                  \
		  void* const data) noexcept {                                                                                           \
			return pcre2_set_callout_##WIDTH(context, callout, data);                                                            \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_set_substitute_callout. */                                                                              \
		static int set_substitute_callout(match_ctx_type* const context,                                                         \
		  int (*const callout)(substitute_callout_block_type*, void*), void* const data) noexcept {                              \
			return pcre2_set_substitute_callout_##WIDTH(context, callout, data);                                                 \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_set_substitute_case_callout. */                                                                         \
		static int set_substitute_case_callout(match_ctx_type* const context,                                                    \
		  size_t (*const callout)(sptr_type, size_t, uchar_type*, size_t, int, void*), void* const data) noexcept {              \
			return pcre2_set_substitute_case_callout_##WIDTH(context, callout, data);                                            \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_jit_compile. */                                                                                         \
		static int jit_compile(code_type* const code, const uint32_t options) noexcept {                                         \
			return pcre2_jit_compile_##WIDTH(code, options);                                                                     \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_jit_stack_create. */                                                                                    \
		static jit_stack_type* jit_stack_create(const size_t start_size, const size_t max_size,                                  \
		  general_ctx_type* const context) noexcept {                                                                            \
			return pcre2_jit_stack_create_##WIDTH(start_size, max_size, context);                                                \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_jit_stack_free. */                                                                                      \
		static void jit_stack_free(jit_stack_type* const stack) noexcept { pcre2_jit_stack_free_##WIDTH(stack); }                \
                                                                                                                                 \
		/** @brief pcre2_jit_stack_assign with a function which returns the JIT stack of a match. */                             \
		static void jit_stack_assign(match_ctx_type* const context, jit_stack_type* (*const callback)(void*),                    \
		  void* const data) noexcept {                                                                                           \
			pcre2_jit_stack_assign_##WIDTH(context, callback, data);                                                             \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_serialize_encode. */                                                                                    \
		static int32_t serialize_encode(const code_type** const codes, const int32_t count, uint8_t** const bytes,               \
		  size_t* const size, general_ctx_type* const context) noexcept {                                                        \
			return pcre2_serialize_encode_##WIDTH(codes, count, bytes, size, context);                                           \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_serialize_decode. */                                                                                    \
		static int32_t serialize_decode(code_type** const codes, const int32_t count, const uint8_t* const bytes,                \
		  general_ctx_type* const context) noexcept {                                                                            \
			return pcre2_serialize_decode_##WIDTH(codes, count, bytes, context);                                                 \
		}                                                                                                                        \
                                                                                                                                 \
		/** @brief pcre2_serialize_free. */                                                                                      \
		static void serialize_free(uint8_t* const bytes) noexcept { pcre2_serialize_free_##WIDTH(bytes); }                       \
                                                                                                                                 \
		/** @brief pcre2_serialize_get_number_of_codes. */                                                                       \
		static int32_t serialize_get_number_of_codes(const uint8_t* const bytes) noexcept {                                      \
			return pcre2_serialize_get_number_of_codes_##WIDTH(bytes);                                                           \
		}                                                                                                                        \
	}
	// NOLINTEND(bugprone-macro-parentheses)

#if _PCRE2CPP_HAS_UTF8
	/// @brief PCRE2 types and functions for UTF-8 (the number of a group takes 2 code units in the name table).
	_PCRE2CPP_PCRE2_DATA(utf_type::Utf8, 8, std::string, 2);
	/// @brief pcre2_data for UTF-8.
	using u8pcre2_data = pcre2_data<utf_type::Utf8>;
#endif

#if _PCRE2CPP_HAS_UTF16
	/// @brief PCRE2 types and functions for UTF-16.
	_PCRE2CPP_PCRE2_DATA(utf_type::Utf16, 16, std::u16string, 1);
	/// @brief pcre2_data for UTF-16.
	using u16pcre2_data = pcre2_data<utf_type::Utf16>;
#endif

#if _PCRE2CPP_HAS_UTF32
	/// @brief PCRE2 types and functions for UTF-32.
	_PCRE2CPP_PCRE2_DATA(utf_type::Utf32, 32, std::u32string, 1);
	/// @brief pcre2_data for UTF-32.
	using u32pcre2_data = pcre2_data<utf_type::Utf32>;
#endif

#undef _PCRE2CPP_PCRE2_DATA
} // namespace pcre2cpp::utils

/// @}
#endif // _PCRE2CPP_PCRE2_DATA_HPP_
