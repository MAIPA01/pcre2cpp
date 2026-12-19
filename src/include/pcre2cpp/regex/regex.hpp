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
#include <pcre2cpp/match/callout.hpp>
#include <pcre2cpp/match/dfa_match_result.hpp>
#include <pcre2cpp/match/match_context.hpp>
#include <pcre2cpp/match/match_error_codes.hpp>
#include <pcre2cpp/match/match_options.hpp>
#include <pcre2cpp/match/match_result.hpp>
#include <pcre2cpp/match/match_view.hpp>
#include <pcre2cpp/regex/compile_context.hpp>
#include <pcre2cpp/regex/compile_options.hpp>
#include <pcre2cpp/regex/jit_options.hpp>
#include <pcre2cpp/substitute/substitute_options.hpp>
#include <pcre2cpp/substitute/substitute_result.hpp>
#include <pcre2cpp/types.hpp>
#include <pcre2cpp/utils/match_context_data.hpp>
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
#include <type_traits>
#include <utility>
#include <vector>

/**
 * @defgroup pcre2cpp_regex_regex regex
 * @ingroup pcre2cpp_regex
 * @brief Compiled pattern, matching, substitution and serialization (<pcre2cpp/regex/regex.hpp>).
 * @{
 */
namespace pcre2cpp {
	/**
	 * @brief Compiled PCRE2 pattern.
	 * @details A pattern which cannot be compiled is reported with pcre2cpp_assert (the regex is then invalid, see
	 * is_valid(), and never matches) or with basic_regex_exception (PCRE2CPP_CHANGE_ASSERTS_TO_EXCEPTIONS). The compiled
	 * pattern is immutable and shared by the copies of the regex and by match results, every copy has its own match data
	 * and its own PCRE2 match context, so copies can be used by different threads (one regex object must not be used by
	 * several threads at the same time). Offsets and sizes are in code units of the UTF type. An exception thrown by a
	 * callout function of the match context is rethrown by the matching function after PCRE2 returns.
	 * @tparam Utf UTF type
	 */
	template<utf_type Utf>
	class basic_regex {
	public:
		/// @brief String type of the UTF type.
		using string_type			 = typename utils::pcre2_data<Utf>::string_type;
		/// @brief String view type of the UTF type.
		using string_view_type		 = typename utils::pcre2_data<Utf>::string_view_type;
		/// @brief Result of a match.
		using match_result_type		 = basic_match_result<Utf>;
		/// @brief View of a match (for_each_match).
		using match_view_type		 = basic_match_view<Utf>;
		/// @brief Views of all matches (match_all_views).
		using match_views_type		 = basic_match_views<Utf>;
		/// @brief Result of a DFA match.
		using dfa_match_result_type	 = basic_dfa_match_result<Utf>;
		/// @brief Result of a substitution.
		using substitute_result_type = basic_substitute_result<Utf>;
		/// @brief Settings of matching.
		using match_context_type	 = basic_match_context<Utf>;
		/// @brief A callout of the pattern.
		using callout_info_type		 = basic_callout_info<Utf>;

	private:
		using _pcre2_data_t	   = utils::pcre2_data<Utf>;
		using _pattern_data_t  = utils::basic_pattern_data<Utf>;
		using _context_data_t  = utils::basic_match_context_data<Utf>;
		using _code_type	   = typename _pcre2_data_t::code_type;
		using _match_data_type = typename _pcre2_data_t::match_data_type;
		using _sptr_type	   = typename _pcre2_data_t::sptr_type;
		using _uchar_type	   = typename _pcre2_data_t::uchar_type;
		using _char_type	   = typename _pcre2_data_t::string_char_type;
		using _pattern_ptr	   = std::shared_ptr<const _pattern_data_t>;
#if _PCRE2CPP_HAS_EXCEPTIONS
		using _regex_exception = basic_regex_exception<Utf>;
#endif

