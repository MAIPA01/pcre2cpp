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
#include <pcre2cpp/memory/character_tables.hpp>
#include <pcre2cpp/memory/general_context.hpp>
#include <pcre2cpp/regex/compile_context.hpp>
#include <pcre2cpp/regex/compile_options.hpp>
#include <pcre2cpp/regex/jit_options.hpp>
#include <pcre2cpp/substitute/substitute_options.hpp>
#include <pcre2cpp/substitute/substitute_result.hpp>
#include <pcre2cpp/types.hpp>
#include <pcre2cpp/utils/match_context_data.hpp>
#include <pcre2cpp/utils/match_offsets.hpp>
#include <pcre2cpp/utils/pattern_data.hpp>
#include <pcre2cpp/utils/pcre2_data.hpp>
#if _PCRE2CPP_HAS_ASSERTS
#include <pcre2cpp/utils/assert.hpp>
#include <pcre2cpp/utils/string_utils.hpp>
#endif

#include <pcre2.h>

#include <algorithm>
#include <bitset>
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
		using _offsets_type	   = utils::basic_match_offsets<Utf>;
		using _offsets_ptr	   = std::shared_ptr<_offsets_type>;
		using _general_type	   = typename _pcre2_data_t::general_ctx_type;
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
		/// @brief Match options accepted by pcre2_jit_match (the JIT fast path).
		static constexpr uint32_t JitFastPathOptions	= PCRE2_NOTBOL | PCRE2_NOTEOL | PCRE2_NOTEMPTY | PCRE2_NOTEMPTY_ATSTART |
														  PCRE2_NO_UTF_CHECK | PCRE2_PARTIAL_HARD | PCRE2_PARTIAL_SOFT;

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

		/// @brief Returns the native allocator of the pattern (nullptr: the allocator of PCRE2).
		[[nodiscard]] static _general_type* _general(const _pattern_data_t* const pattern) noexcept {
			return pattern != nullptr ? pattern->get_general_context().template get_native<Utf>() : nullptr;
		}

		/// @brief Creates match data for the compiled pattern (with the allocator of the pattern).
		[[nodiscard]] static _match_data_ptr _create_match_data(const _pattern_data_t* const pattern) noexcept {
				if (pattern == nullptr || !pattern->is_valid()) { return nullptr; }
			return _match_data_ptr(_pcre2_data_t::match_data_from_pattern(pattern->get_code(), _general(pattern)));
		}

		/// @brief Creates the PCRE2 match context of a copy (nullptr without a match context).
		[[nodiscard]] static std::unique_ptr<_context_data_t> _copy_context(const std::unique_ptr<_context_data_t>& context,
		  const _pattern_data_t* const pattern) {
				if (context == nullptr) { return nullptr; }
			return std::make_unique<_context_data_t>(context->get_settings(), _general(pattern));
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

		/**
		 * @brief Returns true when pcre2_jit_match can be used instead of pcre2_match: it skips the checks of pcre2_match,
		 * so it is used only when every check would pass.
		 */
		[[nodiscard]] bool _can_use_jit_match(const string_view_type text, const size_t offset,
		  const uint32_t options) const noexcept {
			const uint32_t jit_options = _pattern->get_jit_options();
				if (jit_options == 0 || (options & ~JitFastPathOptions) != 0 || offset > text.size()) { return false; }
			// the match mode has to be compiled (pcre2_match uses the interpreter otherwise)
			const uint32_t mode = (options & PCRE2_PARTIAL_HARD) != 0 ? PCRE2_JIT_PARTIAL_HARD :
								  (options & PCRE2_PARTIAL_SOFT) != 0 ? PCRE2_JIT_PARTIAL_SOFT :
																		PCRE2_JIT_COMPLETE;
				if ((jit_options & mode) == 0) { return false; }
				// invalid UTF is undefined behavior of pcre2_jit_match: only a checked text or MATCH_INVALID_UTF
				if (_pattern->is_utf_mode() && (options & PCRE2_NO_UTF_CHECK) == 0 && !_pattern->is_match_invalid_utf()) {
					return false;
				}
				// an offset limit only with USE_OFFSET_LIMIT and not after the end of the text
				if (_context != nullptr) {
						if (const auto limit = _context->get_settings()->get_offset_limit()) {
							return _pattern->is_offset_limit_used() && *limit <= text.size();
						}
				}
			return true;
		}

		/// @brief Runs pcre2_match (pcre2_jit_match when it is safe), returns the number of groups + 1 or an error code.
		[[nodiscard]] int _match(const string_view_type text, const size_t offset, const uint32_t options) const noexcept {
				if (_can_use_jit_match(text, offset, options)) {
					return _pcre2_data_t::jit_match(_pattern->get_code(), _text_ptr(text), text.size(), offset, options,
					  _match_data.get(), _match_context());
				}
			return _pcre2_data_t::match(_pattern->get_code(), _text_ptr(text), text.size(), offset, options, _match_data.get(),
			  _match_context());
		}

		/**
		 * @brief Returns empty offsets for the results of a match: the offsets of the result when only it refers to them
		 * (a match in a loop does not allocate), new ones otherwise.
		 */
		[[nodiscard]] _offsets_ptr _take_offsets(match_result_type& result, const string_view_type text,
		  const size_t search_offset) const {
			_offsets_ptr offsets =
			  result._offsets.use_count() == 1 ? std::move(result._offsets) : std::make_shared<_offsets_type>();
			offsets->reset(_pattern, _pcre2_data_t::get_ovector_count(_match_data.get()), text, search_offset);
			return offsets;
		}

		/// @brief Adds the last successful match to the offsets.
		void _append_match(_offsets_type& offsets) const {
			offsets.append(_pcre2_data_t::get_ovector_ptr(_match_data.get()), _pcre2_data_t::get_startchar(_match_data.get()),
			  _pcre2_data_t::get_mark(_match_data.get()));
		}

		/**
		 * @brief Finds all matches (like the /g modifier of Perl) and calls on_match with the offsets of every match.
		 * @details The offset and the options of the next match come from pcre2_next_match (after an empty match the next
		 * match cannot be empty at the same offset, like in pcre2_substitute). The search stops at the first error, at a
		 * match which ends before its start (\K in a lookahead) or when on_match returns false.
		 */
		template<class OnMatch>
		void _match_loop(const string_view_type text, size_t offset, const uint32_t base_options, OnMatch& on_match) const {
			// options of the next match set by pcre2_next_match
			uint32_t next_options = 0;
			// the first match checks the UTF of the text from the offset, the next matches need not check it again (it also
			// allows the JIT fast path)
			uint32_t utf_check	  = 0;

				while (true) {
						if (_match(text, offset, base_options | next_options | utf_check) < 0) { break; }

					const size_t* const offsets = _pcre2_data_t::get_ovector_ptr(_match_data.get());
						// \K in a lookahead can set the start after the end: such a match has no value
						if (offsets[1] < offsets[0]) { break; }
						if (!on_match(offsets)) { break; }
					utf_check = PCRE2_NO_UTF_CHECK;
						// a non-empty match which ends after the offset: pcre2_next_match would continue at its end
						if (offsets[0] < offsets[1] && offsets[1] != offset) {
							offset		 = offsets[1];
							next_options = 0;
							continue;
						}
						if (!_pcre2_data_t::next_match(_match_data.get(), &offset, &next_options)) { break; }
				}

			_rethrow_callout_exception();
		}

		/// @brief Returns the data of DFA matches (created by the first DFA match).
		[[nodiscard]] _dfa_data& _get_dfa_data() const {
				if (_dfa == nullptr) {
					_dfa = std::make_unique<_dfa_data>();
					_dfa->match_data.reset(_pcre2_data_t::match_data_create(DfaInitialPairs, _general(_pattern.get())));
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
		[[nodiscard]] static std::vector<uint8_t> _serialize(std::vector<const _code_type*>& codes,
		  _general_type* const general) {
				if (codes.empty()) { return {}; }
			uint8_t* bytes = nullptr;
			size_t size	   = 0;
			const int32_t code =
			  _pcre2_data_t::serialize_encode(codes.data(), static_cast<int32_t>(codes.size()), &bytes, &size, general);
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
			: _pattern(other._pattern), _match_data(_create_match_data(_pattern.get())),
			  _context(_copy_context(other._context, other._pattern.get())) {}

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
					// the old memory of PCRE2 is freed before the old pattern (it can own the allocator)
					_dfa.reset();
					_match_data = _create_match_data(other._pattern.get());
					_context	= _copy_context(other._context, other._pattern.get());
					_pattern	= other._pattern;
				}
			return *this;
		}

		/**
		 * @brief Move assignment.
		 * @param other moved regex
		 * @return this regex
		 */
		basic_regex& operator=(basic_regex&& other) noexcept {
				if (this != &other) {
					// the old memory of PCRE2 is freed before the old pattern (it can own the allocator)
					_dfa		= std::move(other._dfa);
					_context	= std::move(other._context);
					_match_data = std::move(other._match_data);
					_pattern	= std::move(other._pattern);
				}
			return *this;
		}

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

	private:
		/// @brief Returns a value of pcre2_pattern_info (the default value for an invalid regex or an unset value).
		template<class T>
		[[nodiscard]] T _info(const uint32_t what, const T default_value = T()) const noexcept {
				if (!is_valid()) { return default_value; }
			T value = default_value;
			return _pattern->get_info(what, static_cast<void*>(&value)) == 0 ? value : default_value;
		}

		/// @brief Returns a limit set in the pattern ((*LIMIT_MATCH=n) etc.), std::nullopt when it is not set.
		[[nodiscard]] std::optional<uint32_t> _info_limit(const uint32_t what) const noexcept {
				if (!is_valid()) { return std::nullopt; }
			uint32_t value = 0;
			return _pattern->get_info(what, &value) == 0 ? std::optional<uint32_t>(value) : std::nullopt;
		}

	public:
		/// @brief Returns the compile options passed to the constructor (PCRE2_INFO_ARGOPTIONS).
		[[nodiscard]] compile_options get_compile_options() const noexcept {
			return compile_options(static_cast<compile_options_bits>(_info<uint32_t>(PCRE2_INFO_ARGOPTIONS)));
		}

		/// @brief Returns all compile options, also those set in the pattern, e.g. (*UTF) (PCRE2_INFO_ALLOPTIONS).
		[[nodiscard]] compile_options get_all_compile_options() const noexcept {
			return compile_options(static_cast<compile_options_bits>(_info<uint32_t>(PCRE2_INFO_ALLOPTIONS)));
		}

		/// @brief Returns the extra compile options of the compile context (PCRE2_INFO_EXTRAOPTIONS).
		[[nodiscard]] extra_compile_options get_extra_compile_options() const noexcept {
			return extra_compile_options(static_cast<extra_compile_options_bits>(_info<uint32_t>(PCRE2_INFO_EXTRAOPTIONS)));
		}

		/// @brief Returns the number of the highest back reference (0 without back references, PCRE2_INFO_BACKREFMAX).
		[[nodiscard]] uint32_t get_back_reference_max() const noexcept { return _info<uint32_t>(PCRE2_INFO_BACKREFMAX); }

		/// @brief Returns the characters matched by \\R (PCRE2_INFO_BSR).
		[[nodiscard]] bsr_type get_bsr() const noexcept {
			return static_cast<bsr_type>(_info<uint32_t>(PCRE2_INFO_BSR, PCRE2_BSR_UNICODE));
		}

		/// @brief Returns the newline sequence (PCRE2_INFO_NEWLINE).
		[[nodiscard]] newline_type get_newline() const noexcept {
			return static_cast<newline_type>(_info<uint32_t>(PCRE2_INFO_NEWLINE, PCRE2_NEWLINE_LF));
		}

		/// @brief Returns the match limit set in the pattern with (*LIMIT_MATCH=n) (PCRE2_INFO_MATCHLIMIT).
		[[nodiscard]] std::optional<uint32_t> get_match_limit() const noexcept { return _info_limit(PCRE2_INFO_MATCHLIMIT); }

		/// @brief Returns the depth limit set in the pattern with (*LIMIT_DEPTH=n) (PCRE2_INFO_DEPTHLIMIT).
		[[nodiscard]] std::optional<uint32_t> get_depth_limit() const noexcept { return _info_limit(PCRE2_INFO_DEPTHLIMIT); }

		/// @brief Returns the heap limit set in the pattern with (*LIMIT_HEAP=n) in KiB (PCRE2_INFO_HEAPLIMIT).
		[[nodiscard]] std::optional<uint32_t> get_heap_limit() const noexcept { return _info_limit(PCRE2_INFO_HEAPLIMIT); }

		/// @brief Returns the code unit which starts every match (std::nullopt when there is none, PCRE2_INFO_FIRSTCODEUNIT).
		[[nodiscard]] std::optional<uint32_t> get_first_code_unit() const noexcept {
				if (_info<uint32_t>(PCRE2_INFO_FIRSTCODETYPE) != 1) { return std::nullopt; }
			return _info<uint32_t>(PCRE2_INFO_FIRSTCODEUNIT);
		}

		/// @brief Returns true when every match starts at the beginning of the text or after a newline (PCRE2_INFO_FIRSTCODETYPE).
		[[nodiscard]] bool is_start_of_line_anchored() const noexcept { return _info<uint32_t>(PCRE2_INFO_FIRSTCODETYPE) == 2; }

		/**
		 * @brief Returns the code units below 256 which can start a match (PCRE2_INFO_FIRSTBITMAP).
		 * @return bit i is set when code unit i can start a match (std::nullopt when there is no such table)
		 */
		[[nodiscard]] std::optional<std::bitset<256>> get_first_code_units_table() const noexcept {
			const auto* const table = _info<const uint8_t*>(PCRE2_INFO_FIRSTBITMAP, nullptr);
				if (table == nullptr) { return std::nullopt; }
			std::bitset<256> bits;
				for (size_t i = 0; i != bits.size(); ++i) {
					bits[i] = ((static_cast<unsigned>(table[i / 8]) >> (i % 8)) & 1u) != 0;
				}
			return bits;
		}

		/// @brief Returns the last code unit which every match has (std::nullopt when there is none, PCRE2_INFO_LASTCODEUNIT).
		[[nodiscard]] std::optional<uint32_t> get_last_code_unit() const noexcept {
				if (_info<uint32_t>(PCRE2_INFO_LASTCODETYPE) != 1) { return std::nullopt; }
			return _info<uint32_t>(PCRE2_INFO_LASTCODEUNIT);
		}

		/// @brief Returns the size of a backtracking frame of the interpreter in bytes (PCRE2_INFO_FRAMESIZE).
		[[nodiscard]] size_t get_frame_size() const noexcept { return _info<size_t>(PCRE2_INFO_FRAMESIZE); }

		/// @brief Returns true when the pattern contains \\C (PCRE2_INFO_HASBACKSLASHC).
		[[nodiscard]] bool has_backslash_c() const noexcept { return _info<uint32_t>(PCRE2_INFO_HASBACKSLASHC) != 0; }

		/// @brief Returns true when the pattern contains a literal CR or LF (PCRE2_INFO_HASCRORLF).
		[[nodiscard]] bool has_cr_or_lf() const noexcept { return _info<uint32_t>(PCRE2_INFO_HASCRORLF) != 0; }

		/// @brief Returns true when the pattern sets (?J) or (?-J) (PCRE2_INFO_JCHANGED).
		[[nodiscard]] bool has_dup_names_changed() const noexcept { return _info<uint32_t>(PCRE2_INFO_JCHANGED) != 0; }

		/// @brief Returns the size of the JIT code in bytes (0 without JIT, PCRE2_INFO_JITSIZE).
		[[nodiscard]] size_t get_jit_size() const noexcept { return _info<size_t>(PCRE2_INFO_JITSIZE); }

		/// @brief Returns true when the pattern can match an empty string (PCRE2_INFO_MATCHEMPTY).
		[[nodiscard]] bool can_match_empty() const noexcept { return _info<uint32_t>(PCRE2_INFO_MATCHEMPTY) != 0; }

		/// @brief Returns the length of the longest lookbehind in characters (PCRE2_INFO_MAXLOOKBEHIND).
		[[nodiscard]] uint32_t get_max_lookbehind() const noexcept { return _info<uint32_t>(PCRE2_INFO_MAXLOOKBEHIND); }

		/// @brief Returns the lower bound of the length of a match in characters (PCRE2_INFO_MINLENGTH).
		[[nodiscard]] uint32_t get_min_length() const noexcept { return _info<uint32_t>(PCRE2_INFO_MINLENGTH); }

		/// @brief Returns the size of the compiled pattern in bytes (PCRE2_INFO_SIZE).
		[[nodiscard]] size_t get_size() const noexcept { return _info<size_t>(PCRE2_INFO_SIZE); }

		/**
		 * @brief Returns the named groups (PCRE2_INFO_NAMETABLE): names with the indexes of their groups (0 is the first
		 * group), sorted by name (a name has more groups with compile_options_bits::DupNames).
		 */
		[[nodiscard]] std::vector<std::pair<string_type, size_t>> get_named_sub_expressions() const {
			std::vector<std::pair<string_type, size_t>> names;
				if (!is_valid()) { return names; }
			const auto& indexes = _pattern->get_named_sub_indexes();
			names.reserve(indexes.size());
				for (const auto& [name, range] : _pattern->get_named_sub_values()) {
						for (size_t i = 0; i != range.second; ++i) {
							names.emplace_back(string_type(name), indexes[range.first + i]);
						}
				}
			std::sort(names.begin(), names.end());
			return names;
		}

		/// @brief Returns the size of the heap memory used by the last match of this regex in bytes.
		[[nodiscard]] size_t get_heap_frames_size() const noexcept {
			return _match_data != nullptr ? _pcre2_data_t::get_match_data_heapframes_size(_match_data.get()) : 0;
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
			// the copy uses the allocator and the character tables of the pattern
			auto pattern = std::make_shared<_pattern_data_t>(_pcre2_data_t::code_copy(_pattern->get_code()),
			  _pattern->get_general_context(), _pattern->get_character_tables());
				if (!pattern->is_valid() || pattern->jit_compile(opts.value()) != 0) { return false; }
			_pattern = std::move(pattern);
			return true;
		}

		/// @brief Returns true when the pattern was compiled with JIT (for full matching).
		[[nodiscard]] bool is_jit_compiled() const noexcept { return is_valid() && _pattern->get_jit_options() != 0; }

		/// @brief Returns the match modes compiled with JIT (jit_options_bits::None without JIT).
		[[nodiscard]] jit_options get_jit_options() const noexcept {
			return jit_options(static_cast<jit_options_bits>(is_valid() ? _pattern->get_jit_options() : 0u));
		}

#pragma endregion

#pragma region MATCH_CONTEXT

		/**
		 * @brief Sets the settings of every match, DFA match and substitution of this regex (copied, shared with the
		 * copies of the regex).
		 * @param context settings of matching
		 */
		void set_match_context(const match_context_type& context) {
			_context =
			  std::make_unique<_context_data_t>(std::make_shared<const match_context_type>(context), _general(_pattern.get()));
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

			_offsets_ptr offsets = _take_offsets(result, text, offset);
			_append_match(*offsets);
			result = match_result_type(std::move(offsets), 0);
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
				if (result.get_error_code() == match_error_codes::NoMatch) {
					result = match_result_type(_take_offsets(result, text, offset), match_result_type::NoIndex);
				}
			return false;
		}

		/**
		 * @brief Finds all matches (like the /g modifier of Perl) and appends their results.
		 * @details The search continues like in pcre2_substitute (pcre2_next_match): after an empty match the next match
		 * cannot be empty at the same offset. Every result has the search offset passed to this function. The search stops at the first error. The offsets of all matches are kept in one
		 * block shared by the results, so a result costs only a std::shared_ptr. The UTF of the text is checked only by the
		 * first match.
		 * @param text searched text (it has to outlive the results)
		 * @param results vector to which the results are appended
		 * @param offset offset where the search starts
		 * @param opts match options
		 * @return true when at least one match was found
		 */
		bool match_all(const string_view_type text, std::vector<match_result_type>& results, const size_t offset = 0,
		  const match_options opts = match_options_bits::None) const {
				if (!is_valid()) { return false; }
			auto offsets = std::make_shared<_offsets_type>();
			offsets->reset(_pattern, _pcre2_data_t::get_ovector_count(_match_data.get()), text, offset);
			auto on_match = [&](const size_t* /*ovector*/) -> bool {
				_append_match(*offsets);
				return true;
			};
			_match_loop(text, offset, opts.value(), on_match);

			const size_t count = offsets->size();
			results.reserve(results.size() + count);
				for (size_t i = 0; i != count; ++i) { results.push_back(match_result_type(offsets, i)); }
			return count != 0;
		}

		/// @brief Deleted: the result would refer to a destroyed temporary string (match returns views of the text).
		template<class String, std::enable_if_t<std::is_same_v<std::remove_cv_t<String>, string_type>, int> = 0>
		bool match(String&& text, match_result_type& result, size_t offset = 0,
		  match_options opts = match_options_bits::None) const = delete;

		/// @brief Deleted: the result would refer to a destroyed temporary string (match_at returns views of the text).
		template<class String, std::enable_if_t<std::is_same_v<std::remove_cv_t<String>, string_type>, int> = 0>
		bool match_at(String&& text, match_result_type& result, size_t offset = 0,
		  match_options opts = match_options_bits::None) const = delete;

		/// @brief Deleted: the results would refer to a destroyed temporary string (match_all returns views of the text).
		template<class String, std::enable_if_t<std::is_same_v<std::remove_cv_t<String>, string_type>, int> = 0>
		bool match_all(String&& text, std::vector<match_result_type>& results, size_t offset = 0,
		  match_options opts = match_options_bits::None) const = delete;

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
							dfa.match_data.reset(_pcre2_data_t::match_data_create(dfa.pairs, _general(_pattern.get())));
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
			const string_view_type value = text.substr(offsets[0], sizes[0]);
			result						 = dfa_match_result_type(offset, offsets[0] - offset, value, std::move(sizes));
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

		/// @brief Deleted: the result would refer to a destroyed temporary string (dfa_match returns views of the text).
		template<class String, std::enable_if_t<std::is_same_v<std::remove_cv_t<String>, string_type>, int> = 0>
		bool dfa_match(String&& text, dfa_match_result_type& result, size_t offset = 0,
		  dfa_match_options opts = dfa_match_options_bits::None) const = delete;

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
			return _serialize(codes, _general(_pattern.get()));
		}

		/**
		 * @brief Serializes compiled patterns together (they share one copy of the character tables, so they have to use
		 * the same tables, otherwise match_error_codes::MixedTables is reported).
		 * @param regexes regexes to serialize
		 * @param context allocator of the temporary memory of the serialization
		 * @return serialized patterns (empty for an empty vector, empty and assert when a regex is invalid)
		 * @throws basic_regex_exception when a regex is invalid (PCRE2CPP_CHANGE_ASSERTS_TO_EXCEPTIONS)
		 */
		[[nodiscard]] static std::vector<uint8_t> serialize(const std::vector<basic_regex>& regexes,
		  const general_context& context = general_context()) {
			std::vector<const _code_type*> codes;
			codes.reserve(regexes.size());
				for (const basic_regex& expression : regexes) {
						if (!expression.is_valid()) {
							_report_misuse("Cannot serialize an invalid regex", 0);
							return {};
						}
					codes.push_back(expression._pattern->get_code());
				}
			return _serialize(codes, context.template get_native<Utf>());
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
		 * @param context allocator of the patterns (and of the memory of the regexes)
		 * @return regexes in the order of serialization (empty and assert for invalid data)
		 * @throws basic_regex_exception for invalid data (PCRE2CPP_CHANGE_ASSERTS_TO_EXCEPTIONS)
		 */
		[[nodiscard]] static std::vector<basic_regex> deserialize(const std::vector<uint8_t>& bytes,
		  const general_context& context = general_context()) {
			const int32_t count = get_serialized_patterns_count(bytes);
				if (count <= 0) {
					_report_misuse("Failed to deserialize patterns", count < 0 ? count : PCRE2_ERROR_BADSERIALIZEDDATA);
					return {};
				}

			std::vector<_code_type*> codes(static_cast<size_t>(count), nullptr);
			const int32_t decoded =
			  _pcre2_data_t::serialize_decode(codes.data(), count, bytes.data(), context.template get_native<Utf>());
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
					// the decoded patterns own their character tables
					auto pattern = std::make_shared<const _pattern_data_t>(code.get(), context, character_tables());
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

	/**
	 * @brief Frees the unused memory of JIT (the executable memory of patterns which were freed is kept for new patterns).
	 * @param context allocator of the memory of JIT (the default: the allocator of PCRE2)
	 */
	inline void jit_free_unused_memory(const general_context& context = general_context()) noexcept {
		utils::pcre2_data<DefaultUtfType>::jit_free_unused_memory(context.get_native<DefaultUtfType>());
	}
} // namespace pcre2cpp

/// @}
#endif // _PCRE2CPP_REGEX_HPP_
