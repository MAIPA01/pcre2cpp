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

#include <array>
#include <cstddef>
#include <iterator>
#include <limits>
#include <type_traits>
#include <utility>
#include <vector>

#if _PCRE2CPP_HAS_CXX20
#include <ranges>
#endif

/**
 * @defgroup pcre2cpp_utils_ranges ranges
 * @ingroup pcre2cpp_utils
 * @brief Bases of the lazy ranges, the groups of a match and their view (<pcre2cpp/utils/ranges.hpp>).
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

	/**
	 * @brief Values of the first Count groups of a match with structured bindings, true when the result has a value.
	 * @tparam Value value of a group
	 * @tparam Count number of the groups
	 */
	template<class Value, size_t Count>
	struct sub_results_array : std::array<Value, Count> {
		/// @brief True when the result has a value.
		bool matched = false;

		/// @brief Returns true when the result has a value.
		[[nodiscard]] constexpr explicit operator bool() const noexcept { return matched; }
	};

	/**
	 * @brief Groups of a match (base of a result type): read from the offsets of the match, the first pair is the match.
	 * @details A group has a value when both of its offsets are set and it does not start before the match (when the
	 * start of the match is set).
	 * @tparam Result result type with _group_offsets() (the offsets of the pairs), _group_pairs() (the number of the
	 * pairs, 0 without them) and _group_text() (the searched text); with an Id other than size_t also _sub_index(id) (the
	 * index of a group, an assert or an exception for an unknown group) and get_sub_result_index(name) (bad_offset for an
	 * unknown name)
	 * @tparam StringView string view type of the result
	 * @tparam Id group: an index (size_t) or a type with an index or a name (index, name and by_name)
	 */
	template<class Result, class StringView, class Id = size_t>
	struct sub_results_access {
	private:
		friend Result;

		/// @brief True when finding a group cannot throw (an index or asserts instead of exceptions).
		static constexpr bool _noexcept_ids = std::is_same_v<Id, size_t> || !_PCRE2CPP_HAS_EXCEPTIONS;

		/// @brief Only the result type derives from it.
		sub_results_access() noexcept		= default;

		/// @brief Returns the result.
		[[nodiscard]] const Result& _self() const noexcept { return static_cast<const Result&>(*this); }

		/// @brief Returns the index of the group (an assert or an exception for an unknown group).
		[[nodiscard]] size_t _index(const Id& id) const noexcept(_noexcept_ids) {
				if constexpr (std::is_same_v<Id, size_t>) { return id; }
				else { return _self()._sub_index(id); }
		}

		/// @brief Returns true when the group with the index has a value (false for an index out of range).
		[[nodiscard]] bool _has_sub_value(const size_t idx) const noexcept {
				if (idx >= get_sub_results_count()) { return false; }
			const size_t* const offsets = _self()._group_offsets();
			const size_t start			= offsets[2 * (idx + 1)];
			const size_t end			= offsets[(2 * (idx + 1)) + 1];
			return start != bad_offset && end != bad_offset && (offsets[0] == bad_offset || start >= offsets[0]);
		}

		/// @brief Returns the start of the group (only when it has a value).
		[[nodiscard]] size_t _sub_start(const size_t idx) const noexcept { return _self()._group_offsets()[2 * (idx + 1)]; }

		/// @brief Returns the size of the group (only when it has a value).
		[[nodiscard]] size_t _sub_size(const size_t idx) const noexcept {
			const size_t start = _sub_start(idx);
			const size_t end   = _self()._group_offsets()[(2 * (idx + 1)) + 1];
			return end < start ? 0 : end - start;
		}

		/// @brief Returns the offset of the group from the beginning of the text (bad_offset without value).
		[[nodiscard]] size_t _global_offset_at(const size_t idx) const noexcept {
			return _has_sub_value(idx) ? _sub_start(idx) : bad_offset;
		}

		/// @brief Returns the size of the group (0 without value).
		[[nodiscard]] size_t _size_at(const size_t idx) const noexcept { return _has_sub_value(idx) ? _sub_size(idx) : 0; }

		/// @brief Returns the value of the group (empty without value).
		[[nodiscard]] StringView _value_at(const size_t idx) const noexcept {
			return _has_sub_value(idx) ? _self()._group_text().substr(_sub_start(idx), _sub_size(idx)) : StringView();
		}

	public:
		/// @brief Offset returned when there is no value (also the offset of a group which is not set).
		static constexpr size_t bad_offset = std::numeric_limits<size_t>::max();

		/// @brief Returns the number of groups of the pattern (0 without a match).
		[[nodiscard]] size_t get_sub_results_count() const noexcept {
			const size_t pairs = _self()._group_pairs();
			return pairs == 0 ? 0 : pairs - 1;
		}

		/**
		 * @brief Returns true when the group has a value (false for an unknown group, with duplicated names true when
		 * one of the groups with the name has a value).
		 * @param id index (0 is the first group, not the whole match) or name of the group
		 */
		[[nodiscard]] bool has_sub_value(const Id& id) const noexcept {
				if constexpr (std::is_same_v<Id, size_t>) { return _has_sub_value(id); }
				else { return _has_sub_value(id.by_name ? _self().get_sub_result_index(id.name) : id.index); }
		}

		/**
		 * @brief Returns the offset of the group from the beginning of the text.
		 * @param id index or name of the group
		 * @return offset (bad_offset when the group has no value)
		 * @throws basic_match_result_exception for an unknown name (PCRE2CPP_CHANGE_ASSERTS_TO_EXCEPTIONS)
		 */
		[[nodiscard]] size_t get_sub_result_global_offset(const Id& id) const noexcept(_noexcept_ids) {
			return _global_offset_at(_index(id));
		}

		/**
		 * @brief Returns the size of the group.
		 * @param id index or name of the group
		 * @return size (0 when the group has no value)
		 * @throws basic_match_result_exception for an unknown name (PCRE2CPP_CHANGE_ASSERTS_TO_EXCEPTIONS)
		 */
		[[nodiscard]] size_t get_sub_result_size(const Id& id) const noexcept(_noexcept_ids) { return _size_at(_index(id)); }

		/**
		 * @brief Returns the value of the group, a view of the text.
		 * @param id index or name of the group
		 * @return value (empty when the group has no value)
		 * @throws basic_match_result_exception for an unknown name (PCRE2CPP_CHANGE_ASSERTS_TO_EXCEPTIONS)
		 */
		[[nodiscard]] StringView get_sub_result_value(const Id& id) const noexcept(_noexcept_ids) {
			return _value_at(_index(id));
		}
	};
} // namespace pcre2cpp::utils

/// @brief Number of the values of a pcre2cpp::utils::sub_results_array (structured bindings).
template<class Value, size_t Count>
struct std::tuple_size<pcre2cpp::utils::sub_results_array<Value, Count>> : std::integral_constant<size_t, Count> {};

/// @brief Type of a value of a pcre2cpp::utils::sub_results_array (structured bindings).
template<size_t Idx, class Value, size_t Count>
struct std::tuple_element<Idx, pcre2cpp::utils::sub_results_array<Value, Count>> {
	/// @brief Every value has the same type.
	using type = Value;
};

/// @}

#endif // _PCRE2CPP_RANGES_HPP_
