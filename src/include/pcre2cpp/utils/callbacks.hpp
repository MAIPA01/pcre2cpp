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
#ifndef _PCRE2CPP_CALLBACKS_HPP_
#define _PCRE2CPP_CALLBACKS_HPP_

#include <pcre2cpp/config.hpp>

#include <exception>
#include <utility>

/**
 * @defgroup pcre2cpp_utils_callbacks callbacks
 * @ingroup pcre2cpp_utils
 * @brief Exceptions of functions called by PCRE2 (<pcre2cpp/utils/callbacks.hpp>).
 * @{
 */
namespace pcre2cpp::utils {
	/**
	 * @brief Exception of a function called by PCRE2 in this thread: a callout, a recursion guard or an allocator (an
	 * exception cannot pass through the C code of PCRE2).
	 * @details A template only for the modules of MSVC 14.52: a thread_local object of an inline function which is not a
	 * template breaks linking of a program which imports the module (LNK2019 __tlregdtor).
	 */
	template<class = void>
	[[nodiscard]] std::exception_ptr& pending_exception() noexcept {
		thread_local std::exception_ptr exception;
		return exception;
	}

	/**
	 * @brief Runs a function called by PCRE2, an exception is kept for rethrow_pending_exception().
	 * @param func function
	 * @param error_value value returned to PCRE2 for an exception, it has to stop the call of PCRE2
	 */
	template<class Func, class Result>
	[[nodiscard]] Result run_callback(const Func& func, const Result error_value) noexcept {
		_PCRE2CPP_TRY { return func(); }
		_PCRE2CPP_CATCH_ALL {
			pending_exception() = std::current_exception();
			return error_value;
		}
	}

	/// @brief Rethrows the exception of a function called by PCRE2 (after a call of PCRE2 which failed or can be stopped).
	inline void rethrow_pending_exception() {
			if (pending_exception() != nullptr) { std::rethrow_exception(std::exchange(pending_exception(), nullptr)); }
	}
} // namespace pcre2cpp::utils

/// @}
#endif // _PCRE2CPP_CALLBACKS_HPP_
