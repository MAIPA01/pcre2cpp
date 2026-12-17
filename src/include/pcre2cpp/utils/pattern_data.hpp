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

#include <pcre2cpp/types.hpp>
#include <pcre2cpp/utils/pcre2_data.hpp>

#include <pcre2.h>

#include <cstddef>
#include <cstdint>
#include <memory>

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
		using pcre2_data_type		 = pcre2_data<Utf>;
		/// @brief Compiled code of PCRE2.
		using code_type				 = typename pcre2_data_type::code_type;
		/// @brief String view of the UTF type.
		using string_view_type		 = typename pcre2_data_type::string_view_type;
		/// @brief Name of a named group to its index minus one.
		using named_sub_values_table = typename pcre2_data_type::named_sub_values_table;

	private:
		/// @brief Deleter of the compiled code.
		struct _code_deleter {
			/// @brief Frees the compiled code.
			void operator()(code_type* const code) const noexcept { pcre2_data_type::code_free(code); }
		};

		/// @brief Compiled code (nullptr when the pattern has an error).
		std::unique_ptr<code_type, _code_deleter> _code;
		/// @brief Named groups.
		named_sub_values_table _named_sub_values;
		/// @brief PCRE2 compile error code (0 when the pattern was compiled).
		int _error_code		  = 0;
		/// @brief Offset of the compile error in the pattern.
		size_t _error_offset  = 0;
		/// @brief True when the pattern was compiled in UTF mode (code units of one character are skipped together).
		bool _utf_mode		  = false;
		/// @brief True when CR LF is a newline (it is skipped together after an empty match).
		bool _crlf_is_newline = false;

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

			_named_sub_values.reserve(name_count);
				for (uint32_t i = 0; i != name_count; ++i) {
					// an entry: the number of the group (2 code units in the 8-bit library, 1 in the others), the name and
					// a zero (entries are padded with zeros to the longest name)
					const uchar_type* const entry = name_table + (static_cast<size_t>(i) * name_entry_size);
					size_t group				  = 0;
						for (size_t unit = 0; unit != pcre2_data_type::NameTableOffset; ++unit) {
							group = (group << pcre2_data_type::UtfSize) | static_cast<size_t>(entry[unit]);
						}

					const uchar_type* const name = entry + pcre2_data_type::NameTableOffset;
					size_t name_size			 = 0;
						while (name_size + pcre2_data_type::NameTableOffset < name_entry_size && name[name_size] != 0) {
							++name_size;
						}

					// duplicated names (compile_options_bits::DupNames) refer to the first group with the name
					_named_sub_values.emplace(string_view_type(reinterpret_cast<const string_char_type*>(name), name_size),
					  group - 1);
				}
		}

	public:
		/**
		 * @brief Compiles a pattern.
		 * @param pattern pattern
		 * @param options PCRE2 compile options
		 */
		basic_pattern_data(const string_view_type pattern, const uint32_t options) {
			using sptr_type														 = typename pcre2_data_type::sptr_type;

			// PCRE2 accepts a null pointer only with the length 0 (an empty string_view can have nullptr)
			static constexpr typename pcre2_data_type::string_char_type Empty[1] = {};
			const auto* const data = pattern.data() != nullptr ? pattern.data() : Empty;

			_code.reset(pcre2_data_type::compile(reinterpret_cast<sptr_type>(data), pattern.size(), options, &_error_code,
			  &_error_offset, nullptr));
				if (_code == nullptr) { return; }
			_error_code			 = 0;
			_error_offset		 = 0;

			uint32_t all_options = 0;
			uint32_t newline	 = 0;
			pcre2_data_type::get_info(_code.get(), PCRE2_INFO_ALLOPTIONS, &all_options);
			pcre2_data_type::get_info(_code.get(), PCRE2_INFO_NEWLINE, &newline);
			_utf_mode		 = (all_options & PCRE2_UTF) != 0;
			_crlf_is_newline = newline == PCRE2_NEWLINE_ANY || newline == PCRE2_NEWLINE_CRLF || newline == PCRE2_NEWLINE_ANYCRLF;

			_read_named_sub_values();
		}

		basic_pattern_data(const basic_pattern_data&)			 = delete;
		basic_pattern_data(basic_pattern_data&&)				 = delete;
		basic_pattern_data& operator=(const basic_pattern_data&) = delete;
		basic_pattern_data& operator=(basic_pattern_data&&)		 = delete;
		~basic_pattern_data()									 = default;

		/// @brief Returns true when the pattern was compiled.
		[[nodiscard]] bool is_valid() const noexcept { return _code != nullptr; }

		/// @brief Returns the compiled code (nullptr when the pattern has an error).
		[[nodiscard]] const code_type* get_code() const noexcept { return _code.get(); }

		/// @brief Returns the PCRE2 compile error code (0 when the pattern was compiled).
		[[nodiscard]] int get_error_code() const noexcept { return _error_code; }

		/// @brief Returns the offset of the compile error in the pattern (0 when the pattern was compiled).
		[[nodiscard]] size_t get_error_offset() const noexcept { return _error_offset; }

		/// @brief Returns the table of named groups.
		[[nodiscard]] const named_sub_values_table& get_named_sub_values() const noexcept { return _named_sub_values; }

		/// @brief Returns true when the pattern was compiled in UTF mode.
		[[nodiscard]] bool is_utf_mode() const noexcept { return _utf_mode; }

		/// @brief Returns true when CR LF is a newline of the pattern.
		[[nodiscard]] bool is_crlf_newline() const noexcept { return _crlf_is_newline; }
	};
} // namespace pcre2cpp::utils

/// @}
#endif // _PCRE2CPP_PATTERN_DATA_HPP_
