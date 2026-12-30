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
#ifndef _PCRE2CPP_ALLOCATOR_HPP_
#define _PCRE2CPP_ALLOCATOR_HPP_

#include <pcre2cpp/config.hpp>

#include <algorithm>
#include <cstddef>
#include <memory>
#include <type_traits>
#include <utility>

#if _PCRE2CPP_HAS_CXX20
#include <concepts>
#endif

/**
 * @defgroup pcre2cpp_memory_allocator allocator
 * @ingroup pcre2cpp_memory
 * @brief Allocator functions: raw functions or an adapter of a standard allocator (<pcre2cpp/memory/allocator.hpp>).
 * @{
 */

namespace pcre2cpp {
	namespace utils {
		/// @brief True for an allocator with std::allocator_traits (value_type and allocate).
		template<class Allocator, class = void>
		struct is_standard_allocator : std::false_type {};

		/// @brief True for an allocator with std::allocator_traits (value_type and allocate).
		template<class Allocator>
		struct is_standard_allocator<Allocator,
		  std::void_t<typename Allocator::value_type,
			decltype(std::allocator_traits<Allocator>::allocate(std::declval<Allocator&>(), size_t()))>> : std::true_type {};

		/// @brief True for an allocator with std::allocator_traits (value_type and allocate). Only a class is checked: the
		/// traits of a reference are an error in MSVC, not a substitution failure.
		template<class Allocator>
		inline constexpr bool is_standard_allocator_v =
		  std::conjunction_v<std::is_class<Allocator>, is_standard_allocator<Allocator>>;

		/// @brief True for a standard allocator without state (every default constructed object is equal).
		template<class Allocator>
		inline constexpr bool is_stateless_allocator_v =
		  is_standard_allocator_v<Allocator> && std::is_empty_v<Allocator> && std::is_default_constructible_v<Allocator>;

		/**
		 * @brief Allocator functions of a standard allocator: blocks of std::max_align_t, so the memory is aligned like
		 * malloc.
		 * @tparam Allocator standard allocator (rebound to std::max_align_t)
		 */
		template<class Allocator>
		struct allocator_functions {
			/// @brief Traits of the allocator of blocks.
			using block_traits = typename std::allocator_traits<Allocator>::template rebind_traits<std::max_align_t>;

			/// @brief Returns the allocator of blocks (user_data points to the allocator, nullptr when it is stateless).
			[[nodiscard]] static typename block_traits::allocator_type get(void* const user_data) noexcept {
					if constexpr (is_stateless_allocator_v<Allocator>) {
						static_cast<void>(user_data);
						return typename block_traits::allocator_type(Allocator());
					}
					else { return typename block_traits::allocator_type(*static_cast<Allocator*>(user_data)); }
			}

			/// @brief Returns the number of blocks of size bytes.
			[[nodiscard]] static constexpr size_t blocks(const size_t size) noexcept {
				return std::max<size_t>(1, (size / sizeof(std::max_align_t)) + (size % sizeof(std::max_align_t) != 0 ? 1 : 0));
			}

			/// @brief Allocates size bytes.
			[[nodiscard]] static void* allocate(void* const user_data, const size_t size) {
				auto block_allocator = get(user_data);
				return std::addressof(*block_traits::allocate(block_allocator, blocks(size)));
			}

			/// @brief Frees size bytes allocated by allocate.
			static void deallocate(void* const user_data, void* const pointer, const size_t size) {
				auto block_allocator = get(user_data);
				block_traits::deallocate(block_allocator,
				  std::pointer_traits<typename block_traits::pointer>::pointer_to(*static_cast<std::max_align_t*>(pointer)),
				  blocks(size));
			}
		};
	} // namespace utils

#if _PCRE2CPP_HAS_CXX20
	/// @brief Allocator with std::allocator_traits (e.g. std::allocator, std::pmr::polymorphic_allocator).
	template<class Allocator> concept standard_allocator = utils::is_standard_allocator_v<Allocator>;
#endif

