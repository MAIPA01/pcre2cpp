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
#ifndef _PCRE2CPP_REGEX_HPP_
#define _PCRE2CPP_REGEX_HPP_

#include <pcre2cpp/config.hpp>

#include <pcre2cpp/exceptions/exceptions.hpp>
#include <pcre2cpp/match/match_error_codes.hpp>
#include <pcre2cpp/match/match_options.hpp>
#include <pcre2cpp/match/match_result.hpp>
#include <pcre2cpp/regex/compile_options.hpp>
#include <pcre2cpp/types.hpp>
#include <pcre2cpp/utils/pattern_data.hpp>
#include <pcre2cpp/utils/pcre2_data.hpp>
#if _PCRE2CPP_HAS_ASSERTS
#include <pcre2cpp/utils/assert.hpp>
#include <pcre2cpp/utils/string_utils.hpp>
#endif

#include <pcre2.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

/**
 * @defgroup pcre2cpp_regex_regex regex
 * @ingroup pcre2cpp_regex
 * @brief Compiled pattern and matching (<pcre2cpp/regex/regex.hpp>).
 * @{
 */
namespace pcre2cpp {
	/**
	 * @brief Compiled PCRE2 pattern.
	 * @details A pattern which cannot be compiled is reported with pcre2cpp_assert (the regex is then invalid, see
	 * is_valid(), and never matches) or with basic_regex_exception (PCRE2CPP_CHANGE_ASSERTS_TO_EXCEPTIONS). The compiled
	 * pattern is immutable and shared by the copies of the regex and by match results, every copy has its own match data,
	 * so copies can be used by different threads (one regex object must not be used by several threads at the same time).
	 * Offsets and sizes are in code units of the UTF type.
	 * @tparam Utf UTF type
	 */
	template<utf_type Utf>
	class basic_regex {
	public:
		/// @brief String type of the UTF type.
		using string_type		= typename utils::pcre2_data<Utf>::string_type;
		/// @brief String view type of the UTF type.
		using string_view_type	= typename utils::pcre2_data<Utf>::string_view_type;
		/// @brief Result of a match.
		using match_result_type = basic_match_result<Utf>;

	private:
		using _pcre2_data_t	   = utils::pcre2_data<Utf>;
		using _pattern_data_t  = utils::basic_pattern_data<Utf>;
		using _match_data_type = typename _pcre2_data_t::match_data_type;
		using _sptr_type	   = typename _pcre2_data_t::sptr_type;
		using _char_type	   = typename _pcre2_data_t::string_char_type;
#if _PCRE2CPP_HAS_EXCEPTIONS
		using _regex_exception = basic_regex_exception<Utf>;
#endif

		/// @brief Deleter of the match data.
		struct _match_data_deleter {
			/// @brief Frees the match data.
			void operator()(_match_data_type* const match_data) const noexcept { _pcre2_data_t::match_data_free(match_data); }
		};

		using _match_data_ptr = std::unique_ptr<_match_data_type, _match_data_deleter>;

		/// @brief Compiled pattern (shared with copies and match results).
		std::shared_ptr<const _pattern_data_t> _pattern;
		/// @brief Offsets of the last match (own of every copy, nullptr for an invalid pattern).
		_match_data_ptr _match_data;

		/// @brief Creates match data for the compiled pattern.
		[[nodiscard]] static _match_data_ptr _create_match_data(const _pattern_data_t* const pattern) noexcept {
				if (pattern == nullptr || !pattern->is_valid()) { return nullptr; }
			return _match_data_ptr(_pcre2_data_t::match_data_from_pattern(pattern->get_code(), nullptr));
		}

		/// @brief Runs pcre2_match, returns its result (the number of groups + 1 or an error code).
		[[nodiscard]] int _match(const string_view_type text, const size_t offset, const uint32_t options) const noexcept {
			// PCRE2 accepts a null pointer only with the length 0 (an empty string_view can have nullptr)
			static constexpr _char_type Empty[1] = {};
			const _char_type* const data		 = text.data() != nullptr ? text.data() : Empty;
			return _pcre2_data_t::match(_pattern->get_code(), reinterpret_cast<_sptr_type>(data), text.size(), offset, options,
			  _match_data.get(), nullptr);
		}

		/// @brief Creates the result of the last successful match.
		[[nodiscard]] match_result_type _create_result(const string_view_type text, const size_t search_offset) const {
			const size_t* const offsets = _pcre2_data_t::get_ovector_ptr(_match_data.get());
			const size_t count			= _pcre2_data_t::get_ovector_count(_match_data.get());

			// \K in a lookahead can set the start after the end
			const size_t match_start	= offsets[0];
			const size_t match_end		= offsets[1] < match_start ? match_start : offsets[1];

			typename match_result_type::sub_match_values sub_results;
			sub_results.reserve(count - 1);
				for (size_t i = 1; i != count; ++i) {
					const size_t start = offsets[2 * i];
					const size_t end   = offsets[(2 * i) + 1];
						if (start == PCRE2_UNSET || end == PCRE2_UNSET || start < match_start) { sub_results.emplace_back(); }
						else { sub_results.emplace_back(sub_match_value { start - match_start, end < start ? 0 : end - start }); }
				}

			return match_result_type(search_offset,
			  basic_match_value<Utf> { match_start - search_offset,
				  string_type(text.substr(match_start, match_end - match_start)) },
			  std::move(sub_results), _pattern);
		}

