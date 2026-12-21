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
#pragma once
#ifndef _PCRE2CPP_RANGES_HPP_
#define _PCRE2CPP_RANGES_HPP_

#include <pcre2cpp/config.hpp>

#include <cstddef>
#include <iterator>
#include <utility>
#include <vector>

#if _PCRE2CPP_HAS_CXX20
#include <ranges>
#endif

/**
 * @defgroup pcre2cpp_utils_ranges ranges
 * @ingroup pcre2cpp_utils
 * @brief Bases of the lazy ranges and the view of the groups of a match (<pcre2cpp/utils/ranges.hpp>).
 * @{
 */

namespace pcre2cpp::utils {
#if _PCRE2CPP_HAS_CXX20
	/// @brief End of a lazy range.
	using range_sentinel = std::default_sentinel_t;

	/// @brief Base of a lazy range (a std::ranges::view since C++20).
	template<class Range>
	using range_base = std::ranges::view_interface<Range>;
#else
	/// @brief End of a lazy range.
	struct range_sentinel {};

	/// @brief Base of a lazy range (a std::ranges::view since C++20).
	template<class Range>
	struct range_base {};
#endif

	/**
	 * @brief Lazy view of the groups of a match: a value of a group is computed when it is read, nothing is allocated.
	 * @details The view keeps a copy of the result (it shares the offsets), so it stays valid without the result. It has
	 * size(), operator[] and a forward iterator (a std::ranges::view since C++20); to_vector() copies the values.
	 * @tparam Result match result type
	 * @tparam Value value of a group
	 */
	template<class Result, class Value>
	class sub_results_view : public range_base<sub_results_view<Result, Value>> {
	public:
		/// @brief Function which returns the value of a group of the result.
		using getter_type = Value (*)(const Result& result, size_t idx);

		/// @brief Iterator of the groups.
		class iterator {
			/// @brief Iterated view.
			const sub_results_view* _view = nullptr;
			/// @brief Index of the group.
			size_t _idx					  = 0;

		public:
			/// @brief The values are computed (not references).
			using iterator_category = std::input_iterator_tag;
#if _PCRE2CPP_HAS_CXX20
			/// @brief A forward iterator of the ranges library.
			using iterator_concept = std::forward_iterator_tag;
#endif
			/// @brief Value of a group.
			using value_type	  = Value;
			/// @brief Difference of iterators.
			using difference_type = std::ptrdiff_t;
			/// @brief The value of a group (computed).
			using reference		  = Value;
			/// @brief No pointer to a computed value.
			using pointer		  = void;

			/// @brief Iterator without a view.
			iterator() noexcept	  = default;

			/// @brief Iterator of a group of a view.
			iterator(const sub_results_view* const view, const size_t idx) noexcept : _view(view), _idx(idx) {}

			/// @brief Returns the value of the group.
			[[nodiscard]] Value operator*() const { return (*_view)[_idx]; }

			/// @brief Moves to the next group.
			iterator& operator++() noexcept {
				++_idx;
				return *this;
			}

			/// @brief Moves to the next group.
			iterator operator++(int) noexcept {
				const iterator previous = *this;
				++_idx;
				return previous;
			}

			/// @brief Returns true for the same group of the same view.
			[[nodiscard]] friend bool operator==(const iterator& left, const iterator& right) noexcept {
				return left._view == right._view && left._idx == right._idx;
			}

#if !_PCRE2CPP_HAS_CXX20
			/// @brief Returns true for different groups.
			[[nodiscard]] friend bool operator!=(const iterator& left, const iterator& right) noexcept {
				return !(left == right);
			}
#endif
		};

	private:
		/// @brief Copy of the result.
		Result _result;
		/// @brief Function which returns the value of a group.
		getter_type _getter = nullptr;

	public:
		/// @brief Empty view.
		sub_results_view() noexcept = default;

		/// @brief View of the groups of a result.
		sub_results_view(Result result, const getter_type getter) noexcept : _result(std::move(result)), _getter(getter) {}

		/// @brief Returns the number of groups (0 without a match).
		[[nodiscard]] size_t size() const noexcept { return _result.get_sub_results_count(); }

		/// @brief Returns true without groups.
		[[nodiscard]] bool empty() const noexcept { return size() == 0; }

		/// @brief Returns the value of a group (idx < size()).
		[[nodiscard]] Value operator[](const size_t idx) const { return _getter(_result, idx); }

		/// @brief Returns the iterator of the first group.
		[[nodiscard]] iterator begin() const noexcept { return iterator(this, 0); }

		/// @brief Returns the end of the groups.
		[[nodiscard]] iterator end() const noexcept { return iterator(this, size()); }

		/// @brief Returns the values of all groups in a vector.
		[[nodiscard]] std::vector<Value> to_vector() const { return std::vector<Value>(begin(), end()); }
	};
} // namespace pcre2cpp::utils

/// @}

#endif // _PCRE2CPP_RANGES_HPP_