	/**
	 * @brief Allocator functions of PCRE2 memory: raw functions with user data or an adapter of a standard allocator,
	 * without any memory of its own (a set of function pointers).
	 * @details Used by general_context. The functions get the exact size of a block, also when it is freed. A standard
	 * allocator is referenced (it has to outlive everything allocated with it), a stateless one (e.g. std::allocator) is
	 * not even referenced (allocator::of). The memory has to be aligned like malloc.
	 */
	class allocator {
	public:
		/// @brief Allocates size bytes aligned like malloc, returns nullptr (or throws) when it cannot.
		using allocate_function	  = void* (*)(void* user_data, size_t size);
		/// @brief Frees a block of size bytes returned by the allocate function.
		using deallocate_function = void (*)(void* user_data, void* pointer, size_t size);

	private:
		/// @brief Allocate function.
		allocate_function _allocate;
		/// @brief Deallocate function.
		deallocate_function _deallocate;
		/// @brief Value passed to the functions.
		void* _user_data;

	public:
		/**
		 * @brief Allocator of raw functions.
		 * @param allocate allocate function
		 * @param deallocate deallocate function
		 * @param user_data value passed to the functions
		 */
		constexpr allocator(const allocate_function allocate, const deallocate_function deallocate,
		  void* const user_data = nullptr) noexcept
			: _allocate(allocate), _deallocate(deallocate), _user_data(user_data) {}

		/**
		 * @brief Adapter of a standard allocator (referenced: it has to outlive the memory allocated with it).
		 * @param standard_allocator allocator with std::allocator_traits
		 */
		_PCRE2CPP_ENABLE_IF_TEMPLATE(Allocator, utils::is_standard_allocator_v<Allocator>)

		explicit allocator(Allocator& standard_allocator) noexcept
			: allocator(&utils::allocator_functions<Allocator>::allocate, &utils::allocator_functions<Allocator>::deallocate,
				std::addressof(standard_allocator)) {}

		/// @brief Deleted: a temporary allocator would be destroyed before the memory allocated with it.
		_PCRE2CPP_ENABLE_IF_TEMPLATE(Allocator,
		  !std::is_lvalue_reference_v<Allocator> && utils::is_standard_allocator_v<std::remove_cv_t<Allocator>>)
		explicit allocator(Allocator&& standard_allocator) = _PCRE2CPP_DELETE(
		  "a temporary allocator would be destroyed before the memory allocated with it"
		);

		/**
		 * @brief Adapter of a stateless standard allocator (e.g. std::allocator): no object is referenced.
		 * @tparam Allocator stateless standard allocator
		 */
		_PCRE2CPP_ENABLE_IF_TEMPLATE(Allocator, utils::is_stateless_allocator_v<Allocator>)

		[[nodiscard]] static constexpr allocator of() noexcept {
			return allocator(&utils::allocator_functions<Allocator>::allocate, &utils::allocator_functions<Allocator>::deallocate,
			  nullptr);
		}

		/// @brief Allocates size bytes (nullptr or an exception when it cannot).
		[[nodiscard]] void* allocate(const size_t size) const { return _allocate(_user_data, size); }

		/// @brief Frees a block of size bytes.
		void deallocate(void* const pointer, const size_t size) const { _deallocate(_user_data, pointer, size); }

		/// @brief Returns the value passed to the functions.
		[[nodiscard]] constexpr void* user_data() const noexcept { return _user_data; }

		/// @brief Returns true when both allocators have the same functions and user data.
		[[nodiscard]] constexpr bool operator==(const allocator& other) const noexcept {
			return _allocate == other._allocate && _deallocate == other._deallocate && _user_data == other._user_data;
		}

		/// @brief Returns true when the allocators differ.
		[[nodiscard]] constexpr bool operator!=(const allocator& other) const noexcept { return !(*this == other); }
	};
} // namespace pcre2cpp

/// @}

#endif // _PCRE2CPP_ALLOCATOR_HPP_
