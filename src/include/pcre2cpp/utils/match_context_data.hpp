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
#ifndef _PCRE2CPP_MATCH_CONTEXT_DATA_HPP_
#define _PCRE2CPP_MATCH_CONTEXT_DATA_HPP_

#include <pcre2cpp/config.hpp>

#include <pcre2cpp/match/callout.hpp>
#include <pcre2cpp/match/match_context.hpp>
#include <pcre2cpp/substitute/substitute_options.hpp>
#include <pcre2cpp/types.hpp>
#include <pcre2cpp/utils/pcre2_data.hpp>

#include <pcre2.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <utility>
#if _PCRE2CPP_HAS_TRY_CATCH
#include <exception>
#endif

/**
 * @defgroup pcre2cpp_utils_match_context_data match_context_data
 * @ingroup pcre2cpp_utils
 * @brief PCRE2 match context of one regex object created from basic_match_context (<pcre2cpp/utils/match_context_data.hpp>).
 * @{
 */
namespace pcre2cpp::utils {
	/**
	 * @brief PCRE2 match context and JIT stack of one regex object, the callouts call the functions of the settings.
	 * @details The object is the data of the callouts, so it is not copyable nor movable (a regex keeps it in a
	 * std::unique_ptr). An exception thrown by a callout function is kept and rethrown by rethrow_exception().
	 * @tparam Utf UTF type
	 */
	template<utf_type Utf>
	class basic_match_context_data {
	public:
		/// @brief Settings of matching.
		using settings_type = basic_match_context<Utf>;

	private:
		using _pcre2_data_t		= pcre2_data<Utf>;
		using _match_ctx_type	= typename _pcre2_data_t::match_ctx_type;
		using _jit_stack_type	= typename _pcre2_data_t::jit_stack_type;
		using _sptr_type		= typename _pcre2_data_t::sptr_type;
		using _uchar_type		= typename _pcre2_data_t::uchar_type;
		using _char_type		= typename _pcre2_data_t::string_char_type;
		using _string_view_type = typename _pcre2_data_t::string_view_type;

		/// @brief Deleter of the match context.
		struct _context_deleter {
			/// @brief Frees the match context.
			void operator()(_match_ctx_type* const context) const noexcept { _pcre2_data_t::match_context_free(context); }
		};

		/// @brief Deleter of the JIT stack.
		struct _jit_stack_deleter {
			/// @brief Frees the JIT stack.
			void operator()(_jit_stack_type* const stack) const noexcept { _pcre2_data_t::jit_stack_free(stack); }
		};

		/// @brief Settings (shared with the copies of the regex).
		std::shared_ptr<const settings_type> _settings;
		/// @brief PCRE2 match context (nullptr when it could not be allocated).
		std::unique_ptr<_match_ctx_type, _context_deleter> _context;
		/// @brief JIT stack (nullptr: the default stack of PCRE2).
		std::unique_ptr<_jit_stack_type, _jit_stack_deleter> _jit_stack;

		/// @brief State of the current call of PCRE2 in a thread (a regex can be used by many threads at the same time).
		struct _call_state {
			/// @brief Length of the text of the current substitution (the callout block has only a pointer to it).
			size_t subject_length = 0;
#if _PCRE2CPP_HAS_TRY_CATCH
			/// @brief Exception thrown by a callout function.
			std::exception_ptr exception;
#endif
		};

		/// @brief Returns the state of the current call in this thread.
		[[nodiscard]] static _call_state& _thread_state() noexcept {
			thread_local _call_state State;
			return State;
		}

		/// @brief Runs a callout function, an exception is kept and error_value is returned.
		template<class Result, class Func>
		[[nodiscard]] static Result _call(const Func& func, const Result error_value) noexcept {
#if _PCRE2CPP_HAS_TRY_CATCH
				try {
					return func();
				}
				catch (...) {
					_thread_state().exception = std::current_exception();
					return error_value;
				}
#else
			static_cast<void>(error_value);
			return func();
#endif
		}

		/// @brief Callout of a match (pcre2_set_callout).
		static int _callout(typename _pcre2_data_t::callout_block_type* const block, void* const data) noexcept {
			auto* const self = static_cast<basic_match_context_data*>(data);
			return _call([&]() -> int { return self->_settings->get_callout()(basic_callout_block<Utf>(*block)); },
			  PCRE2_ERROR_CALLOUT);
		}

