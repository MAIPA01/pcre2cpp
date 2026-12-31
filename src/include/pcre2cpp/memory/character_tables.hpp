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
#ifndef _PCRE2CPP_CHARACTER_TABLES_HPP_
#define _PCRE2CPP_CHARACTER_TABLES_HPP_

#include <pcre2cpp/config.hpp>

#include <pcre2cpp/memory/general_context.hpp>
#include <pcre2cpp/types.hpp>
#include <pcre2cpp/utils/callbacks.hpp>
#include <pcre2cpp/utils/pcre2_data.hpp>

#include <cstdint>
#include <memory>

/**
 * @defgroup pcre2cpp_memory_character_tables character_tables
 * @ingroup pcre2cpp_memory
 * @brief Character tables of a locale (pcre2_maketables) (<pcre2cpp/memory/character_tables.hpp>).
 * @{
 */
namespace pcre2cpp {
	/**
	 * @brief Character tables of PCRE2: lower and upper case, digits, letters, white space and word characters of the
	 * code points below 256.
	 * @details The default tables of PCRE2 are for the "C" locale. from_current_locale() creates tables of the current C
	 * locale (std::setlocale with LC_CTYPE), used by patterns compiled with compile_context::set_character_tables (they
	 * matter mostly without UTF and UCP). The tables are shared by the copies and kept alive by the patterns which use
	 * them. The same tables can be used by patterns of every UTF type.
	 */
	class character_tables {
	private:
		/// @brief Tables (nullptr: the default tables of PCRE2).
		std::shared_ptr<const uint8_t> _tables;

	public:
		/// @brief The default tables of PCRE2 (built into the library).
		character_tables() noexcept = default;

		/**
		 * @brief Creates the tables of the current C locale (pcre2_maketables).
		 * @param context allocator of the tables
		 * @return tables (the default tables when they could not be allocated, see is_default())
		 */
		[[nodiscard]] static character_tables from_current_locale(const general_context& context = general_context()) {
			using pcre2_data_t = utils::pcre2_data<default_utf_type>;
			character_tables tables;
			const uint8_t* const data = pcre2_data_t::maketables(context.get_native<default_utf_type>());
			utils::rethrow_pending_exception();
				if (data != nullptr) {
					// the deleter keeps the allocator alive
					tables._tables = std::shared_ptr<const uint8_t>(data, [context](const uint8_t* const pointer) -> void {
						pcre2_data_t::maketables_free(context.get_native<default_utf_type>(), pointer);
					});
				}
			return tables;
		}

		/// @brief Returns true for the default tables of PCRE2.
		[[nodiscard]] bool is_default() const noexcept { return _tables == nullptr; }

		/// @brief Returns the tables (nullptr for the default tables), their size is get_pcre2_tables_length().
		[[nodiscard]] const uint8_t* data() const noexcept { return _tables.get(); }

		/// @brief Returns true when both are the same tables.
		[[nodiscard]] bool operator==(const character_tables& other) const noexcept { return _tables == other._tables; }

		/// @brief Returns true when the tables are different.
		[[nodiscard]] bool operator!=(const character_tables& other) const noexcept { return _tables != other._tables; }
	};
} // namespace pcre2cpp

/// @}
#endif // _PCRE2CPP_CHARACTER_TABLES_HPP_
