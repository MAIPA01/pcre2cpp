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
#ifndef _PCRE2CPP_COMPILE_CONTEXT_HPP_
#define _PCRE2CPP_COMPILE_CONTEXT_HPP_

#include <pcre2cpp/config.hpp>

#include <pcre2cpp/memory/character_tables.hpp>
#include <pcre2cpp/memory/general_context.hpp>
#include <pcre2cpp/regex/compile_options.hpp>

#include <pcre2.h>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string_view>
#include <utility>
#include <vector>

/**
 * @defgroup pcre2cpp_regex_compile_context compile_context
 * @ingroup pcre2cpp_regex
 * @brief Settings of compiling a pattern: newline, limits, extra options (<pcre2cpp/regex/compile_context.hpp>).
 * @{
 */
namespace pcre2cpp {
	/// @brief Character sequences recognized as a newline (^, $, . and \\N in multiline mode).
	enum class newline_type : uint8_t {
		/// @brief Carriage return only
		Cr		= PCRE2_NEWLINE_CR,
		/// @brief Linefeed only
		Lf		= PCRE2_NEWLINE_LF,
		/// @brief CR followed by LF only
		CrLf	= PCRE2_NEWLINE_CRLF,
		/// @brief Any Unicode newline sequence
		Any		= PCRE2_NEWLINE_ANY,
		/// @brief Any of CR, LF, or CRLF
		AnyCrLf = PCRE2_NEWLINE_ANYCRLF,
		/// @brief The NUL character (binary zero)
		Nul		= PCRE2_NEWLINE_NUL,
		/// @brief The lowest value (for loops from MinNum to MaxNum, every value between them has a name).
		MinNum	= Cr,
		/// @brief The highest value.
		MaxNum	= Nul
	};

	/// @brief Returns the name of the value ("UNKNOWN" for a value without a name, e.g. a value out of range).
	[[nodiscard]] constexpr std::string_view to_string(const newline_type value) noexcept {
			switch (value) {
			case newline_type::Cr:		return "Cr";
			case newline_type::Lf:		return "Lf";
			case newline_type::CrLf:	return "CrLf";
			case newline_type::Any:		return "Any";
			case newline_type::AnyCrLf: return "AnyCrLf";
			case newline_type::Nul:		return "Nul";
			}
		return "UNKNOWN";
	}

	/// @brief Characters matched by \\R.
	enum class bsr_type : uint8_t {
		/// @brief Any Unicode line ending sequence
		Unicode = PCRE2_BSR_UNICODE,
		/// @brief CR, LF, or CRLF only
		AnyCrLf = PCRE2_BSR_ANYCRLF,
		/// @brief The lowest value (for loops from MinNum to MaxNum, every value between them has a name).
		MinNum	= Unicode,
		/// @brief The highest value.
		MaxNum	= AnyCrLf
	};

	/// @brief Returns the name of the value ("UNKNOWN" for a value without a name, e.g. a value out of range).
	[[nodiscard]] constexpr std::string_view to_string(const bsr_type value) noexcept {
			switch (value) {
			case bsr_type::Unicode: return "Unicode";
			case bsr_type::AnyCrLf: return "AnyCrLf";
			}
		return "UNKNOWN";
	}

	/// @brief Optimizations of compiling and matching a pattern (compile_context::set_optimize).
	enum class optimize_directive : uint8_t {
		/// @brief Disable all optimizations
		None			 = PCRE2_OPTIMIZATION_NONE,
		/// @brief Enable all optimizations (default)
		Full			 = PCRE2_OPTIMIZATION_FULL,
		/// @brief Enable auto-possessification of repeats
		AutoPossess		 = PCRE2_AUTO_POSSESS,
		/// @brief Disable auto-possessification (like compile_options_bits::NoAutoPossess)
		AutoPossessOff	 = PCRE2_AUTO_POSSESS_OFF,
		/// @brief Enable automatic anchoring of patterns starting with .*
		DotStarAnchor	 = PCRE2_DOTSTAR_ANCHOR,
		/// @brief Disable automatic anchoring of .* (like compile_options_bits::NoDotStarAnchor)
		DotStarAnchorOff = PCRE2_DOTSTAR_ANCHOR_OFF,
		/// @brief Enable start-up optimizations of matching
		StartOptimize	 = PCRE2_START_OPTIMIZE,
		/// @brief Disable start-up optimizations (like compile_options_bits::NoStartOptimize)
		StartOptimizeOff = PCRE2_START_OPTIMIZE_OFF,
		/// @brief The lowest value (between MinNum and MaxNum are gaps: loops skip the values whose to_string is "UNKNOWN").
		MinNum			 = None,
		/// @brief The highest value.
		MaxNum			 = StartOptimizeOff
	};

