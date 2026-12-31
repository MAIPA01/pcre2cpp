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
#ifndef _PCRE2CPP_PCRE2_CONFIG_HPP_
#define _PCRE2CPP_PCRE2_CONFIG_HPP_

#include <pcre2cpp/config.hpp>

#include <pcre2cpp/regex/compile_context.hpp>
#include <pcre2cpp/types.hpp>
#include <pcre2cpp/utils/pcre2_data.hpp>

#include <pcre2.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

/**
 * @defgroup pcre2cpp_info info
 * @ingroup pcre2cpp
 * @brief Information about the PCRE2 library (pcre2_config) (<pcre2cpp/info/pcre2_config.hpp>).
 * @details The values are those of the PCRE2 library used by the program (its build options). The obsolete
 * PCRE2_CONFIG_RECURSIONLIMIT and PCRE2_CONFIG_STACKRECURSE are not wrapped (see get_pcre2_default_depth_limit()).
 * @{
 */
namespace pcre2cpp {
	namespace utils {
		/// @brief Returns a numeric configuration value of PCRE2.
		template<class T>
		[[nodiscard]] T pcre2_config_value(const uint32_t what) noexcept {
			T value = 0;
			static_cast<void>(pcre2_data<default_utf_type>::config(what, &value));
			return value;
		}

		/// @brief Returns a string configuration value of PCRE2 (ASCII).
		[[nodiscard]] inline std::string pcre2_config_string(const uint32_t what) {
			using pcre2_data_t = pcre2_data<default_utf_type>;
			// the length (with the terminating zero) in code units
			const int length   = pcre2_data_t::config(what, nullptr);
				if (length <= 0) { return {}; }
			std::vector<typename pcre2_data_t::uchar_type> buffer(static_cast<size_t>(length));
				if (pcre2_data_t::config(what, buffer.data()) < 0) { return {}; }
			std::string value;
			value.reserve(buffer.size());
				for (const auto unit : buffer) {
						if (unit == 0) { break; }
					value.push_back(static_cast<char>(unit));
				}
			return value;
		}
	} // namespace utils

	/// @brief Returns the version of PCRE2 with its date (e.g. "10.50 2026-12-05").
	[[nodiscard]] inline std::string get_pcre2_version() { return utils::pcre2_config_string(PCRE2_CONFIG_VERSION); }

	/// @brief Returns the version of Unicode supported by PCRE2 (empty without Unicode support).
	[[nodiscard]] inline std::string get_pcre2_unicode_version() {
		return utils::pcre2_config_string(PCRE2_CONFIG_UNICODE_VERSION);
	}

	/// @brief Returns the architecture of JIT (empty without JIT).
	[[nodiscard]] inline std::string get_pcre2_jit_target() { return utils::pcre2_config_string(PCRE2_CONFIG_JITTARGET); }

	/// @brief Returns true when PCRE2 supports Unicode (UTF and UCP).
	[[nodiscard]] inline bool is_pcre2_unicode_supported() noexcept {
		return utils::pcre2_config_value<uint32_t>(PCRE2_CONFIG_UNICODE) != 0;
	}

	/// @brief Returns true when PCRE2 was built with JIT (is_jit_available() also checks the executable memory).
	[[nodiscard]] inline bool is_pcre2_jit_supported() noexcept {
		return utils::pcre2_config_value<uint32_t>(PCRE2_CONFIG_JIT) != 0;
	}

	/// @brief Returns true when \\C is disabled in patterns by the build of PCRE2.
	[[nodiscard]] inline bool is_pcre2_backslash_c_disabled() noexcept {
		return utils::pcre2_config_value<uint32_t>(PCRE2_CONFIG_NEVER_BACKSLASH_C) != 0;
	}

	/// @brief Returns the default characters matched by \\R.
	[[nodiscard]] inline bsr_type get_pcre2_default_bsr() noexcept {
		return static_cast<bsr_type>(utils::pcre2_config_value<uint32_t>(PCRE2_CONFIG_BSR));
	}

	/// @brief Returns the default newline sequence.
	[[nodiscard]] inline newline_type get_pcre2_default_newline() noexcept {
		return static_cast<newline_type>(utils::pcre2_config_value<uint32_t>(PCRE2_CONFIG_NEWLINE));
	}

	/// @brief Returns the default match limit.
	[[nodiscard]] inline uint32_t get_pcre2_default_match_limit() noexcept {
		return utils::pcre2_config_value<uint32_t>(PCRE2_CONFIG_MATCHLIMIT);
	}

	/// @brief Returns the default depth limit.
	[[nodiscard]] inline uint32_t get_pcre2_default_depth_limit() noexcept {
		return utils::pcre2_config_value<uint32_t>(PCRE2_CONFIG_DEPTHLIMIT);
	}

	/// @brief Returns the default heap limit in KiB.
	[[nodiscard]] inline uint32_t get_pcre2_default_heap_limit() noexcept {
		return utils::pcre2_config_value<uint32_t>(PCRE2_CONFIG_HEAPLIMIT);
	}

	/// @brief Returns the default maximum nesting depth of parentheses.
	[[nodiscard]] inline uint32_t get_pcre2_default_parens_nest_limit() noexcept {
		return utils::pcre2_config_value<uint32_t>(PCRE2_CONFIG_PARENSLIMIT);
	}

	/// @brief Returns the size of internal links of compiled patterns in bytes (2, 3 or 4).
	[[nodiscard]] inline uint32_t get_pcre2_link_size() noexcept {
		return utils::pcre2_config_value<uint32_t>(PCRE2_CONFIG_LINKSIZE);
	}

	/// @brief Returns the size of internal links in code units of the default UTF type.
	[[nodiscard]] inline uint32_t get_pcre2_effective_link_size() noexcept {
		return utils::pcre2_config_value<uint32_t>(PCRE2_CONFIG_EFFECTIVE_LINKSIZE);
	}

	/// @brief Returns the code unit widths built into PCRE2 (bit 0: 8, bit 1: 16, bit 2: 32).
	[[nodiscard]] inline uint32_t get_pcre2_compiled_widths() noexcept {
		return utils::pcre2_config_value<uint32_t>(PCRE2_CONFIG_COMPILED_WIDTHS);
	}

	/// @brief Returns the size of character tables in bytes (character_tables).
	[[nodiscard]] inline size_t get_pcre2_tables_length() noexcept {
		return utils::pcre2_config_value<uint32_t>(PCRE2_CONFIG_TABLES_LENGTH);
	}
} // namespace pcre2cpp

/// @}
#endif // _PCRE2CPP_PCRE2_CONFIG_HPP_