		/// @brief Initial number of matches of a DFA match (enlarged when there are more).
		static constexpr uint32_t DfaInitialPairs		= 16;
		/// @brief Maximum number of matches of a DFA match.
		static constexpr uint32_t DfaMaxPairs			= 65'536;
		/// @brief Initial size of the workspace of a DFA match in ints (enlarged when it is too small).
		static constexpr size_t DfaInitialWorkspaceSize = 1000;
		/// @brief Maximum size of the workspace of a DFA match in ints.
		static constexpr size_t DfaMaxWorkspaceSize		= 4'194'304; // 16 MiB
		/// @brief Size of the header of serialized patterns (magic number, version, configuration, number of patterns).
		static constexpr size_t SerializedHeaderSize	= 4 * sizeof(uint32_t);

		/// @brief Deleter of the match data.
		struct _match_data_deleter {
			/// @brief Frees the match data.
			void operator()(_match_data_type* const match_data) const noexcept { _pcre2_data_t::match_data_free(match_data); }
		};

		/// @brief Deleter of a compiled code.
		struct _code_deleter {
			/// @brief Frees the compiled code.
			void operator()(_code_type* const code) const noexcept { _pcre2_data_t::code_free(code); }
		};

		using _match_data_ptr = std::unique_ptr<_match_data_type, _match_data_deleter>;

		/// @brief Match data and workspace of DFA matches (kept for dfa_match_options_bits::Restart).
		struct _dfa_data {
			/// @brief Match data (the matches, not the groups).
			_match_data_ptr match_data;
			/// @brief Number of pairs of the match data.
			uint32_t pairs = 0;
			/// @brief Workspace of the DFA algorithm.
			std::vector<int> workspace;
		};

		/// @brief Compiled pattern (shared with copies and match results).
		_pattern_ptr _pattern;
		/// @brief Offsets of the last match (own of every copy, nullptr for an invalid pattern).
		_match_data_ptr _match_data;
		/// @brief PCRE2 match context of the match context (own of every copy, nullptr without a match context).
		std::unique_ptr<_context_data_t> _context;
		/// @brief Data of DFA matches (created by the first DFA match).
		mutable std::unique_ptr<_dfa_data> _dfa;

		/// @brief Regex of a compiled pattern (deserialize).
		explicit basic_regex(_pattern_ptr pattern)
			: _pattern(std::move(pattern)), _match_data(_create_match_data(_pattern.get())) {}

		/// @brief Creates match data for the compiled pattern.
		[[nodiscard]] static _match_data_ptr _create_match_data(const _pattern_data_t* const pattern) noexcept {
				if (pattern == nullptr || !pattern->is_valid()) { return nullptr; }
			return _match_data_ptr(_pcre2_data_t::match_data_from_pattern(pattern->get_code(), nullptr));
		}

		/// @brief Creates the PCRE2 match context of a copy (nullptr without a match context).
		[[nodiscard]] static std::unique_ptr<_context_data_t> _copy_context(const std::unique_ptr<_context_data_t>& context) {
				if (context == nullptr) { return nullptr; }
			return std::make_unique<_context_data_t>(context->get_settings());
		}

		/// @brief Returns a pointer which PCRE2 accepts for the text (an empty string_view can have nullptr).
		[[nodiscard]] static _sptr_type _text_ptr(const string_view_type text) noexcept {
			static constexpr _char_type Empty[1] = {};
			return reinterpret_cast<_sptr_type>(text.data() != nullptr ? text.data() : Empty);
		}

		/// @brief Returns the PCRE2 match context (nullptr without a match context).
		[[nodiscard]] typename _pcre2_data_t::match_ctx_type* _match_context() const noexcept {
			return _context != nullptr ? _context->get() : nullptr;
		}

		/// @brief Rethrows an exception thrown by a callout function during the last call of PCRE2.
		void _rethrow_callout_exception() const {
				if (_context != nullptr) { _context->rethrow_exception(); }
		}