	/// @brief Returns the name of the value ("UNKNOWN" for a value without a name, e.g. a value out of range).
	[[nodiscard]] constexpr std::string_view to_string(const optimize_directive value) noexcept {
			switch (value) {
			case optimize_directive::None:			   return "None";
			case optimize_directive::Full:			   return "Full";
			case optimize_directive::AutoPossess:	   return "AutoPossess";
			case optimize_directive::AutoPossessOff:   return "AutoPossessOff";
			case optimize_directive::DotStarAnchor:	   return "DotStarAnchor";
			case optimize_directive::DotStarAnchorOff: return "DotStarAnchorOff";
			case optimize_directive::StartOptimize:	   return "StartOptimize";
			case optimize_directive::StartOptimizeOff: return "StartOptimizeOff";
			}
		return "UNKNOWN";
	}

	/**
	 * @brief Settings of compiling a pattern (PCRE2 compile context): newline, \\R, limits, extra options, a recursion
	 * guard, character tables and the allocator.
	 * @details A value type passed to the constructor of basic_regex (the same context can compile patterns of every UTF
	 * type). A setting which was not set keeps the default of PCRE2 (the getters return std::nullopt then). The setters
	 * return the context, so they can be chained.
	 */
	class compile_context {
	public:
		/**
		 * @brief Function called when the nesting depth of parentheses grows during compiling.
		 * @details It returns true when compiling can continue, false stops it with the compile error
		 * PCRE2_ERROR_PARENTHESES_STACK_CHECK. An exception thrown by it stops compiling and is rethrown by the
		 * constructor of basic_regex.
		 */
		using recursion_guard_function = std::function<bool(uint32_t depth)>;

	private:
		/// @brief Newline sequence.
		std::optional<newline_type> _newline;
		/// @brief Characters matched by \\R.
		std::optional<bsr_type> _bsr;
		/// @brief Maximum length of a pattern in code units.
		std::optional<size_t> _max_pattern_length;
		/// @brief Maximum size of a compiled pattern in bytes.
		std::optional<size_t> _max_pattern_compiled_length;
		/// @brief Maximum length of a variable-length lookbehind.
		std::optional<uint32_t> _max_varlookbehind;
		/// @brief Maximum nesting depth of parentheses.
		std::optional<uint32_t> _parens_nest_limit;
		/// @brief Extra compile options.
		extra_compile_options _extra_options = extra_compile_options_bits::None;
		/// @brief Optimization directives in the order of setting.
		std::vector<optimize_directive> _optimize_directives;
		/// @brief Recursion guard (empty: none).
		recursion_guard_function _recursion_guard;
		/// @brief Allocator of the compiled pattern and of the memory of the regex.
		general_context _general_context;
		/// @brief Character tables.
		character_tables _character_tables;

	public:
		/**
		 * @brief Sets the newline sequence (default: the build option of PCRE2, ANY for the PCRE2 downloaded by pcre2cpp).
		 * @param value newline sequence
		 * @return this context
		 */
		compile_context& set_newline(const newline_type value) noexcept {
			_newline = value;
			return *this;
		}

		/// @brief Returns the newline sequence (std::nullopt: the default of PCRE2).
		[[nodiscard]] std::optional<newline_type> get_newline() const noexcept { return _newline; }

		/**
		 * @brief Sets the characters matched by \\R.
		 * @param value characters matched by \\R
		 * @return this context
		 */
		compile_context& set_bsr(const bsr_type value) noexcept {
			_bsr = value;
			return *this;
		}

		/// @brief Returns the characters matched by \\R (std::nullopt: the default of PCRE2).
		[[nodiscard]] std::optional<bsr_type> get_bsr() const noexcept { return _bsr; }

		/**
		 * @brief Sets the maximum length of a pattern (a longer pattern is a compile error).
		 * @param value maximum length in code units
		 * @return this context
		 */
		compile_context& set_max_pattern_length(const size_t value) noexcept {
			_max_pattern_length = value;
			return *this;
		}

