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
#include <pcre2cpp/memory/allocator.hpp>
#include <pcre2cpp/types.hpp>
#include <pcre2cpp/utils/pcre2_data.hpp>

#include <cstddef>
#include <cstring>
#include <limits>
#include <memory>
#include <new>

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
	 * by its allocator.
	 * @details Set with compile_context::set_general_context: the compiled pattern, the match context, the JIT stack and
	 * the match data of its searches use it (with it every search allocates its match data, the allocator of PCRE2 uses
	 * the match data of the thread). Also used by character_tables, convert_context and basic_regex::serialize /
	 * deserialize. The copies share the native contexts, which stay alive while anything allocated by them exists (the
	 * context is copied into the compiled patterns); the allocator itself (e.g. the referenced standard allocator) has
	 * to outlive them. The executable memory of JIT is allocated by JIT itself. A default constructed context uses the
	 * allocator of PCRE2 (malloc and free). The functions can be called by several threads at the same time when the
	 * regexes are used by several threads.
	 */
	class general_context {
		/// @brief Size of the header of a block (the size of the block: PCRE2 frees a block without its size).
		static constexpr size_t HeaderSize = sizeof(std::max_align_t);

		/// @brief Allocator and the native contexts of every code unit width.
		struct _data {
			/// @brief Allocator.
			pcre2cpp::allocator allocator;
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

			/// @brief Data of an allocator (the native contexts are created by general_context).
			explicit _data(const pcre2cpp::allocator& alloc) noexcept : allocator(alloc) {}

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

		/// @brief Allocator and native contexts (nullptr: the allocator of PCRE2).
		std::shared_ptr<_data> _data_ptr;

		/// @brief Allocation function of PCRE2: a block with its size in the header (an exception is nullptr).
		static void* _allocate(const size_t size, void* const data) noexcept {
				if (size > std::numeric_limits<size_t>::max() - HeaderSize) { return nullptr; }
			const size_t total = size + HeaderSize;
			void* block		   = nullptr;
#if _PCRE2CPP_HAS_TRY_CATCH
				try {
					block = static_cast<_data*>(data)->allocator.allocate(total);
				}
				catch (...) {
					return nullptr;
				}
#else
			block = static_cast<_data*>(data)->allocator.allocate(total);
#endif
				if (block == nullptr) { return nullptr; }
			std::memcpy(block, &total, sizeof(total));
			return static_cast<std::byte*>(block) + HeaderSize;
		}

		/// @brief Free function of PCRE2 (the size is read from the header of the block).
		static void _deallocate(void* const pointer, void* const data) noexcept {
				if (pointer == nullptr) { return; }
			std::byte* const block = static_cast<std::byte*>(pointer) - HeaderSize;
			size_t total		   = 0;
			std::memcpy(&total, block, sizeof(total));
#if _PCRE2CPP_HAS_TRY_CATCH
				// NOLINTBEGIN(bugprone-empty-catch): a free function of PCRE2 cannot report errors
				try {
					static_cast<_data*>(data)->allocator.deallocate(block, total);
				}
				catch (...) {
				}
				// NOLINTEND(bugprone-empty-catch)
#else
			static_cast<_data*>(data)->allocator.deallocate(block, total);
#endif
		}

		/// @brief Creates the native context of a code unit width with the allocator (throws std::bad_alloc).
		template<utf_type Utf>
		[[nodiscard]] auto* _create_native() const {
			auto* const context = utils::pcre2_data<Utf>::general_context_create(&_allocate, &_deallocate, _data_ptr.get());
				if (context == nullptr) { throw std::bad_alloc(); }
			return context;
		}

	public:
		/// @brief The allocator of PCRE2 (malloc and free).
		general_context() noexcept = default;

		/**
		 * @brief Context of an allocator (e.g. general_context(pcre2cpp::allocator(my_pool)) or
		 * general_context(pcre2cpp::allocator::of<std::allocator<char>>())).
		 * @param alloc allocator functions
		 * @throws std::bad_alloc when the allocator cannot allocate the contexts of PCRE2
		 */
		explicit general_context(const pcre2cpp::allocator& alloc) : _data_ptr(std::make_shared<_data>(alloc)) {
			// the native contexts are allocated by the allocator too: without them the allocator of PCRE2 would be used
#if _PCRE2CPP_HAS_UTF8
			_data_ptr->context8 = _create_native<utf_type::Utf8>();
#endif
#if _PCRE2CPP_HAS_UTF16
			_data_ptr->context16 = _create_native<utf_type::Utf16>();
#endif
#if _PCRE2CPP_HAS_UTF32
			_data_ptr->context32 = _create_native<utf_type::Utf32>();
#endif
		}

		/// @brief Returns the allocator (nullptr for the allocator of PCRE2).
		[[nodiscard]] const pcre2cpp::allocator* get_allocator() const noexcept {
			return _data_ptr != nullptr ? &_data_ptr->allocator : nullptr;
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
