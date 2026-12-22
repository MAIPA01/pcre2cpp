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
#pragma once
#ifndef _PCRE2CPP_UTF_SAFE_STRING_VIEW_HPP_
#define _PCRE2CPP_UTF_SAFE_STRING_VIEW_HPP_

#include <pcre2cpp/config.hpp>

#include <pcre2cpp/exceptions/exceptions.hpp>
#include <pcre2cpp/types.hpp>
#include <pcre2cpp/utils/match_offsets.hpp>
#include <pcre2cpp/utils/pattern_data.hpp>
#include <pcre2cpp/utils/pcre2_data.hpp>
#if _PCRE2CPP_HAS_ASSERTS
#include <pcre2cpp/utils/assert.hpp>
#include <pcre2cpp/utils/string_utils.hpp>
#endif

#include <pcre2.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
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
	 * @brief Result of a UTF check: 0 for a valid text or the PCRE2 UTF error code with the offset of the invalid
	 * character.
	 */
	struct utf_check_result {
		/// @brief PCRE2 UTF error code (0: valid text).
		int error_code		= 0;
		/// @brief Offset of the invalid character (in code units).
		size_t error_offset = 0;

		/// @brief Returns true when the text is valid.
		[[nodiscard]] constexpr bool is_valid() const noexcept { return error_code == 0; }
	};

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

	public:
		/// @brief Empty text.
		constexpr basic_utf_safe_string_view() noexcept = default;

		/**
		 * @brief Checks the UTF of the text.
		 * @param text text
		 * @throws basic_pcre2cpp_exception with the UTF error and its offset (PCRE2CPP_CHANGE_ASSERTS_TO_EXCEPTIONS);
		 * with asserts an invalid text is reported and the view is empty
		 */
		explicit basic_utf_safe_string_view(const string_view_type text) {
			const utf_check_result result = check(text);
				if (result.is_valid()) {
					_text = text;
					return;
				}
#if _PCRE2CPP_HAS_EXCEPTIONS
			throw basic_pcre2cpp_exception<Utf>(result.error_code, result.error_offset);
#else
			pcre2cpp_assert(false, "Invalid UTF at offset {}: {}", result.error_offset,
			  utils::to_utf8(string_view_type(generate_error_message<Utf>(result.error_code))));
#endif
		}

		/// @brief Deleted: the view would refer to a destroyed temporary string.
		explicit basic_utf_safe_string_view(string_type&& text) = _PCRE2CPP_DELETE(
		  "the view would refer to a destroyed temporary string, keep the string in a variable"
		);

		/**
		 * @brief Checks the UTF of a text with PCRE2 (the same check as before a search).
		 * @param text text
		 * @return 0 or the PCRE2 UTF error code (match_error_codes::Utf8Err1 and similar) with the offset of the invalid
		 * character
		 */
		[[nodiscard]] static utf_check_result check(const string_view_type text) noexcept {
			using pcre2_data_t = utils::pcre2_data<Utf>;
			// an empty pattern in UTF mode: PCRE2 checks the whole text from the offset 0 and matches at once
			static const utils::basic_pattern_data<Utf> EmptyPattern(string_view_type(), PCRE2_UTF);
				if (!EmptyPattern.is_valid()) { return { PCRE2_ERROR_NOMEMORY, 0 }; }
			const utils::basic_match_scratch<Utf> scratch(EmptyPattern, 1);
				if (scratch.get() == nullptr) { return { PCRE2_ERROR_NOMEMORY, 0 }; }
			static constexpr typename pcre2_data_t::string_char_type Empty[1] = {};
			const int code													  = pcre2_data_t::match(EmptyPattern.get_code(),
			  reinterpret_cast<typename pcre2_data_t::sptr_type>(text.data() != nullptr ? text.data() : Empty), text.size(), 0, 0,
			  scratch.get(), nullptr);
				if (code >= 0) { return {}; }
			// for a UTF error the offset of the invalid character is the start character
			return { code, pcre2_data_t::get_startchar(scratch.get()) };
		}

		/**
		 * @brief Returns a view of a valid text, std::nullopt for invalid UTF (no assert or exception).
		 * @param text text
		 * @return view of the text or std::nullopt
		 */
		[[nodiscard]] static std::optional<basic_utf_safe_string_view> try_create(const string_view_type text) noexcept {
				if (!check(text).is_valid()) { return std::nullopt; }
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