		/// @brief Returns the maximum length of a pattern (std::nullopt: no limit).
		[[nodiscard]] std::optional<size_t> get_max_pattern_length() const noexcept { return _max_pattern_length; }

		/**
		 * @brief Sets the maximum size of a compiled pattern (a larger pattern is a compile error).
		 * @param value maximum size in bytes
		 * @return this context
		 */
		compile_context& set_max_pattern_compiled_length(const size_t value) noexcept {
			_max_pattern_compiled_length = value;
			return *this;
		}

		/// @brief Returns the maximum size of a compiled pattern (std::nullopt: no limit).
		[[nodiscard]] std::optional<size_t> get_max_pattern_compiled_length() const noexcept {
			return _max_pattern_compiled_length;
		}

		/**
		 * @brief Sets the maximum length of a variable-length lookbehind.
		 * @param value maximum length in characters
		 * @return this context
		 */
		compile_context& set_max_varlookbehind(const uint32_t value) noexcept {
			_max_varlookbehind = value;
			return *this;
		}

		/// @brief Returns the maximum length of a variable-length lookbehind (std::nullopt: the default of PCRE2, 255).
		[[nodiscard]] std::optional<uint32_t> get_max_varlookbehind() const noexcept { return _max_varlookbehind; }

		/**
		 * @brief Sets the maximum nesting depth of parentheses.
		 * @param value maximum depth
		 * @return this context
		 */
		compile_context& set_parens_nest_limit(const uint32_t value) noexcept {
			_parens_nest_limit = value;
			return *this;
		}

		/// @brief Returns the maximum nesting depth of parentheses (std::nullopt: the default of PCRE2, 250).
		[[nodiscard]] std::optional<uint32_t> get_parens_nest_limit() const noexcept { return _parens_nest_limit; }

		/**
		 * @brief Sets the extra compile options (PCRE2_EXTRA_*), replaces the previous ones.
		 * @param opts extra compile options
		 * @return this context
		 */
		compile_context& set_extra_options(const extra_compile_options opts) noexcept {
			_extra_options = opts;
			return *this;
		}

		/// @brief Returns the extra compile options.
		[[nodiscard]] extra_compile_options get_extra_options() const noexcept { return _extra_options; }

		/**
		 * @brief Adds an optimization directive (the directives are applied in the order of setting).
		 * @param directive optimization directive
		 * @return this context
		 */
		compile_context& set_optimize(const optimize_directive directive) {
			_optimize_directives.push_back(directive);
			return *this;
		}

		/// @brief Returns the optimization directives in the order of setting.
		[[nodiscard]] const std::vector<optimize_directive>& get_optimize_directives() const noexcept {
			return _optimize_directives;
		}

		/**
		 * @brief Sets the recursion guard (an empty function removes it).
		 * @param guard function called with the nesting depth, false stops compiling
		 * @return this context
		 */
		compile_context& set_recursion_guard(recursion_guard_function guard) noexcept {
			_recursion_guard = std::move(guard);
			return *this;
		}

		/// @brief Returns the recursion guard (empty: none).
		[[nodiscard]] const recursion_guard_function& get_recursion_guard() const noexcept { return _recursion_guard; }

		/**
		 * @brief Sets the allocator: the compiled pattern and the match data, match context, JIT stack and DFA data of the
		 * regex use it.
		 * @param context allocator
		 * @return this context
		 */
		compile_context& set_general_context(general_context context) noexcept {
			_general_context = std::move(context);
			return *this;
		}

		/// @brief Returns the allocator.
		[[nodiscard]] const general_context& get_general_context() const noexcept { return _general_context; }

		/**
		 * @brief Sets the character tables (e.g. character_tables::from_current_locale()), kept alive by the patterns.
		 * @param tables character tables
		 * @return this context
		 */
		compile_context& set_character_tables(character_tables tables) noexcept {
			_character_tables = std::move(tables);
			return *this;
		}

		/// @brief Returns the character tables.
		[[nodiscard]] const character_tables& get_character_tables() const noexcept { return _character_tables; }
	};
} // namespace pcre2cpp

/// @}
#endif // _PCRE2CPP_COMPILE_CONTEXT_HPP_