		/// @brief Returns the offset after the character at offset (CR LF and the code units of one UTF character together).
		[[nodiscard]] size_t _next_character(const string_view_type text, size_t offset) const noexcept {
			const bool is_crlf = _pattern->is_crlf_newline() && offset + 1 < text.size() && text[offset] == _char_type('\r') &&
								 text[offset + 1] == _char_type('\n');
			offset += is_crlf ? 2 : 1;
				if (_pattern->is_utf_mode()) {
						if constexpr (_pcre2_data_t::UtfSize == 8) {
							// continuation bytes 10xxxxxx
								while (offset < text.size() && (static_cast<unsigned char>(text[offset]) & 0xC0u) == 0x80u) {
									++offset;
								}
						}
						else if constexpr (_pcre2_data_t::UtfSize == 16) {
							// low surrogate
								if (offset < text.size() && (static_cast<char16_t>(text[offset]) & 0xFC00u) == 0xDC00u) {
									++offset;
								}
						}
				}
			return offset;
		}

	public:
		/**
		 * @brief Compiles a pattern.
		 * @param pattern pattern
		 * @param opts compile options
		 * @throws basic_regex_exception when the pattern cannot be compiled (PCRE2CPP_CHANGE_ASSERTS_TO_EXCEPTIONS)
		 */
		explicit basic_regex(const string_view_type pattern, const compile_options opts = compile_options_bits::None)
			: _pattern(std::make_shared<const _pattern_data_t>(pattern, opts.value())),
			  _match_data(_create_match_data(_pattern.get())) {
#if _PCRE2CPP_HAS_EXCEPTIONS
				if (!_pattern->is_valid()) { throw _regex_exception(_pattern->get_error_code(), _pattern->get_error_offset()); }
#else
			pcre2cpp_assert(_pattern->is_valid(), "Failed to compile pattern: {}",
			  utils::to_utf8(string_view_type(get_error_message())));
#endif
		}

		/**
		 * @brief Copy of a regex: shares the compiled pattern, has its own match data.
		 * @param other copied regex
		 */
		basic_regex(const basic_regex& other) : _pattern(other._pattern), _match_data(_create_match_data(_pattern.get())) {}

		/// @brief Move constructor.
		basic_regex(basic_regex&& other) noexcept = default;

		/// @brief Destructor.
		~basic_regex() noexcept					  = default;

		/**
		 * @brief Copy assignment: shares the compiled pattern, has its own match data.
		 * @param other copied regex
		 * @return this regex
		 */
		basic_regex& operator=(const basic_regex& other) {
				if (this != &other) {
					_match_data = _create_match_data(other._pattern.get());
					_pattern	= other._pattern;
				}
			return *this;
		}

		/// @brief Move assignment.
		basic_regex& operator=(basic_regex&& other) noexcept = default;

#pragma region PATTERN

		/// @brief Returns true when the pattern was compiled (an invalid regex never matches).
		[[nodiscard]] bool is_valid() const noexcept { return _pattern != nullptr && _match_data != nullptr; }

		/// @brief Returns the PCRE2 compile error code (0 for a valid regex).
		[[nodiscard]] int get_error_code() const noexcept { return _pattern != nullptr ? _pattern->get_error_code() : 0; }

		/// @brief Returns the offset of the compile error in the pattern (0 for a valid regex).
		[[nodiscard]] size_t get_error_offset() const noexcept { return _pattern != nullptr ? _pattern->get_error_offset() : 0; }

		/// @brief Returns the message of the compile error with its offset (empty for a valid regex).
		[[nodiscard]] string_type get_error_message() const {
				if (get_error_code() == 0) { return string_type(); }
			return generate_error_message<Utf>(get_error_code(), get_error_offset());
		}

		/// @brief Returns the number of groups (capturing parentheses) of the pattern (0 for an invalid regex).
		[[nodiscard]] size_t get_sub_expressions_count() const noexcept {
				if (!is_valid()) { return 0; }
			uint32_t count = 0;
			_pcre2_data_t::get_info(_pattern->get_code(), PCRE2_INFO_CAPTURECOUNT, &count);
			return count;
		}

#pragma endregion

#pragma region MATCH

		/**
		 * @brief Searches for a match.
		 * @param text searched text
		 * @param offset offset where the search starts
		 * @param opts match options
		 * @return true when a match was found
		 */
		[[nodiscard]] bool match(const string_view_type text, const size_t offset = 0,
		  const match_options opts = match_options_bits::None) const noexcept {
			return is_valid() && _match(text, offset, opts.value()) > 0;
		}

