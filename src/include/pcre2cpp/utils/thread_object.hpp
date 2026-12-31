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
#ifndef _PCRE2CPP_THREAD_OBJECT_HPP_
#define _PCRE2CPP_THREAD_OBJECT_HPP_

#include <pcre2cpp/config.hpp>

/**
 * @defgroup pcre2cpp_utils_thread_object thread_object
 * @ingroup pcre2cpp_utils
 * @brief Objects of threads (<pcre2cpp/utils/thread_object.hpp>).
 * @{
 */
namespace pcre2cpp::utils {
#ifndef _WIN32
	/// @cond
	// a member of a class: GCC does not call the destructor of a thread_local variable template
	template<class T>
	struct thread_object_storage {
		static inline thread_local T value {};
	};

	/// @endcond
#endif

	/**
	 * @brief Returns the object of type T of this thread, it is destroyed at the end of the thread.
	 * @details GCC cannot import a module with a thread_local object of a function when the program includes <cxxabi.h>
	 * (conflicting noexcept of __cxa_thread_atexit), so it is a static member of a class. On Windows it is an object of
	 * the function: MinGW cannot link the other one and MSVC creates it in every thread of the program.
	 * @tparam T type of the object (one object of a type in a thread)
	 */
	template<class T>
	[[nodiscard]] T& thread_object() noexcept {
#ifdef _WIN32
		thread_local T object {};
		return object;
#else
		return thread_object_storage<T>::value;
#endif
	}
} // namespace pcre2cpp::utils

/// @}
#endif // _PCRE2CPP_THREAD_OBJECT_HPP_
