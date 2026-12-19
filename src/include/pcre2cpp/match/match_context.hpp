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
#ifndef _PCRE2CPP_MATCH_CONTEXT_HPP_
#define _PCRE2CPP_MATCH_CONTEXT_HPP_

#include <pcre2cpp/config.hpp>

#include <pcre2cpp/match/callout.hpp>
#include <pcre2cpp/substitute/substitute_options.hpp>
#include <pcre2cpp/types.hpp>
#include <pcre2cpp/utils/pcre2_data.hpp>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <utility>

/**
 * @defgroup pcre2cpp_match_match_context match_context
 * @ingroup pcre2cpp_match
 * @brief Settings of matching: limits, callouts and the JIT stack (<pcre2cpp/match/match_context.hpp>).
 * @{
 */
namespace pcre2cpp {
	/**
	 * @brief Settings of matching (PCRE2 match context): limits, callouts and the JIT stack.
	 * @details A value type given to basic_regex::set_match_context: every match, DFA match and substitution of the
	 * regex uses it. Every copy of the regex creates its own PCRE2 match context and JIT stack from it, so copies can be
	 * used by different threads (the callout functions are shared by the copies). A setting which was not set keeps the
	 * default of PCRE2 (the getters return std::nullopt then). The setters return the context, so they can be chained.
	 * An exception thrown by a callout function abandons the match and is rethrown by the function of the regex.
	 * @tparam Utf UTF type
	 */
	template<utf_type Utf>
	class basic_match_context {
	public:
		/// @brief String type of the UTF type.
		using string_type					= typename utils::pcre2_data<Utf>::string_type;
		/// @brief String view type of the UTF type.
		using string_view_type				= typename utils::pcre2_data<Utf>::string_view_type;
		/// @brief Data of a callout during a match.
		using callout_block_type			= basic_callout_block<Utf>;
		/// @brief Data of a callout of a substitution.
		using substitute_callout_block_type = basic_substitute_callout_block<Utf>;
		/// @brief Callout of a match: (?C) in the pattern (the return values are described in the callout module).
		using callout_function				= std::function<int(const callout_block_type&)>;
		/// @brief Callout of a substitution, called after every replacement.
		using substitute_callout_function	= std::function<int(const substitute_callout_block_type&)>;
		/**
		 * @brief Case transformation of a substitution with substitute_options_bits::Extended (\\U, \\L, \\u, \\l): returns
		 * the transformed text (std::nullopt is an error: match_error_codes::ReplaceCase).
		 */
		using substitute_case_function =
		  std::function<std::optional<string_type>(string_view_type input, substitute_case operation)>;

	private:
		/// @brief Maximum number of calls of the internal match function.
		std::optional<uint32_t> _match_limit;
		/// @brief Maximum depth of nested backtracking.
		std::optional<uint32_t> _depth_limit;
		/// @brief Maximum heap memory of a match in KiB.
		std::optional<uint32_t> _heap_limit;
		/// @brief Maximum offset where a match can start (compile_options_bits::UseOffsetLimit).
		std::optional<size_t> _offset_limit;
		/// @brief Initial and maximum size of the JIT stack (0: the default stack of PCRE2, 32 KiB on the machine stack).
		size_t _jit_stack_start_size = 0;
		/// @brief Maximum size of the JIT stack.
		size_t _jit_stack_max_size	 = 0;
		/// @brief Callout of a match.
		callout_function _callout;
		/// @brief Callout of a substitution.
		substitute_callout_function _substitute_callout;
		/// @brief Case callout of a substitution.
		substitute_case_function _substitute_case_callout;

	public:
		/**
		 * @brief Sets the maximum number of calls of the internal match function (match_error_codes::MatchLimit).
		 * @param value limit (the default of PCRE2 is 10000000)
		 * @return this context
		 */
		basic_match_context& set_match_limit(const uint32_t value) noexcept {
			_match_limit = value;
			return *this;
		}

		/// @brief Returns the match limit (std::nullopt: the default of PCRE2).
		[[nodiscard]] std::optional<uint32_t> get_match_limit() const noexcept { return _match_limit; }

		/**
		 * @brief Sets the maximum depth of nested backtracking (match_error_codes::DepthLimit).
		 * @param value limit (the default of PCRE2 is 10000000)
		 * @return this context
		 */
		basic_match_context& set_depth_limit(const uint32_t value) noexcept {
			_depth_limit = value;
			return *this;
		}

