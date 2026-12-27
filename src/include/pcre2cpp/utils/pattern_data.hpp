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
#ifndef _PCRE2CPP_PATTERN_DATA_HPP_
#define _PCRE2CPP_PATTERN_DATA_HPP_

#include <pcre2cpp/config.hpp>

#include <pcre2cpp/memory/character_tables.hpp>
#include <pcre2cpp/memory/general_context.hpp>
#include <pcre2cpp/regex/compile_context.hpp>
#include <pcre2cpp/types.hpp>
#include <pcre2cpp/utils/pcre2_data.hpp>

#include <mstd/config.hpp>

#include <pcre2.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

/**
 * @defgroup pcre2cpp_utils_pattern_data pattern_data
 * @ingroup pcre2cpp_utils
 * @brief Compiled pattern shared by a regex, its copies and its match results (<pcre2cpp/utils/pattern_data.hpp>).
 * @{
 */
namespace pcre2cpp::utils {
	/**
	 * @brief Compiled pattern and the table of its named groups (immutable, shared with std::shared_ptr).
	 * @details The names in the table point into the compiled code, so match results keep the whole object alive.
	 * @tparam Utf UTF type
	 */
	template<utf_type Utf>
	class basic_pattern_data {
	public:
		/// @brief PCRE2 types and functions.
		using pcre2_data_type  = pcre2_data<Utf>;
		/// @brief Compiled code of PCRE2.
		using code_type		   = typename pcre2_data_type::code_type;
		/// @brief String view of the UTF type.
		using string_view_type = typename pcre2_data_type::string_view_type;
		/// @brief String type.
		using string_type	   = typename pcre2_data_type::string_type;

	private:
		/// @brief Deleter of the compiled code.
		struct _code_deleter {
			/// @brief Frees the compiled code.
			void operator()(code_type* const code) const noexcept { pcre2_data_type::code_free(code); }
		};

		// the allocator and the tables are declared before the code: they are destroyed after it
		/// @brief Allocator of the code (kept alive while the code exists).
		general_context _general_context;

	public:
		/// @brief Text of a pattern with the settings which decide its matches (compared by basic_regex::operator==).
		struct source_type {
			/// @brief Text of the pattern.
			string_type text;
			/// @brief Compile options.
			uint32_t options	   = 0;
			/// @brief Extra compile options of the compile context.
			uint32_t extra_options = 0;
			/// @brief Newline of the compile context (0: the default of PCRE2).
			uint32_t newline	   = 0;
			/// @brief \\R of the compile context (0: the default of PCRE2).
			uint32_t bsr		   = 0;
			/// @brief Character tables (nullptr: the tables of PCRE2).
			const uint8_t* tables  = nullptr;

			/// @brief Returns true for the same text and settings.
			[[nodiscard]] bool operator==(const source_type& other) const noexcept {
				return text == other.text && options == other.options && extra_options == other.extra_options &&
					   newline == other.newline && bsr == other.bsr && tables == other.tables;
			}

			/// @brief Returns true for a different text or different settings.
			[[nodiscard]] bool operator!=(const source_type& other) const noexcept { return !(*this == other); }
		};

	private:
		using _code_ptr = std::unique_ptr<code_type, _code_deleter>;

		/// @brief Text and settings of the pattern (std::nullopt for a deserialized pattern).
		std::optional<source_type> _source;
		/// @brief Character tables used by the code (kept alive while the code exists).
		character_tables _character_tables;
		/// @brief Compiled code (nullptr when the pattern has an error).
		_code_ptr _code;
		/// @brief Names of the named groups, sorted like the name table of PCRE2 (duplicated names are next to each other
		/// in the order of their groups); the views refer to the name table of the compiled code.
		std::vector<string_view_type> _named_sub_names;
		/// @brief Indexes of the groups of _named_sub_names.
		std::vector<size_t> _named_sub_indexes;
		/// @brief Match modes compiled with JIT (PCRE2 JIT options, 0 without JIT).
		uint32_t _jit_options	= 0;
		/// @brief True when the pattern was compiled with PCRE2_MATCH_INVALID_UTF.
		bool _match_invalid_utf = false;
		/// @brief True when the pattern was compiled with PCRE2_USE_OFFSET_LIMIT.
		bool _use_offset_limit	= false;
		/// @brief PCRE2 compile error code (0 when the pattern was compiled).
		int _error_code			= 0;
		/// @brief Offset of the compile error in the pattern.
		size_t _error_offset	= 0;
		/// @brief True when the pattern was compiled in UTF mode.
		bool _utf_mode			= false;
		/// @brief Pairs of offsets of a match: the whole match and the groups.
		uint32_t _pairs			= 1;