		/**
		 * @brief Searches for a match and stores its result.
		 * @param text searched text
		 * @param result result: the match or the error code (match_error_codes::NoMatch when there is no match)
		 * @param offset offset where the search starts
		 * @param opts match options
		 * @return true when a match was found
		 */
		bool match(const string_view_type text, match_result_type& result, const size_t offset = 0,
		  const match_options opts = match_options_bits::None) const {
				if (!is_valid()) {
					result = match_result_type(match_error_codes::Null);
					return false;
				}

			const int match_code = _match(text, offset, opts.value());
				if (match_code < 0) {
					result = match_result_type(static_cast<match_error_codes>(match_code));
					return false;
				}

			result = _create_result(text, offset);
			return true;
		}

		/**
		 * @brief Checks if a match starts exactly at the offset (anchored match).
		 * @param text searched text
		 * @param offset offset where the match has to start
		 * @param opts match options (match_options_bits::Anchored is added)
		 * @return true when a match starts at the offset
		 */
		[[nodiscard]] bool match_at(const string_view_type text, const size_t offset = 0,
		  const match_options opts = match_options_bits::None) const noexcept {
			return match(text, offset, opts | match_options_bits::Anchored);
		}

		/**
		 * @brief Checks if a match starts exactly at the offset (anchored match) and stores its result.
		 * @param text searched text
		 * @param result result: the match, a result without value (no match at the offset) or the error code
		 * @param offset offset where the match has to start
		 * @param opts match options (match_options_bits::Anchored is added)
		 * @return true when a match starts at the offset
		 */
		bool match_at(const string_view_type text, match_result_type& result, const size_t offset = 0,
		  const match_options opts = match_options_bits::None) const {
				if (match(text, result, offset, opts | match_options_bits::Anchored)) { return true; }
				if (result.get_error_code() == match_error_codes::NoMatch) { result = match_result_type(offset, _pattern); }
			return false;
		}

		/**
		 * @brief Finds all matches (like the /g modifier of Perl) and appends their results.
		 * @details After an empty match the next match cannot be empty at the same offset: the search continues at the next
		 * character (CR LF and the code units of one UTF character are skipped together). Every result has the search
		 * offset passed to this function. The search stops at the first error.
		 * @param text searched text
		 * @param results vector to which the results are appended
		 * @param offset offset where the search starts
		 * @param opts match options
		 * @return true when at least one match was found
		 */
		bool match_all(const string_view_type text, std::vector<match_result_type>& results, size_t offset = 0,
		  const match_options opts = match_options_bits::None) const {
				if (!is_valid()) { return false; }

			const size_t search_offset = offset;
			const auto base_options	   = opts.value();
			// set after an empty match: a non-empty match at the same offset, or the next character
			bool after_empty_match	   = false;
			bool found				   = false;

				while (offset <= text.size()) {
					const uint32_t options =
					  after_empty_match ? base_options | PCRE2_NOTEMPTY_ATSTART | PCRE2_ANCHORED : base_options;
					const int match_code = _match(text, offset, options);

						if (match_code == PCRE2_ERROR_NOMATCH && after_empty_match) {
							after_empty_match = false;
							offset			  = _next_character(text, offset);
							continue;
						}
						if (match_code < 0) { break; }

					const size_t* const offsets = _pcre2_data_t::get_ovector_ptr(_match_data.get());
					const size_t match_start	= offsets[0];
					const size_t match_end		= offsets[1];
						// \K in a lookahead can set the start after the end: the search could not continue
						if (match_end < match_start) { break; }

					results.push_back(_create_result(text, search_offset));
					found			  = true;
					after_empty_match = match_start == match_end;
					offset			  = match_end;
				}

			return found;
		}

#pragma endregion
	};

#if _PCRE2CPP_HAS_UTF8
	/// @brief basic_regex for UTF-8.
	using u8regex = basic_regex<utf_type::Utf8>;
#endif
#if _PCRE2CPP_HAS_UTF16
	/// @brief basic_regex for UTF-16.
	using u16regex = basic_regex<utf_type::Utf16>;
#endif
#if _PCRE2CPP_HAS_UTF32
	/// @brief basic_regex for UTF-32.
	using u32regex = basic_regex<utf_type::Utf32>;
#endif
	/// @brief basic_regex for the default UTF type.
	using regex = basic_regex<DefaultUtfType>;

	/**
	 * @brief Checks if a pattern can be compiled.
	 * @tparam Utf UTF type of the pattern
	 * @param pattern pattern
	 * @param opts compile options
	 * @return true when the pattern can be compiled
	 */
	template<utf_type Utf = DefaultUtfType>
	[[nodiscard]] bool is_pattern_valid(const typename utils::pcre2_data<Utf>::string_view_type pattern,
	  const compile_options opts = compile_options_bits::None) {
		return utils::basic_pattern_data<Utf>(pattern, opts.value()).is_valid();
	}
} // namespace pcre2cpp

/// @}
#endif // _PCRE2CPP_REGEX_HPP_
