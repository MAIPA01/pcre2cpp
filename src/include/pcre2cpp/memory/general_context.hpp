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
#include <pcre2cpp/utils/callbacks.hpp>
#include <pcre2cpp/utils/pcre2_data.hpp>

#include <array>
#include <cstddef>
#include <cstdlib>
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
	 * regexes are used by several threads. An exception thrown by the allocate function is rethrown by the function of
	 * pcre2cpp after PCRE2 returns; the deallocate function cannot throw (like the one of a standard allocator).
	 */
	class general_context {
		/// @brief Size of the header of a block (the size of the block: PCRE2 frees a block without its size).
		static constexpr size_t _header_size = sizeof(std::max_align_t);

		/// @brief Index of the native context of the UTF type (8, 16 and 32 bits: 0, 1 and 2).
		template<utf_type Utf>
		[[nodiscard]] static constexpr size_t _native_index() noexcept {
			return static_cast<size_t>(Utf) / 16;
		}

		/// @brief Returns the native context of the UTF type.
		template<utf_type Utf>
		[[nodiscard]] static typename utils::pcre2_data<Utf>::general_ctx_type* _native(
		  const std::array<void*, 3>& contexts
		) noexcept {
			return static_cast<typename utils::pcre2_data<Utf>::general_ctx_type*>(contexts[_native_index<Utf>()]);
		}

		/// @brief Allocator and the native contexts of every code unit width.
		struct _data {
			/// @brief Allocator.
			pcre2cpp::allocator allocator;
			/// @brief Native contexts of the code unit widths (8, 16 and 32 bits, nullptr for a disabled width).
			std::array<void*, 3> contexts {};

			/// @brief Data of an allocator (the native contexts are created by general_context).
			explicit _data(const pcre2cpp::allocator& alloc) noexcept : allocator(alloc) {}

			_data(const _data&)			   = delete;
			_data(_data&&)				   = delete;
			_data& operator=(const _data&) = delete;
			_data& operator=(_data&&)	   = delete;

			~_data() noexcept {
				utils::for_each_utf([this](const auto utf) noexcept -> void {
					utils::pcre2_data<decltype(utf)::value>::general_context_free(
					  general_context::_native<decltype(utf)::value>(contexts)
					);
				});
			}
		};

		/// @brief Allocator and native contexts (nullptr: the allocator of PCRE2).
		std::shared_ptr<_data> _data_ptr;

		/// @brief Allocation function of PCRE2: a block with its size in the header (an exception is kept, nullptr stops PCRE2).
		static void* _allocate(const size_t size, void* const data) noexcept {
				if (size > std::numeric_limits<size_t>::max() - _header_size) { return nullptr; }
			const size_t total = size + _header_size;
			void* const block =
			  utils::run_callback([&]() -> void* { return static_cast<_data*>(data)->allocator.allocate(total); },
				static_cast<void*>(nullptr));
				if (block == nullptr) { return nullptr; }
			std::memcpy(block, &total, sizeof(total));
			return static_cast<std::byte*>(block) + _header_size;
		}

		/// @brief Free function of PCRE2 (the size is read from the header of the block).
		static void _deallocate(void* const pointer, void* const data) noexcept {
				if (pointer == nullptr) { return; }
			std::byte* const block = static_cast<std::byte*>(pointer) - _header_size;
			size_t total		   = 0;
			std::memcpy(&total, block, sizeof(total));
			static_cast<_data*>(data)->allocator.deallocate(block, total);
		}

		/// @brief Creates the native context of a code unit width with the allocator. A constructor cannot return an error, so
		/// an allocator which returns nullptr is std::bad_alloc (std::abort without exceptions) like in operator new.
		template<utf_type Utf>
		[[nodiscard]] auto* _create_native() const {
			auto* const context = utils::pcre2_data<Utf>::general_context_create(&_allocate, &_deallocate, _data_ptr.get());
			utils::rethrow_pending_exception();
				if (context == nullptr) {
#ifdef __cpp_exceptions
					throw std::bad_alloc();
#else
					std::abort();
#endif
				}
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
		 * @throws any exception thrown by the allocator (also by every function which allocates with it)
		 */
		explicit general_context(const pcre2cpp::allocator& alloc) : _data_ptr(std::make_shared<_data>(alloc)) {
			// the native contexts are allocated by the allocator too: without them the allocator of PCRE2 would be used
			utils::for_each_utf([this](const auto utf) -> void {
				_data_ptr->contexts[_native_index<decltype(utf)::value>()] = _create_native<decltype(utf)::value>();
			});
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
			return _data_ptr != nullptr ? _native<Utf>(_data_ptr->contexts) : nullptr;
		}
	};
} // namespace pcre2cpp

/// @}
#endif // _PCRE2CPP_GENERAL_CONTEXT_HPP_