		/// @brief Reads the table of named groups from the compiled code.
		void _read_named_sub_values() {
			using uchar_type			 = typename pcre2_data_type::uchar_type;
			using string_char_type		 = typename pcre2_data_type::string_char_type;

			uint32_t name_count			 = 0;
			uint32_t name_entry_size	 = 0;
			const uchar_type* name_table = nullptr;
			pcre2_data_type::get_info(_code.get(), PCRE2_INFO_NAMECOUNT, &name_count);
			pcre2_data_type::get_info(_code.get(), PCRE2_INFO_NAMEENTRYSIZE, &name_entry_size);
			pcre2_data_type::get_info(_code.get(), PCRE2_INFO_NAMETABLE, static_cast<void*>(&name_table));

			_named_sub_names.reserve(name_count);
			_named_sub_indexes.reserve(name_count);
				for (uint32_t i = 0; i != name_count; ++i) {
					// an entry: the number of the group (2 code units in the 8-bit library, 1 in the others), the name and
					// a zero (entries are padded with zeros to the longest name)
					const uchar_type* const entry = name_table + (static_cast<size_t>(i) * name_entry_size);
					auto group					  = static_cast<size_t>(entry[0]);
						if constexpr (pcre2_data_type::name_table_offset == 2) {
							group = (group << 8u) | static_cast<size_t>(entry[1]);
						}

					const uchar_type* const name = entry + pcre2_data_type::name_table_offset;
					size_t name_size			 = 0;
						while (name_size + pcre2_data_type::name_table_offset < name_entry_size && name[name_size] != 0) {
							++name_size;
						}

					// the table is sorted by name and duplicated names (compile_options_bits::DupNames) are next to each
					// other in the order of their groups
					_named_sub_names.emplace_back(reinterpret_cast<const string_char_type*>(name), name_size);
					_named_sub_indexes.push_back(group - 1);
				}
		}

		/// @brief Deleter of a compile context.
		struct _compile_context_deleter {
			/// @brief Frees the compile context.
			void operator()(typename pcre2_data_type::compile_ctx_type* const context) const noexcept {
				pcre2_data_type::compile_context_free(context);
			}
		};

		/// @brief Data of the recursion guard during compiling.
		struct _recursion_guard_data {
			/// @brief Recursion guard.
			const compile_context::recursion_guard_function* guard = nullptr;
			/// @brief Exception thrown by the recursion guard.
			std::exception_ptr exception;
		};

		/// @brief Recursion guard of PCRE2 (non-zero stops compiling), an exception is kept and stops compiling.
		static int _recursion_guard(const uint32_t depth, void* const data) noexcept {
			auto* const guard_data = static_cast<_recursion_guard_data*>(data);
			_MSTD_TRY { return (*guard_data->guard)(depth) ? 0 : 1; }
			_MSTD_CATCH_ALL {
				guard_data->exception = std::current_exception();
				return 1;
			}
		}

		/// @brief Creates the PCRE2 compile context of the settings (nullptr when it could not be allocated).
		[[nodiscard]] static std::unique_ptr<typename pcre2_data_type::compile_ctx_type, _compile_context_deleter>
		  _create_compile_context(const compile_context& settings, _recursion_guard_data& guard_data) noexcept {
			std::unique_ptr<typename pcre2_data_type::compile_ctx_type, _compile_context_deleter> context(
			  pcre2_data_type::compile_context_create(settings.get_general_context().template get_native<Utf>())
			);
				if (context == nullptr) { return context; }
			auto* const ctx = context.get();
				if (const auto value = settings.get_newline()) {
					pcre2_data_type::set_newline(ctx, static_cast<uint32_t>(*value));
				}
				if (const auto value = settings.get_bsr()) { pcre2_data_type::set_bsr(ctx, static_cast<uint32_t>(*value)); }
				if (const auto value = settings.get_max_pattern_length()) {
					pcre2_data_type::set_max_pattern_length(ctx, *value);
				}
				if (const auto value = settings.get_max_pattern_compiled_length()) {
					pcre2_data_type::set_max_pattern_compiled_length(ctx, *value);
				}
				if (const auto value = settings.get_max_varlookbehind()) { pcre2_data_type::set_max_varlookbehind(ctx, *value); }
				if (const auto value = settings.get_parens_nest_limit()) { pcre2_data_type::set_parens_nest_limit(ctx, *value); }
			pcre2_data_type::set_compile_extra_options(ctx, settings.get_extra_options().value());
				for (const optimize_directive directive : settings.get_optimize_directives()) {
					pcre2_data_type::set_optimize(ctx, static_cast<uint32_t>(directive));
				}
				if (!settings.get_character_tables().is_default()) {
					pcre2_data_type::set_character_tables(ctx, settings.get_character_tables().data());
				}
				if (settings.get_recursion_guard()) {
					guard_data.guard = &settings.get_recursion_guard();
					pcre2_data_type::set_compile_recursion_guard(ctx, &_recursion_guard, &guard_data);
				}
			return context;
		}

