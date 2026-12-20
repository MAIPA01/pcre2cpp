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
#ifndef _PCRE2CPP_GENERAL_CONTEXT_HPP_
#define _PCRE2CPP_GENERAL_CONTEXT_HPP_

#include <pcre2cpp/config.hpp>

#include <pcre2cpp/types.hpp>
#include <pcre2cpp/utils/pcre2_data.hpp>

#include <cstddef>
#include <functional>
#include <memory>
#include <new>
#include <utility>

/**
 * @defgroup pcre2cpp_memory memory
 * @ingroup pcre2cpp
 * @brief Memory management of PCRE2: allocators (general context) and character tables.
 */

/**
 * @defgroup pcre2cpp_memory_general_context general_context
 * @ingroup pcre2cpp_memory
 * @brief Custom memory allocation of PCRE2 (PCRE2 general context) (<pcre2cpp/memory/general_context.hpp>).
 * @{
 */
namespace pcre2cpp {
	/**
	 * @brief Memory allocator of PCRE2 (PCRE2 general context): every memory block of PCRE2 used by a regex is allocated
	 * by its functions.
	 * @details Set with compile_context::set_general_context: the compiled pattern, the match data, the match context,
	 * the JIT stack and the DFA data of the regex use it. Also used by character_tables, convert_context and
	 * basic_regex::serialize / deserialize. The copies share the allocator, which stays alive while anything allocated by
	 * it exists (it is copied into the compiled patterns). The executable memory of JIT is allocated by JIT itself.
	 * A default constructed context uses the allocator of PCRE2 (malloc and free). The functions can be called by
	 * several threads at the same time when the regexes are used by several threads.
	 */
	class general_context {
	public:
		/// @brief Allocates a memory block, returns nullptr when it cannot (an exception is treated as nullptr).
		using allocate_function	  = std::function<void*(size_t size)>;
		/// @brief Frees a memory block allocated by the allocate function.
		using deallocate_function = std::function<void(void* pointer)>;

	private:
		/// @brief Functions and the native contexts of every code unit width.
		struct _data {
			/// @brief Allocate function.
			allocate_function allocate;
			/// @brief Deallocate function.
			deallocate_function deallocate;
#if _PCRE2CPP_HAS_UTF8
			/// @brief Native context of the 8-bit library.
			typename utils::pcre2_data<utf_type::Utf8>::general_ctx_type* context8 = nullptr;
#endif
#if _PCRE2CPP_HAS_UTF16
			/// @brief Native context of the 16-bit library.
			typename utils::pcre2_data<utf_type::Utf16>::general_ctx_type* context16 = nullptr;
#endif
#if _PCRE2CPP_HAS_UTF32
			/// @brief Native context of the 32-bit library.
			typename utils::pcre2_data<utf_type::Utf32>::general_ctx_type* context32 = nullptr;
#endif

			_data(allocate_function allocate_func, deallocate_function deallocate_func) noexcept
				: allocate(std::move(allocate_func)), deallocate(std::move(deallocate_func)) {}

			_data(const _data&)			   = delete;
			_data(_data&&)				   = delete;
			_data& operator=(const _data&) = delete;
			_data& operator=(_data&&)	   = delete;

			~_data() noexcept {
#if _PCRE2CPP_HAS_UTF8
				utils::pcre2_data<utf_type::Utf8>::general_context_free(context8);
#endif
#if _PCRE2CPP_HAS_UTF16
				utils::pcre2_data<utf_type::Utf16>::general_context_free(context16);
#endif
#if _PCRE2CPP_HAS_UTF32
				utils::pcre2_data<utf_type::Utf32>::general_context_free(context32);
#endif
			}
		};

		/// @brief Functions and native contexts (nullptr: the allocator of PCRE2).
		std::shared_ptr<_data> _data_ptr;

		/// @brief Allocation function of PCRE2.
		static void* _allocate(const size_t size, void* const data) noexcept {
			auto* const context = static_cast<_data*>(data);
#if _PCRE2CPP_HAS_TRY_CATCH
				try {
					return context->allocate(size);
				}
				catch (...) {
					return nullptr;
				}
#else
			return context->allocate(size);
#endif
		}

