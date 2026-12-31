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
#ifndef _PCRE2CPP_UTF_SAFE_STRING_VIEW_HPP_
#define _PCRE2CPP_UTF_SAFE_STRING_VIEW_HPP_

#include <pcre2cpp/config.hpp>

#include <pcre2cpp/errors/error.hpp>
#include <pcre2cpp/errors/error_codes.hpp>
#include <pcre2cpp/types.hpp>
#include <pcre2cpp/utils/assert.hpp>
#include <pcre2cpp/utils/match_offsets.hpp>
#include <pcre2cpp/utils/pattern_data.hpp>
#include <pcre2cpp/utils/pcre2_data.hpp>
#include <pcre2cpp/utils/string_utils.hpp>

#include <mstd/expected.hpp>

#include <pcre2.h>

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <type_traits>

/**
 * @defgroup pcre2cpp_text text
 * @ingroup pcre2cpp
 * @brief Texts for matching.
 */

/**
 * @defgroup pcre2cpp_text_utf_safe_string_view utf_safe_string_view
 * @ingroup pcre2cpp_text
 * @brief View of a text with valid UTF, checked once (<pcre2cpp/text/utf_safe_string_view.hpp>).
 * @{
 */

namespace pcre2cpp {
	/**
	 * @brief View of a text whose UTF was checked once: the functions of basic_regex do not check it again
	 * (match_options_bits::NoUTFCheck is added).
	 * @details In UTF mode PCRE2 checks the text from the search offset to its end before every search; with a long text
	 * and many searches (e.g. match_at with a growing offset) the checks cost more than the searches. The check is done
	 * by PCRE2 itself, so a view is valid exactly when PCRE2 accepts the text. Like std::basic_string_view it does not own
	 * the text, which has to outlive it. Converts to the string view type, so it can be used like it.
	 * @tparam Utf UTF type
	 */
	template<utf_type Utf>
	class basic_utf_safe_string_view {
	public:
		/// @brief String type of the UTF type.
		using string_type	   = typename utils::pcre2_data<Utf>::string_type;
		/// @brief String view type of the UTF type.
		using string_view_type = typename utils::pcre2_data<Utf>::string_view_type;

	private:
		/// @brief Checked text.
		string_view_type _text;

		/// @brief Checks the UTF of a text with PCRE2 (the same check as before a search), error_codes::None for a valid text.
		[[nodiscard]] static basic_error<Utf> _check(const string_view_type text) {
			using pcre2_data_t = utils::pcre2_data<Utf>;
			// an empty pattern in UTF mode: PCRE2 checks the whole text from the offset 0 and matches at once
			static const utils::basic_pattern_data<Utf> empty_pattern(string_view_type(), PCRE2_UTF);
				if (!empty_pattern.is_valid()) { return empty_pattern.get_error(); }
			const utils::basic_match_scratch<Utf> scratch(empty_pattern, 1);
				if (scratch.get() == nullptr) { return { error_codes::NoMemory }; }
			const int code = pcre2_data_t::match(empty_pattern.get_code(), utils::text_ptr<Utf>(text), text.size(), 0, 0,
			  scratch.get(), nullptr);
				if (code >= 0) { return {}; }
			// for a UTF error the offset of the invalid character is the start character
			return { static_cast<error_codes>(code), pcre2_data_t::get_startchar(scratch.get()) };
		}

	public:
		/// @brief Empty text.
		constexpr basic_utf_safe_string_view() noexcept = default;

		/**
		 * @brief Checks the UTF of a text which has to be valid (try_create: a text which can be invalid, e.g. from a file).
		 * An invalid text is reported with pcre2cpp_assert and the view is empty.
		 * @param text text
		 */
		explicit basic_utf_safe_string_view(const string_view_type text) {
			const basic_error<Utf> error = _check(text);
			pcre2cpp_assert(error.code == error_codes::None, "Invalid UTF: {}",
			  utils::to_utf8(string_view_type(error.get_message())));
				if (error.code == error_codes::None) { _text = text; }
		}

		/// @brief Deleted: the view would refer to a destroyed temporary string.
		explicit basic_utf_safe_string_view(string_type&& text) = _PCRE2CPP_DELETE(
		  "the view would refer to a destroyed temporary string, keep the string in a variable"
		);

