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
#ifndef _PCRE2CPP_TO_STRUCT_HPP_
#define _PCRE2CPP_TO_STRUCT_HPP_

#include <pcre2cpp/config.hpp>

#if _PCRE2CPP_HAS_REFLECTION

#include <pcre2cpp/match/match_result.hpp>
#include <pcre2cpp/types.hpp>
#include <pcre2cpp/utils/pcre2_data.hpp>
#include <pcre2cpp/utils/string_utils.hpp>

#include <charconv>
#include <meta>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>

/**
 * @defgroup pcre2cpp_match_to_struct to_struct
 * @ingroup pcre2cpp_match
 * @brief Named groups of a match read into the members of a struct (<pcre2cpp/match/to_struct.hpp>). Only with the
 * reflection of C++26 (GCC 16 with -std=c++26 -freflection), otherwise the header is empty. It is not a part of
 * <pcre2cpp/pcre2cpp.hpp> and of the module.
 * @{
 */
namespace pcre2cpp {
	namespace utils {
		/// @brief Name of a member as a text of the UTF type.
		template<utf_type Utf, std::meta::info Member>
		inline constexpr typename pcre2_data<Utf>::string_view_type member_name =
		  std::define_static_string(typename pcre2_data<Utf>::string_type(std::from_range, std::meta::identifier_of(Member)));

		/// @brief Reads a number (false when the whole text is not a number of the type).
		template<class Number>
		[[nodiscard]] bool parse_number(const std::string_view text, Number& value) noexcept {
			const char* const end = text.data() + text.size();
			const auto parsed	  = std::from_chars(text.data(), end, value);
			return parsed.ec == std::errc() && parsed.ptr == end;
		}

		/// @brief Converts the text of a group to a member (false when the text is not a number of the type).
		template<class Char, class T>
		[[nodiscard]] bool read_member(const std::basic_string_view<Char> text, T& member) {
				if constexpr (!std::is_arithmetic_v<T>) {
					static_assert(std::is_constructible_v<T, std::basic_string_view<Char>>,
					  "to_struct: a member has to be a number, a type constructed from a string view or std::optional of them");
					member = T(text);
					return true;
				}
				else {
					static_assert(!std::is_same_v<T, bool>, "to_struct: a member cannot be bool");
						if constexpr (std::is_same_v<Char, char>) { return parse_number(text, member); }
						else { return parse_number(to_utf8(text), member); }
				}
		}

		/// @brief Converts the text of a group to a member of std::optional.
		template<class Char, class T>
		[[nodiscard]] bool read_member(const std::basic_string_view<Char> text, std::optional<T>& member) {
			return read_member(text, member.emplace());
		}
	} // namespace utils

	/**
	 * @brief Reads the named groups of a match into the public members of a struct: a member gets the value of the group
	 * with its name.
	 * @details The type of a member is a number (the whole text of the group has to be a number), a type constructed from
	 * the string view of the text (std::string_view refers to the searched text, std::string is a copy) or std::optional
	 * of them. The member of a group without value keeps its default value.
	 * @code
	 * struct date {
	 *     int year = 0;
	 *     int month = 0;
	 *     std::optional<std::string_view> note;
	 * };
	 * const std::optional<date> read = pcre2cpp::to_struct<date>(result); // (?<year>\\d+)-(?<month>\\d+)(?<note>\\w+)?
	 * @endcode
	 * @note GCC 16 does not compile a struct defined inside a function template with more than one instantiation.
	 * @tparam T default constructible struct without base classes
	 * @param result result of a match
	 * @return struct, std::nullopt for a result without value and when a text is not a number of the type of its member
	 * (assert for a member without a group)
	 * @throws basic_match_result_exception for a member without a group (PCRE2CPP_CHANGE_ASSERTS_TO_EXCEPTIONS)
	 */
	template<class T, utf_type Utf>
	[[nodiscard]] std::optional<T> to_struct(const basic_match_result<Utf>& result) {
		std::optional<T> read;
			if (!result.has_value()) { return read; }
		read.emplace();
		template for (constexpr std::meta::info Member :
		  std::define_static_array(std::meta::nonstatic_data_members_of(^^T, std::meta::access_context::current()))) {
			constexpr auto name = utils::member_name<Utf, Member>;
			const auto text		= result.get_sub_result_value(name);
				// an empty text is a value too, unless the group has none
				if (text.empty() && !result.has_sub_value(name)) { continue; }
				if (!utils::read_member(text, (*read).[:Member:])) { return std::nullopt; }
		}
		return read;
	}
} // namespace pcre2cpp

/// @}

#endif // _PCRE2CPP_HAS_REFLECTION

#endif // _PCRE2CPP_TO_STRUCT_HPP_