		/// @brief Free function of PCRE2.
		static void _deallocate(void* const pointer, void* const data) noexcept {
				if (pointer == nullptr) { return; }
			auto* const context = static_cast<_data*>(data);
#if _PCRE2CPP_HAS_TRY_CATCH
				// NOLINTBEGIN(bugprone-empty-catch): a free function of PCRE2 cannot report errors
				try {
					context->deallocate(pointer);
				}
				catch (...) {
				}
				// NOLINTEND(bugprone-empty-catch)
#else
			context->deallocate(pointer);
#endif
		}

	public:
		/// @brief The allocator of PCRE2 (malloc and free).
		general_context() noexcept = default;

		/**
		 * @brief Allocator with custom functions.
		 * @param allocate allocate function (it should return memory aligned like malloc)
		 * @param deallocate deallocate function
		 * @throws std::bad_alloc when the functions cannot allocate the contexts of PCRE2
		 */
		general_context(allocate_function allocate, deallocate_function deallocate)
			: _data_ptr(std::make_shared<_data>(std::move(allocate), std::move(deallocate))) {
#if _PCRE2CPP_HAS_UTF8
			_data_ptr->context8 =
			  utils::pcre2_data<utf_type::Utf8>::general_context_create(&_allocate, &_deallocate, _data_ptr.get());
#endif
#if _PCRE2CPP_HAS_UTF16
			_data_ptr->context16 =
			  utils::pcre2_data<utf_type::Utf16>::general_context_create(&_allocate, &_deallocate, _data_ptr.get());
#endif
#if _PCRE2CPP_HAS_UTF32
			_data_ptr->context32 =
			  utils::pcre2_data<utf_type::Utf32>::general_context_create(&_allocate, &_deallocate, _data_ptr.get());
#endif
			// the native contexts are allocated by the functions too: without them the allocator of PCRE2 would be used
#if _PCRE2CPP_HAS_UTF8
				if (_data_ptr->context8 == nullptr) { throw std::bad_alloc(); }
#endif
#if _PCRE2CPP_HAS_UTF16
				if (_data_ptr->context16 == nullptr) { throw std::bad_alloc(); }
#endif
#if _PCRE2CPP_HAS_UTF32
				if (_data_ptr->context32 == nullptr) { throw std::bad_alloc(); }
#endif
		}

		/// @brief Returns true when the allocator of PCRE2 is used (no custom functions).
		[[nodiscard]] bool is_default() const noexcept { return _data_ptr == nullptr; }

		/// @brief Returns true when both contexts use the same allocator (copies of one context).
		[[nodiscard]] bool operator==(const general_context& other) const noexcept { return _data_ptr == other._data_ptr; }

		/// @brief Returns true when the contexts use different allocators.
		[[nodiscard]] bool operator!=(const general_context& other) const noexcept { return _data_ptr != other._data_ptr; }

		/**
		 * @brief Returns the native PCRE2 general context of the UTF type.
		 * @tparam Utf UTF type (code unit width)
		 * @return native context (nullptr for the allocator of PCRE2)
		 */
		template<utf_type Utf>
		[[nodiscard]] typename utils::pcre2_data<Utf>::general_ctx_type* get_native() const noexcept {
				if (_data_ptr == nullptr) { return nullptr; }
#if _PCRE2CPP_HAS_UTF8
				if constexpr (Utf == utf_type::Utf8) { return _data_ptr->context8; }
#endif
#if _PCRE2CPP_HAS_UTF16
				if constexpr (Utf == utf_type::Utf16) { return _data_ptr->context16; }
#endif
#if _PCRE2CPP_HAS_UTF32
				if constexpr (Utf == utf_type::Utf32) { return _data_ptr->context32; }
#endif
		}
	};
} // namespace pcre2cpp

/// @}
#endif // _PCRE2CPP_GENERAL_CONTEXT_HPP_