		/// @brief Returns the depth limit (std::nullopt: the default of PCRE2).
		[[nodiscard]] std::optional<uint32_t> get_depth_limit() const noexcept { return _depth_limit; }

		/**
		 * @brief Sets the maximum heap memory used by a match (match_error_codes::HeapLimit).
		 * @param value limit in KiB (the default of PCRE2 is 20000000)
		 * @return this context
		 */
		basic_match_context& set_heap_limit(const uint32_t value) noexcept {
			_heap_limit = value;
			return *this;
		}

		/// @brief Returns the heap limit in KiB (std::nullopt: the default of PCRE2).
		[[nodiscard]] std::optional<uint32_t> get_heap_limit() const noexcept { return _heap_limit; }

		/**
		 * @brief Sets the maximum offset where an unanchored match can start (requires compile_options_bits::UseOffsetLimit,
		 * otherwise matches fail with match_error_codes::BadOffsetLimit).
		 * @param value limit (from the beginning of the text)
		 * @return this context
		 */
		basic_match_context& set_offset_limit(const size_t value) noexcept {
			_offset_limit = value;
			return *this;
		}

		/// @brief Returns the offset limit (std::nullopt: no limit).
		[[nodiscard]] std::optional<size_t> get_offset_limit() const noexcept { return _offset_limit; }

		/**
		 * @brief Sets the size of the JIT stack of the regex (only for patterns compiled with basic_regex::jit_compile).
		 * @details Without it PCRE2 uses 32 KiB on the machine stack, too small for some patterns
		 * (match_error_codes::JITStackLimit). 0 for both sizes removes the stack.
		 * @param start_size initial size in bytes
		 * @param max_size maximum size in bytes (at least start_size)
		 * @return this context
		 */
		basic_match_context& set_jit_stack(const size_t start_size, const size_t max_size) noexcept {
			_jit_stack_start_size = start_size;
			_jit_stack_max_size	  = max_size < start_size ? start_size : max_size;
			return *this;
		}

		/// @brief Returns the initial size of the JIT stack (0: the default stack of PCRE2).
		[[nodiscard]] size_t get_jit_stack_start_size() const noexcept { return _jit_stack_start_size; }

		/// @brief Returns the maximum size of the JIT stack (0: the default stack of PCRE2).
		[[nodiscard]] size_t get_jit_stack_max_size() const noexcept { return _jit_stack_max_size; }

		/**
		 * @brief Sets the callout of a match: called for (?C) items of the pattern (an empty function removes it).
		 * @param callout callout function
		 * @return this context
		 */
		basic_match_context& set_callout(callout_function callout) noexcept {
			_callout = std::move(callout);
			return *this;
		}

		/// @brief Returns the callout of a match (empty: none).
		[[nodiscard]] const callout_function& get_callout() const noexcept { return _callout; }

		/**
		 * @brief Sets the callout of a substitution: called after every replacement (an empty function removes it).
		 * @param callout callout function
		 * @return this context
		 */
		basic_match_context& set_substitute_callout(substitute_callout_function callout) noexcept {
			_substitute_callout = std::move(callout);
			return *this;
		}

		/// @brief Returns the callout of a substitution (empty: none).
		[[nodiscard]] const substitute_callout_function& get_substitute_callout() const noexcept { return _substitute_callout; }

		/**
		 * @brief Sets the case transformation of substitutions (an empty function: the default case rules of PCRE2).
		 * @param callout case function
		 * @return this context
		 */
		basic_match_context& set_substitute_case_callout(substitute_case_function callout) noexcept {
			_substitute_case_callout = std::move(callout);
			return *this;
		}

		/// @brief Returns the case transformation of substitutions (empty: none).
		[[nodiscard]] const substitute_case_function& get_substitute_case_callout() const noexcept {
			return _substitute_case_callout;
		}
	};

#if _PCRE2CPP_HAS_UTF8
	/// @brief basic_match_context for UTF-8.
	using u8match_context = basic_match_context<utf_type::Utf8>;
#endif
#if _PCRE2CPP_HAS_UTF16
	/// @brief basic_match_context for UTF-16.
	using u16match_context = basic_match_context<utf_type::Utf16>;
#endif
#if _PCRE2CPP_HAS_UTF32
	/// @brief basic_match_context for UTF-32.
	using u32match_context = basic_match_context<utf_type::Utf32>;
#endif
	/// @brief basic_match_context for the default UTF type.
	using match_context = basic_match_context<DefaultUtfType>;
} // namespace pcre2cpp

/// @}
#endif // _PCRE2CPP_MATCH_CONTEXT_HPP_