		/// @brief Reports a wrong use (assert or exception), with the message of the PCRE2 error code when it is not 0.
		static void _report_misuse([[maybe_unused]] const char* const message, [[maybe_unused]] const int error_code) {
#if _PCRE2CPP_HAS_EXCEPTIONS
				if (error_code != 0) { throw _regex_exception(error_code); }
			using char_type = typename string_type::value_type;
			throw _regex_exception(string_view_type(utils::widen_ascii<char_type>(message)));
#else
			pcre2cpp_assert(false, "{}{}{}", message, error_code != 0 ? ": " : "",
			  error_code != 0 ? utils::to_utf8(string_view_type(generate_error_message<Utf>(error_code))) : std::string());
#endif
		}

		/// @brief Runs pcre2_match, returns its result (the number of groups + 1 or an error code).
		[[nodiscard]] int _match(const string_view_type text, const size_t offset, const uint32_t options) const noexcept {
			return _pcre2_data_t::match(_pattern->get_code(), _text_ptr(text), text.size(), offset, options, _match_data.get(),
			  _match_context());
		}

		/// @brief Creates the result of a match from its offsets (pairs: the whole match and the groups).
		[[nodiscard]] match_result_type _create_result(const string_view_type text, const size_t* const offsets,
		  const size_t pairs, const size_t search_offset) const {
			// \K in a lookahead can set the start after the end
			const size_t match_start = offsets[0];
			const size_t match_end	 = offsets[1] < match_start ? match_start : offsets[1];

			typename match_result_type::sub_match_values sub_results;
			sub_results.reserve(pairs - 1);
				for (size_t i = 1; i != pairs; ++i) {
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

		/// @brief Creates the result of the last successful match.
		[[nodiscard]] match_result_type _create_result(const string_view_type text, const size_t search_offset) const {
			return _create_result(text, _pcre2_data_t::get_ovector_ptr(_match_data.get()),
			  _pcre2_data_t::get_ovector_count(_match_data.get()), search_offset);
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

		/**
		 * @brief Finds all matches (like the /g modifier of Perl) and calls on_match with the offsets of every match.
		 * @details After an empty match the next match cannot be empty at the same offset: the search continues at the
		 * next character. The search stops at the first error or when on_match returns false.
		 */
		template<class OnMatch>
		void _match_loop(const string_view_type text, size_t offset, const uint32_t base_options, OnMatch& on_match) const {
			// set after an empty match: a non-empty match at the same offset, or the next character
			bool after_empty_match = false;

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
						if (!on_match(offsets)) { break; }

					after_empty_match = match_start == match_end;
					offset			  = match_end;
				}

			_rethrow_callout_exception();
		}

		/// @brief Returns the data of DFA matches (created by the first DFA match).
		[[nodiscard]] _dfa_data& _get_dfa_data() const {
				if (_dfa == nullptr) {
					_dfa = std::make_unique<_dfa_data>();
					_dfa->match_data.reset(_pcre2_data_t::match_data_create(DfaInitialPairs, nullptr));
					_dfa->pairs = DfaInitialPairs;
					_dfa->workspace.resize(DfaInitialWorkspaceSize);
				}
			return *_dfa;
		}

		/// @brief Adds a callout of the pattern to the vector (pcre2_callout_enumerate).
		static int _enumerate_callout(typename _pcre2_data_t::callout_enumerate_block_type* const block,
		  void* const data) noexcept {
			auto* const callouts = static_cast<std::vector<callout_info_type>*>(data);
			const auto add		 = [&]() -> void {
				string_type callout_string;
					if (block->callout_string != nullptr) {
						callout_string.assign(reinterpret_cast<const _char_type*>(block->callout_string),
						  block->callout_string_length);
					}
				callouts->push_back(callout_info_type { block->callout_number, std::move(callout_string),
					block->callout_string_offset, block->pattern_position, block->next_item_length });
			};
#if _PCRE2CPP_HAS_TRY_CATCH
				try {
					add();
				}
				catch (...) {
					return PCRE2_ERROR_NOMEMORY;
				}
#else
			add();
#endif
			return 0;
		}

		/// @brief Serializes compiled codes (an empty vector for an error).
		[[nodiscard]] static std::vector<uint8_t> _serialize(std::vector<const _code_type*>& codes) {
				if (codes.empty()) { return {}; }
			uint8_t* bytes = nullptr;
			size_t size	   = 0;
			const int32_t code =
			  _pcre2_data_t::serialize_encode(codes.data(), static_cast<int32_t>(codes.size()), &bytes, &size, nullptr);
				if (code < 0) {
					_report_misuse("Failed to serialize patterns", code);
					return {};
				}
			std::vector<uint8_t> serialized(bytes, bytes + size);
			_pcre2_data_t::serialize_free(bytes);
			return serialized;
		}

	public:
		/**
		 * @brief Compiles a pattern.
		 * @param pattern pattern
		 * @param opts compile options
		 * @throws basic_regex_exception when the pattern cannot be compiled (PCRE2CPP_CHANGE_ASSERTS_TO_EXCEPTIONS)
		 */
		explicit basic_regex(const string_view_type pattern, const compile_options opts = compile_options_bits::None)
			: basic_regex(pattern, opts, nullptr) {}

		/**
		 * @brief Compiles a pattern with a compile context (newline, limits, extra options, recursion guard).
		 * @param pattern pattern
		 * @param opts compile options
		 * @param context compile context
		 * @throws basic_regex_exception when the pattern cannot be compiled (PCRE2CPP_CHANGE_ASSERTS_TO_EXCEPTIONS)
		 * @throws any exception thrown by the recursion guard of the compile context
		 */
		basic_regex(const string_view_type pattern, const compile_options opts, const compile_context& context)
			: basic_regex(pattern, opts, &context) {}

	private:
		/// @brief Compiles a pattern with an optional compile context.
		basic_regex(const string_view_type pattern, const compile_options opts, const compile_context* const context)
			: _pattern(std::make_shared<const _pattern_data_t>(pattern, opts.value(), context)),
			  _match_data(_create_match_data(_pattern.get())) {
#if _PCRE2CPP_HAS_EXCEPTIONS
				if (!_pattern->is_valid()) { throw _regex_exception(_pattern->get_error_code(), _pattern->get_error_offset()); }
#else
			pcre2cpp_assert(_pattern->is_valid(), "Failed to compile pattern: {}",
			  utils::to_utf8(string_view_type(get_error_message())));
#endif
		}

	public:
		/**
		 * @brief Copy of a regex: shares the compiled pattern and the settings of the match context, has its own match
		 * data and PCRE2 match context.
		 * @param other copied regex
		 */
		basic_regex(const basic_regex& other)
			: _pattern(other._pattern), _match_data(_create_match_data(_pattern.get())), _context(_copy_context(other._context)) {
		}

		/// @brief Move constructor.
		basic_regex(basic_regex&& other) noexcept = default;

		/// @brief Destructor.
		~basic_regex() noexcept					  = default;

		/**
		 * @brief Copy assignment: shares the compiled pattern and the settings of the match context, has its own match
		 * data and PCRE2 match context.
		 * @param other copied regex
		 * @return this regex
		 */
		basic_regex& operator=(const basic_regex& other) {
				if (this != &other) {
					_match_data = _create_match_data(other._pattern.get());
					_context	= _copy_context(other._context);
					_pattern	= other._pattern;
					_dfa.reset();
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

		/// @brief Returns the callouts of the pattern in the order of the pattern (empty for an invalid regex).
		[[nodiscard]] std::vector<callout_info_type> get_callouts() const {
			std::vector<callout_info_type> callouts;
				if (is_valid()) { _pcre2_data_t::callout_enumerate(_pattern->get_code(), &_enumerate_callout, &callouts); }
			return callouts;
		}

#pragma endregion

#pragma region JIT

		/**
		 * @brief Compiles the pattern with JIT (just-in-time compilation to machine code): matches become much faster.
		 * @details The regex gets a new compiled pattern (copies of the regex and match results keep the previous one), so
		 * it is safe when copies are used by other threads. A match uses JIT only for the compiled modes, the interpreter
		 * otherwise (or with match_options_bits::NoJIT). DFA matches never use JIT.
		 * @param opts compiled match modes
		 * @return true when the pattern was compiled with JIT (false for an invalid regex, jit_options_bits::None or when
		 * JIT is not available, see is_jit_available())
		 */
		bool jit_compile(const jit_options opts = jit_options_bits::Complete) {
				if (!is_valid() || opts.value() == 0) { return false; }
			auto pattern = std::make_shared<_pattern_data_t>(_pcre2_data_t::code_copy(_pattern->get_code()));
				if (!pattern->is_valid() || pattern->jit_compile(opts.value()) != 0) { return false; }
			_pattern = std::move(pattern);
			return true;
		}

		/// @brief Returns true when the pattern was compiled with JIT (for full matching).
		[[nodiscard]] bool is_jit_compiled() const noexcept { return is_valid() && _pattern->get_jit_size() != 0; }

#pragma endregion

#pragma region MATCH_CONTEXT

		/**
		 * @brief Sets the settings of every match, DFA match and substitution of this regex (copied, shared with the
		 * copies of the regex).
		 * @param context settings of matching
		 */
		void set_match_context(const match_context_type& context) {
			_context = std::make_unique<_context_data_t>(std::make_shared<const match_context_type>(context));
		}

		/// @brief Removes the match context (the defaults of PCRE2).
		void reset_match_context() noexcept { _context.reset(); }

		/// @brief Returns the settings of matching (nullptr without a match context).
		[[nodiscard]] const match_context_type* get_match_context() const noexcept {
			return _context != nullptr ? _context->get_settings().get() : nullptr;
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
		  const match_options opts = match_options_bits::None) const {
				if (!is_valid()) { return false; }
			const int match_code = _match(text, offset, opts.value());
			_rethrow_callout_exception();
			return match_code > 0;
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
			_rethrow_callout_exception();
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
		  const match_options opts = match_options_bits::None) const {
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
		 * offset passed to this function. The search stops at the first error. match_all_views and for_each_match find
		 * the same matches without copying the text.
		 * @param text searched text
		 * @param results vector to which the results are appended
		 * @param offset offset where the search starts
		 * @param opts match options
		 * @return true when at least one match was found
		 */
		bool match_all(const string_view_type text, std::vector<match_result_type>& results, const size_t offset = 0,
		  const match_options opts = match_options_bits::None) const {
				if (!is_valid()) { return false; }
			// the offsets of all matches first: the results are created in a vector of the right size
			const match_views_type views = match_all_views(text, offset, opts);
			results.reserve(results.size() + views.size());
				for (size_t i = 0; i != views.size(); ++i) {
					results.push_back(_create_result(text, views._offsets.data() + (i * 2 * views._pairs), views._pairs, offset));
				}
			return !views.empty();
		}

		/**
		 * @brief Finds all matches like match_all and returns their views (no copies of the text, one vector of offsets).
		 * @param text searched text (it has to outlive the views)
		 * @param offset offset where the search starts
		 * @param opts match options
		 * @return views of all matches (empty for an invalid regex or without matches)
		 */
		[[nodiscard]] match_views_type match_all_views(const string_view_type text, const size_t offset = 0,
		  const match_options opts = match_options_bits::None) const {
				if (!is_valid()) { return match_views_type(); }
			match_views_type views(text, offset, _pcre2_data_t::get_ovector_count(_match_data.get()), _pattern);
			auto on_match = [&](const size_t* const offsets) -> bool {
				views._append(offsets);
				return true;
			};
			_match_loop(text, offset, opts.value(), on_match);
			return views;
		}

		/**
		 * @brief Finds all matches like match_all and calls the function with the view of every match (no allocations).
		 * @details The view is valid only during the call. The function returns void or bool (false stops the search).
		 * @param text searched text
		 * @param func function called with const match_view_type&
		 * @param offset offset where the search starts
		 * @param opts match options
		 * @return number of matches passed to the function
		 */
		template<class Func>
		size_t for_each_match(const string_view_type text, Func&& func, const size_t offset = 0,
		  const match_options opts = match_options_bits::None) const {
				if (!is_valid()) { return 0; }
			const size_t pairs = _pcre2_data_t::get_ovector_count(_match_data.get());
			size_t count	   = 0;
			auto on_match	   = [&](const size_t* const offsets) -> bool {
				const match_view_type view(text, offsets, pairs, offset, _pattern);
				++count;
					if constexpr (std::is_same_v<decltype(func(view)), bool>) { return static_cast<bool>(func(view)); }
					else {
						func(view);
						return true;
					}
			};
			_match_loop(text, offset, opts.value(), on_match);
			return count;
		}

#pragma endregion

#pragma region DFA_MATCH

		/**
		 * @brief Searches for a match with the DFA algorithm: finds every match at the first offset where the pattern
		 * matches (the longest first) and stores the result.
		 * @details The DFA algorithm does not set groups and does not support back references, \\C and \\K
		 * (match_error_codes::DfaUItem). The workspace and the match data grow as needed, except for
		 * dfa_match_options_bits::Restart which continues the previous partial DFA match of this regex object.
		 * @param text searched text
		 * @param result result: the matches or the error code
		 * @param offset offset where the search starts
		 * @param opts DFA match options
		 * @return true when a match was found
		 */
		bool dfa_match(const string_view_type text, dfa_match_result_type& result, const size_t offset = 0,
		  const dfa_match_options opts = dfa_match_options_bits::None) const {
				if (!is_valid()) {
					result = dfa_match_result_type(match_error_codes::Null);
					return false;
				}

			_dfa_data& dfa	   = _get_dfa_data();
			const bool restart = (opts.value() & PCRE2_DFA_RESTART) != 0;
			int match_code	   = PCRE2_ERROR_NOMEMORY;
				while (dfa.match_data != nullptr) {
					match_code = _pcre2_data_t::dfa_match(_pattern->get_code(), _text_ptr(text), text.size(), offset,
					  opts.value(), dfa.match_data.get(), _match_context(), dfa.workspace.data(), dfa.workspace.size());
						if (restart) { break; }
						if (match_code == PCRE2_ERROR_DFA_WSSIZE && dfa.workspace.size() < DfaMaxWorkspaceSize) {
							dfa.workspace.resize(dfa.workspace.size() * 2);
							continue;
						}
						// 0: more matches than pairs of the match data
						if (match_code == 0 && dfa.pairs < DfaMaxPairs) {
							dfa.pairs *= 2;
							dfa.match_data.reset(_pcre2_data_t::match_data_create(dfa.pairs, nullptr));
							match_code = PCRE2_ERROR_NOMEMORY;
							continue;
						}
					break;
				}
			_rethrow_callout_exception();

				if (match_code < 0) {
					result = dfa_match_result_type(static_cast<match_error_codes>(match_code));
					return false;
				}

			const size_t count			= match_code == 0 ? dfa.pairs : static_cast<size_t>(match_code);
			const size_t* const offsets = _pcre2_data_t::get_ovector_ptr(dfa.match_data.get());
			std::vector<size_t> sizes;
			sizes.reserve(count);
				for (size_t i = 0; i != count; ++i) { sizes.push_back(offsets[(2 * i) + 1] - offsets[2 * i]); }
			string_type value(text.substr(offsets[0], sizes[0]));
			result = dfa_match_result_type(offset, offsets[0] - offset, std::move(value), std::move(sizes));
			return true;
		}

		/**
		 * @brief Checks if the pattern matches with the DFA algorithm.
		 * @param text searched text
		 * @param offset offset where the search starts
		 * @param opts DFA match options
		 * @return true when a match was found
		 */
		[[nodiscard]] bool dfa_match(const string_view_type text, const size_t offset = 0,
		  const dfa_match_options opts = dfa_match_options_bits::None) const {
			dfa_match_result_type result;
			return dfa_match(text, result, offset, opts);
		}

#pragma endregion

#pragma region SUBSTITUTE

		/**
		 * @brief Replaces the first match (or all matches with substitute_options_bits::Global) with the replacement.
		 * @details The replacement can insert groups: $n, ${n}, $name, ${name}, $$, $& and more with
		 * substitute_options_bits::Extended (see pcre2_substitute). Without a match the result is the unchanged text.
		 * The match data of this regex is used (substitute_options_bits::Matched uses its last match).
		 * @param text text
		 * @param replacement replacement
		 * @param offset offset where the search starts
		 * @param sopts substitute options
		 * @param mopts match options
		 * @return the new text and the number of replacements, or the error code
		 */
		[[nodiscard]] substitute_result_type substitute(const string_view_type text, const string_view_type replacement,
		  const size_t offset = 0, const substitute_options sopts = substitute_options_bits::None,
		  const match_options mopts = match_options_bits::None) const {
				if (!is_valid()) { return substitute_result_type(match_error_codes::Null); }

			const uint32_t options = sopts.value() | mopts.value() | PCRE2_SUBSTITUTE_OVERFLOW_LENGTH;
			bool has_callouts	   = false;
				if (_context != nullptr) {
					_context->set_subject_length(text.size());
					const auto& settings = *_context->get_settings();
					has_callouts		 = static_cast<bool>(settings.get_substitute_callout()) ||
										   static_cast<bool>(settings.get_substitute_case_callout());
				}

			// a too small output makes PCRE2 find all matches again (the needed size is computed first), so a global
			// substitution gets 1.5 times the text; PCRE2 does not call the substitution callouts when the output is too
			// small, so with callouts the size is computed first (an empty output) and they are called once
			const bool is_global	   = (sopts.value() & PCRE2_SUBSTITUTE_GLOBAL) != 0;
			const size_t expected_size = text.size() + (is_global ? text.size() / 2 : 0) + replacement.size() + 64;
			string_type output(has_callouts ? 0 : expected_size, _char_type());
				for (;;) {
					size_t length		 = output.size();
					const int match_code = _pcre2_data_t::substitute(_pattern->get_code(), _text_ptr(text), text.size(), offset,
					  options, _match_data.get(), _match_context(), _text_ptr(replacement), replacement.size(),
					  reinterpret_cast<_uchar_type*>(output.data()), &length);
					_rethrow_callout_exception();
						if (match_code == PCRE2_ERROR_NOMEMORY && length != PCRE2_UNSET && length > output.size()) {
							output.resize(length);
							continue;
						}
						if (match_code < 0) { return substitute_result_type(static_cast<match_error_codes>(match_code), length); }
					output.resize(length);
					return substitute_result_type(std::move(output), static_cast<size_t>(match_code));
				}
		}

#pragma endregion

#pragma region SERIALIZATION

		/**
		 * @brief Serializes the compiled pattern (to save it and load it with deserialize without compiling).
		 * @details The data can be loaded only by the same version and configuration of PCRE2 (code unit width,
		 * endianness), JIT code is not serialized.
		 * @return serialized pattern (empty and assert for an invalid regex)
		 * @throws basic_regex_exception for an invalid regex (PCRE2CPP_CHANGE_ASSERTS_TO_EXCEPTIONS)
		 */
		[[nodiscard]] std::vector<uint8_t> serialize() const {
				if (!is_valid()) {
					_report_misuse("Cannot serialize an invalid regex", 0);
					return {};
				}
			std::vector<const _code_type*> codes { _pattern->get_code() };
			return _serialize(codes);
		}

		/**
		 * @brief Serializes compiled patterns together (they share one copy of the character tables).
		 * @param regexes regexes to serialize
		 * @return serialized patterns (empty for an empty vector, empty and assert when a regex is invalid)
		 * @throws basic_regex_exception when a regex is invalid (PCRE2CPP_CHANGE_ASSERTS_TO_EXCEPTIONS)
		 */
		[[nodiscard]] static std::vector<uint8_t> serialize(const std::vector<basic_regex>& regexes) {
			std::vector<const _code_type*> codes;
			codes.reserve(regexes.size());
				for (const basic_regex& expression : regexes) {
						if (!expression.is_valid()) {
							_report_misuse("Cannot serialize an invalid regex", 0);
							return {};
						}
					codes.push_back(expression._pattern->get_code());
				}
			return _serialize(codes);
		}

		/**
		 * @brief Returns the number of patterns of serialized data.
		 * @param bytes serialized patterns
		 * @return number of patterns or a negative PCRE2 error code (match_error_codes::BadSerializedData, BadMagic,
		 * BadMode)
		 */
		[[nodiscard]] static int32_t get_serialized_patterns_count(const std::vector<uint8_t>& bytes) noexcept {
				if (bytes.size() < SerializedHeaderSize) { return PCRE2_ERROR_BADSERIALIZEDDATA; }
			return _pcre2_data_t::serialize_get_number_of_codes(bytes.data());
		}

		/**
		 * @brief Loads serialized patterns (created by serialize with the same configuration of PCRE2).
		 * @details PCRE2 checks the header of the data, not the whole data, so only trusted data can be loaded.
		 * @param bytes serialized patterns
		 * @return regexes in the order of serialization (empty and assert for invalid data)
		 * @throws basic_regex_exception for invalid data (PCRE2CPP_CHANGE_ASSERTS_TO_EXCEPTIONS)
		 */
		[[nodiscard]] static std::vector<basic_regex> deserialize(const std::vector<uint8_t>& bytes) {
			const int32_t count = get_serialized_patterns_count(bytes);
				if (count <= 0) {
					_report_misuse("Failed to deserialize patterns", count < 0 ? count : PCRE2_ERROR_BADSERIALIZEDDATA);
					return {};
				}

			std::vector<_code_type*> codes(static_cast<size_t>(count), nullptr);
			const int32_t decoded = _pcre2_data_t::serialize_decode(codes.data(), count, bytes.data(), nullptr);
				if (decoded < 0) {
					_report_misuse("Failed to deserialize patterns", decoded);
					return {};
				}

			// owned before anything can throw
			std::vector<std::unique_ptr<_code_type, _code_deleter>> owned;
			owned.reserve(codes.size());
				for (_code_type* const code : codes) { owned.emplace_back(code); }

			std::vector<basic_regex> regexes;
			regexes.reserve(owned.size());
				for (auto& code : owned) {
					auto pattern = std::make_shared<const _pattern_data_t>(code.get());
					static_cast<void>(code.release());
					regexes.push_back(basic_regex(std::move(pattern)));
				}
			return regexes;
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

	/**
	 * @brief Checks if a pattern can be compiled with a compile context.
	 * @tparam Utf UTF type of the pattern
	 * @param pattern pattern
	 * @param opts compile options
	 * @param context compile context
	 * @return true when the pattern can be compiled
	 */
	template<utf_type Utf = DefaultUtfType>
	[[nodiscard]] bool is_pattern_valid(const typename utils::pcre2_data<Utf>::string_view_type pattern,
	  const compile_options opts, const compile_context& context) {
		return utils::basic_pattern_data<Utf>(pattern, opts.value(), &context).is_valid();
	}

	/**
	 * @brief Checks if JIT can be used: PCRE2 was built with JIT and executable memory can be allocated.
	 * @return true when basic_regex::jit_compile can succeed
	 */
	[[nodiscard]] inline bool is_jit_available() noexcept {
		using pcre2_data_t = utils::pcre2_data<DefaultUtfType>;
		uint32_t jit	   = 0;
			if (pcre2_data_t::config(PCRE2_CONFIG_JIT, &jit) < 0 || jit == 0) { return false; }
		return pcre2_data_t::jit_compile(nullptr, PCRE2_JIT_TEST_ALLOC) == 0;
	}
} // namespace pcre2cpp

/// @}
#endif // _PCRE2CPP_REGEX_HPP_
