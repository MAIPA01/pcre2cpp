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
#include <vector>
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
		/// @brief True when the matches use the JIT stacks of the threads.
		bool _uses_jit_stacks = false;

		/// @brief JIT stacks of a thread: one for every size and depth of nested calls of PCRE2 (a callout can search with
		/// the same context, and a JIT stack cannot be used by two matches at the same time).
		struct _thread_jit_stacks {
			/// @brief JIT stack of sizes and a depth.
			struct entry {
				/// @brief Start size.
				size_t start_size = 0;
				/// @brief Maximum size.
				size_t max_size	  = 0;
				/// @brief Depth of the calls.
				size_t depth	  = 0;
				/// @brief JIT stack.
				std::unique_ptr<_jit_stack_type, _jit_stack_deleter> stack;
			};

			/// @brief JIT stacks of the thread.
			std::vector<entry> stacks;
			/// @brief Number of the running calls of PCRE2 with a match context in the thread.
			size_t depth		 = 0;
			/// @brief The stacks are freed when the last call ends (release_thread_jit_stacks during a call).
			bool release_pending = false;
		};

		/// @brief Returns the JIT stacks of this thread.
		[[nodiscard]] static _thread_jit_stacks& _thread_stacks() noexcept {
			thread_local _thread_jit_stacks Stacks;
			return Stacks;
		}

		/// @brief Returns the JIT stack of the current call in this thread (pcre2_jit_stack_assign), nullptr: the stack of
		/// PCRE2 (32 KiB on the machine stack) when it cannot be allocated.
		static _jit_stack_type* _jit_stack(void* const data) noexcept {
			const auto& settings	   = *static_cast<const basic_match_context_data*>(data)->_settings;
			const size_t start_size	   = settings.get_jit_stack_start_size();
			const size_t max_size	   = settings.get_jit_stack_max_size();
			_thread_jit_stacks& stacks = _thread_stacks();
				for (const auto& entry : stacks.stacks) {
						if (entry.start_size == start_size && entry.max_size == max_size && entry.depth == stacks.depth) {
							return entry.stack.get();
						}
				}
			// the allocator of PCRE2: the stacks live until the end of the thread, a custom allocator can end before it
			std::unique_ptr<_jit_stack_type, _jit_stack_deleter> stack(_pcre2_data_t::jit_stack_create(start_size, max_size,
			  nullptr));
				if (stack == nullptr) { return nullptr; }
			_jit_stack_type* const result = stack.get();
#if _PCRE2CPP_HAS_TRY_CATCH
				try {
					stacks.stacks.push_back({ start_size, max_size, stacks.depth, std::move(stack) });
				}
				catch (...) {
					return nullptr;
				}
#else
			stacks.stacks.push_back({ start_size, max_size, stacks.depth, std::move(stack) });
#endif
			return result;
		}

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
					_uses_jit_stacks = true;
					_pcre2_data_t::jit_stack_assign(context, &_jit_stack, this);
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

		/// @brief Returns true when the matches use the JIT stacks of the threads (a JIT stack was set).
		[[nodiscard]] bool has_jit_stack() const noexcept { return _uses_jit_stacks; }

		/// @brief A call of PCRE2 with the context in this thread (nested calls get other JIT stacks).
		class call_guard {
			/// @brief True when the call uses the JIT stacks.
			bool _active;

		public:
			/// @brief Starts a call (active: the context has a JIT stack).
			explicit call_guard(const bool active) noexcept : _active(active) {
					if (_active) { ++_thread_stacks().depth; }
			}

			call_guard(const call_guard&)			 = delete;
			call_guard(call_guard&&)				 = delete;
			call_guard& operator=(const call_guard&) = delete;
			call_guard& operator=(call_guard&&)		 = delete;

			/// @brief Ends the call (frees the stacks of a pending release after the last call).
			~call_guard() noexcept {
					if (!_active) { return; }
				_thread_jit_stacks& stacks = _thread_stacks();
					if (--stacks.depth == 0 && stacks.release_pending) {
						stacks.release_pending = false;
						stacks.stacks.clear();
					}
			}
		};

		/// @brief Frees the JIT stacks of this thread (after the running calls when it is called during a call).
		static void release_thread_jit_stacks() noexcept {
			_thread_jit_stacks& stacks = _thread_stacks();
				if (stacks.depth != 0) {
					stacks.release_pending = true;
					return;
				}
			stacks.stacks.clear();
		}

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