		/// @brief Compiles a pattern (settings: nullptr for the defaults of PCRE2), returns nullptr and sets the error when
		/// it cannot be compiled.
		[[nodiscard]] static _code_ptr _compile(const string_view_type pattern, const uint32_t options,
		  const compile_context* const settings, int& error_code, size_t& error_offset) {
			_recursion_guard_data guard_data;
			std::unique_ptr<typename pcre2_data_type::compile_ctx_type, _compile_context_deleter> context;
				if (settings != nullptr) {
					context = _create_compile_context(*settings, guard_data);
						if (context == nullptr) {
							error_code = PCRE2_ERROR_HEAP_FAILED;
							return nullptr;
						}
				}
			_code_ptr code(pcre2_data_type::compile(text_ptr<Utf>(pattern), pattern.size(), options, &error_code, &error_offset,
			  context.get()));
				if (guard_data.exception != nullptr) { std::rethrow_exception(guard_data.exception); }
			return code;
		}

		/// @brief Reads the data of the compiled code (options, newline and named groups).
		void _read_code_data() {
			uint32_t all_options = 0;
			pcre2_data_type::get_info(_code.get(), PCRE2_INFO_ALLOPTIONS, &all_options);
			pcre2_data_type::get_info(_code.get(), PCRE2_INFO_CAPTURECOUNT, &_pairs);
			++_pairs;
			_utf_mode		   = (all_options & PCRE2_UTF) != 0;
			_match_invalid_utf = (all_options & PCRE2_MATCH_INVALID_UTF) != 0;
			_use_offset_limit  = (all_options & PCRE2_USE_OFFSET_LIMIT) != 0;

			_read_named_sub_values();
		}

	public:
		/**
		 * @brief Compiles a pattern.
		 * @param pattern pattern
		 * @param options PCRE2 compile options
		 * @param settings compile context (nullptr: the defaults of PCRE2)
		 * @throws any exception thrown by the recursion guard of the compile context
		 */
		basic_pattern_data(const string_view_type pattern, const uint32_t options,
		  const compile_context* const settings = nullptr) {
			_source.emplace();
			_source->text	 = string_type(pattern);
			_source->options = options;
				if (settings != nullptr) {
					_general_context	   = settings->get_general_context();
					_character_tables	   = settings->get_character_tables();
					_source->extra_options = settings->get_extra_options().value();
					_source->newline	   = settings->get_newline() ? static_cast<uint32_t>(*settings->get_newline()) : 0u;
					_source->bsr		   = settings->get_bsr() ? static_cast<uint32_t>(*settings->get_bsr()) : 0u;
					_source->tables		   = _character_tables.is_default() ? nullptr : _character_tables.data();
				}

			_code = _compile(pattern, options, settings, _error_code, _error_offset);
				if (_code == nullptr) { return; }
			_error_code	  = 0;
			_error_offset = 0;
			_read_code_data();
		}

		/**
		 * @brief Takes a compiled pattern (a copy for JIT compiling or a deserialized pattern).
		 * @param code compiled code of PCRE2 (owned by this object, nullptr is an invalid pattern with PCRE2_ERROR_NULL)
		 * @param context allocator of the code
		 * @param tables character tables used by the code
		 * @param source text and settings of the pattern (std::nullopt for a deserialized pattern)
		 */
		basic_pattern_data(code_type* const code, general_context context, character_tables tables,
		  std::optional<source_type> source = std::nullopt)
			: _general_context(std::move(context)), _source(std::move(source)), _character_tables(std::move(tables)),
			  _code(code) {
				if (_code == nullptr) {
					_error_code = PCRE2_ERROR_NULL;
					return;
				}
			_read_code_data();
		}

		basic_pattern_data(const basic_pattern_data&)			 = delete;
		basic_pattern_data(basic_pattern_data&&)				 = delete;
		basic_pattern_data& operator=(const basic_pattern_data&) = delete;
		basic_pattern_data& operator=(basic_pattern_data&&)		 = delete;
		~basic_pattern_data()									 = default;

		/**
		 * @brief Checks if a pattern can be compiled: only compiles it, without its data (text, names of groups) and without
		 * the optimizations of PCRE2 for matching.
		 * @param pattern pattern
		 * @param options PCRE2 compile options
		 * @param settings compile context (nullptr: the defaults of PCRE2)
		 * @return true when the pattern can be compiled
		 * @throws any exception thrown by the recursion guard of the compile context
		 */
		[[nodiscard]] static bool can_compile(const string_view_type pattern, const uint32_t options,
		  const compile_context* const settings = nullptr) {
			int error_code		= 0;
			size_t error_offset = 0;
			return _compile(pattern, options | PCRE2_NO_START_OPTIMIZE, settings, error_code, error_offset) != nullptr;
		}