		/// @brief Callout of a substitution (pcre2_set_substitute_callout), a negative value stops the substitution.
		static int _substitute_callout(typename _pcre2_data_t::substitute_callout_block_type* const block,
		  void* const data) noexcept {
			auto* const self = static_cast<basic_match_context_data*>(data);
			return _call(
			  [&]() -> int {
				  return self->_settings->get_substitute_callout()(basic_substitute_callout_block<Utf>(*block,
					_thread_state().subject_length));
			  },
			  -1
			);
		}

		/// @brief Case callout of a substitution (pcre2_set_substitute_case_callout), PCRE2_UNSET is an error.
		static size_t _substitute_case_callout(const _sptr_type input, const size_t input_length, _uchar_type* const output,
		  const size_t output_capacity, const int operation, void* const data) noexcept {
			auto* const self = static_cast<basic_match_context_data*>(data);
			return _call(
			  [&]() -> size_t {
				  // the input and the output can overlap: the transformed text is created before writing
				  const std::optional<typename settings_type::string_type> result =
					self->_settings->get_substitute_case_callout()(_string_view_type(reinterpret_cast<const _char_type*>(input),
																	 input_length),
					  static_cast<substitute_case>(operation));
					  if (!result.has_value()) { return PCRE2_UNSET; }
					  if (result->size() <= output_capacity) {
						  std::copy(result->begin(), result->end(), reinterpret_cast<_char_type*>(output));
					  }
				  return result->size();
			  },
			  PCRE2_UNSET
			);
		}

	public:
		/**
		 * @brief Creates the PCRE2 match context of the settings.
		 * @param settings settings of matching
		 * @param general allocator of the context and of the JIT stack (nullptr: the allocator of PCRE2)
		 */
		basic_match_context_data(std::shared_ptr<const settings_type> settings,
		  typename _pcre2_data_t::general_ctx_type* const general)
			: _settings(std::move(settings)), _context(_pcre2_data_t::match_context_create(general)) {
				if (_context == nullptr) { return; }
			_match_ctx_type* const context = _context.get();
				if (const auto limit = _settings->get_match_limit()) { _pcre2_data_t::set_match_limit(context, *limit); }
				if (const auto limit = _settings->get_depth_limit()) { _pcre2_data_t::set_depth_limit(context, *limit); }
				if (const auto limit = _settings->get_heap_limit()) { _pcre2_data_t::set_heap_limit(context, *limit); }
				if (const auto limit = _settings->get_offset_limit()) { _pcre2_data_t::set_offset_limit(context, *limit); }
				if (_settings->get_callout()) { _pcre2_data_t::set_callout(context, &_callout, this); }
				if (_settings->get_substitute_callout()) {
					_pcre2_data_t::set_substitute_callout(context, &_substitute_callout, this);
				}
				if (_settings->get_substitute_case_callout()) {
					_pcre2_data_t::set_substitute_case_callout(context, &_substitute_case_callout, this);
				}
				if (_settings->get_jit_stack_max_size() != 0) {
					_jit_stack.reset(_pcre2_data_t::jit_stack_create(_settings->get_jit_stack_start_size(),
					  _settings->get_jit_stack_max_size(), general));
						if (_jit_stack != nullptr) { _pcre2_data_t::jit_stack_assign(context, _jit_stack.get()); }
				}
		}

		basic_match_context_data(const basic_match_context_data&)			 = delete;
		basic_match_context_data(basic_match_context_data&&)				 = delete;
		basic_match_context_data& operator=(const basic_match_context_data&) = delete;
		basic_match_context_data& operator=(basic_match_context_data&&)		 = delete;
		~basic_match_context_data()											 = default;

		/// @brief Returns the PCRE2 match context (nullptr when it could not be allocated).
		[[nodiscard]] _match_ctx_type* get() const noexcept { return _context.get(); }

		/// @brief Returns the settings.
		[[nodiscard]] const std::shared_ptr<const settings_type>& get_settings() const noexcept { return _settings; }

		/// @brief Returns true when a JIT stack was created.
		[[nodiscard]] bool has_jit_stack() const noexcept { return _jit_stack != nullptr; }

		/**
		 * @brief Sets the length of the text of the next substitution (for the substitution callout).
		 * @param length length of the text
		 */
		static void set_subject_length(const size_t length) noexcept { _thread_state().subject_length = length; }

		/// @brief Rethrows the exception thrown by a callout function since the last call (does nothing without it).
		static void rethrow_exception() {
#if _PCRE2CPP_HAS_TRY_CATCH
			std::exception_ptr& exception = _thread_state().exception;
				if (exception != nullptr) { std::rethrow_exception(std::exchange(exception, nullptr)); }
#endif
		}
	};
} // namespace pcre2cpp::utils

/// @}
#endif // _PCRE2CPP_MATCH_CONTEXT_DATA_HPP_