		/**
		 * @brief Returns a view of a valid text or the UTF error with the offset of the invalid character (never an assert).
		 * @param text text
		 * @return view of the text or the error (error_codes::Utf8Err1 and similar)
		 */
		static mstd::expected<basic_utf_safe_string_view, basic_error<Utf>> try_create(const string_view_type text) {
				if (const basic_error<Utf> error = _check(text); error.code != error_codes::None) {
					return mstd::unexpected(error);
				}
			basic_utf_safe_string_view view;
			view._text = text;
			return view;
		}

		/// @brief Returns the text.
		[[nodiscard]] constexpr string_view_type view() const noexcept { return _text; }

		/// @brief Returns the text.
		[[nodiscard]] constexpr operator string_view_type() const noexcept {
			return _text;
		} // NOLINT(google-explicit-constructor)

		/// @brief Returns a pointer to the text.
		[[nodiscard]] constexpr const typename string_view_type::value_type* data() const noexcept { return _text.data(); }

		/// @brief Returns the length of the text in code units.
		[[nodiscard]] constexpr size_t size() const noexcept { return _text.size(); }

		/// @brief Returns true for an empty text.
		[[nodiscard]] constexpr bool empty() const noexcept { return _text.empty(); }
	};

	/// @brief basic_utf_safe_string_view for the default UTF type (also u8utf_safe_string_view, u16utf_safe_string_view
	/// and u32utf_safe_string_view).
	_PCRE2CPP_UTF_ALIASES(basic_utf_safe_string_view, utf_safe_string_view);

	namespace utils {
		/**
		 * @brief Text of a search: any text convertible to the string view type, or a basic_utf_safe_string_view which
		 * adds PCRE2_NO_UTF_CHECK.
		 * @tparam Utf UTF type
		 */
		template<utf_type Utf>
		struct basic_subject {
			/// @brief String view type of the UTF type.
			using string_view_type = typename pcre2_data<Utf>::string_view_type;

			/// @brief Text.
			string_view_type text;
			/// @brief Match options added by the text (PCRE2_NO_UTF_CHECK for a checked text).
			uint32_t options = 0;

			/// @brief Text checked by basic_utf_safe_string_view.
			constexpr basic_subject(const basic_utf_safe_string_view<Utf> checked) noexcept // NOLINT(google-explicit-constructor)
				: text(checked.view()), options(PCRE2_NO_UTF_CHECK) {}

			/// @brief Text convertible to the string view type (string, string view, literal).
			_PCRE2CPP_ENABLE_IF_TEMPLATE(Text,
			  (std::is_convertible_v<const Text&, string_view_type> && !std::is_same_v<Text, basic_utf_safe_string_view<Utf>>))

			constexpr basic_subject(const Text& value) noexcept // NOLINT(google-explicit-constructor)
				: text(value) {}
		};

		/**
		 * @brief Searched text of a search whose result refers to the text: a temporary string is refused at compile
		 * time (the result would refer to a destroyed string).
		 * @tparam Utf UTF type
		 */
		template<utf_type Utf>
		struct basic_kept_subject : basic_subject<Utf> {
			using basic_subject<Utf>::basic_subject;

			/// @brief Text checked before (a temporary string cannot reach it: that would be two conversions).
			constexpr basic_kept_subject(const basic_subject<Utf>& subject) noexcept // NOLINT(google-explicit-constructor)
				: basic_subject<Utf>(subject) {}

			/// @brief Deleted: the result would refer to a destroyed temporary string.
			basic_kept_subject(typename pcre2_data<Utf>::string_type&&) = _PCRE2CPP_DELETE(
			  "the result would refer to a destroyed temporary string, keep the string in a variable"
			);
			/// @brief Deleted: the result would refer to a destroyed temporary string.
			basic_kept_subject(const typename pcre2_data<Utf>::string_type&&) = _PCRE2CPP_DELETE(
			  "the result would refer to a destroyed temporary string, keep the string in a variable"
			);
		};

	} // namespace utils
} // namespace pcre2cpp

/// @}

#endif // _PCRE2CPP_UTF_SAFE_STRING_VIEW_HPP_