		/// @brief Returns true when the pattern was compiled.
		[[nodiscard]] bool is_valid() const noexcept { return _code != nullptr; }

		/// @brief Returns the text and the settings of the pattern (std::nullopt for a deserialized pattern).
		[[nodiscard]] const std::optional<source_type>& get_source() const noexcept { return _source; }

		/// @brief Returns the compiled code (nullptr when the pattern has an error).
		[[nodiscard]] const code_type* get_code() const noexcept { return _code.get(); }

		/// @brief Returns the PCRE2 compile error code (0 when the pattern was compiled).
		[[nodiscard]] int get_error_code() const noexcept { return _error_code; }

		/// @brief Returns the offset of the compile error in the pattern (0 when the pattern was compiled).
		[[nodiscard]] size_t get_error_offset() const noexcept { return _error_offset; }

		/// @brief Returns the names of the named groups (sorted, a name for every group of get_named_sub_indexes()).
		[[nodiscard]] const std::vector<string_view_type>& get_named_sub_names() const noexcept { return _named_sub_names; }

		/// @brief Returns the indexes of the named groups (the groups of get_named_sub_names()).
		[[nodiscard]] const std::vector<size_t>& get_named_sub_indexes() const noexcept { return _named_sub_indexes; }

		/**
		 * @brief Returns the indexes of the groups with the name (more than one with compile_options_bits::DupNames).
		 * @param name name of the group
		 * @return range of indexes in the order of the groups (empty for an unknown name)
		 */
		[[nodiscard]] std::pair<const size_t*, const size_t*> find_named_sub_indexes(const string_view_type name) const noexcept {
			// binary search: the name table of PCRE2 is sorted by name
			const auto [first, last]   = std::equal_range(_named_sub_names.begin(), _named_sub_names.end(), name);
			const size_t* const values = _named_sub_indexes.data();
			return { values + (first - _named_sub_names.begin()), values + (last - _named_sub_names.begin()) };
		}

		/// @brief Returns true when the pattern was compiled in UTF mode.
		[[nodiscard]] bool is_utf_mode() const noexcept { return _utf_mode; }

		/// @brief Returns the pairs of offsets of a match (the number of groups + 1).
		[[nodiscard]] uint32_t get_pairs() const noexcept { return _pairs; }

		/**
		 * @brief Compiles the pattern with JIT (before the object is shared).
		 * @param options PCRE2 JIT options
		 * @return 0 or the PCRE2 error code
		 */
		[[nodiscard]] int jit_compile(const uint32_t options) noexcept {
				if (_code == nullptr) { return PCRE2_ERROR_NULL; }
			const int code = pcre2_data_type::jit_compile(_code.get(), options);
				if (code == 0) { _jit_options |= options; }
			return code;
		}

		/// @brief Returns true when the pattern was compiled with PCRE2_MATCH_INVALID_UTF.
		[[nodiscard]] bool is_match_invalid_utf() const noexcept { return _match_invalid_utf; }

		/// @brief Returns true when the pattern was compiled with PCRE2_USE_OFFSET_LIMIT.
		[[nodiscard]] bool is_offset_limit_used() const noexcept { return _use_offset_limit; }

		/// @brief Returns the match modes compiled with JIT (PCRE2 JIT options, 0 without JIT).
		[[nodiscard]] uint32_t get_jit_options() const noexcept { return _jit_options; }

		/// @brief Returns the allocator of the code.
		[[nodiscard]] const general_context& get_general_context() const noexcept { return _general_context; }

		/// @brief Returns the character tables used by the code.
		[[nodiscard]] const character_tables& get_character_tables() const noexcept { return _character_tables; }

		/**
		 * @brief Returns information about the compiled pattern (pcre2_pattern_info).
		 * @param what PCRE2_INFO_* value
		 * @param where where the value is written
		 * @return 0 or a PCRE2 error code (PCRE2_ERROR_UNSET when the pattern has no value)
		 */
		int get_info(const uint32_t what, void* const where) const noexcept {
				if (_code == nullptr) { return PCRE2_ERROR_NULL; }
			return pcre2_data_type::get_info(_code.get(), what, where);
		}

		/// @brief Returns the size of the JIT code (0 without JIT).
		[[nodiscard]] size_t get_jit_size() const noexcept {
				if (_code == nullptr) { return 0; }
			size_t size = 0;
			pcre2_data_type::get_info(_code.get(), PCRE2_INFO_JITSIZE, &size);
			return size;
		}
	};
} // namespace pcre2cpp::utils

/// @}
#endif // _PCRE2CPP_PATTERN_DATA_HPP_
