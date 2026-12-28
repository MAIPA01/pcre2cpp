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
#ifndef _PCRE2CPP_EXPECTED_HPP_
#define _PCRE2CPP_EXPECTED_HPP_

#include <pcre2cpp/config.hpp>

#include <pcre2cpp/utils/assert.hpp>

#include <cstddef>
#include <cstdlib>
#include <type_traits>
#include <utility>
#include <variant>

/**
 * @defgroup pcre2cpp_errors_expected expected
 * @ingroup pcre2cpp_errors
 * @brief Result with a value or an error, like std::expected of C++23 (<pcre2cpp/errors/expected.hpp>).
 * @{
 */
namespace pcre2cpp {
	/**
	 * @brief Error of an expected (return unexpected(error);).
	 * @tparam Error type of the error
	 */
	template<class Error>
	class unexpected {
		/// @brief Error.
		Error _error;

	public:
		/// @brief Keeps the error.
		constexpr explicit unexpected(Error error) noexcept(std::is_nothrow_move_constructible_v<Error>)
			: _error(std::move(error)) {}

		/// @brief Returns the error.
		[[nodiscard]] constexpr const Error& error() const& noexcept { return _error; }

		/// @brief Returns the error (moved).
		[[nodiscard]] constexpr Error&& error() && noexcept { return std::move(_error); }
	};

	/**
	 * @brief Result of a function which can fail: a value or an error, in every standard with the names of std::expected.
	 * @details operator* and operator-> do not check that the value exists (like std::expected). value() and error() report a
	 * wrong use with pcre2cpp_assert and then stop also release builds (std::abort, never an exception): there is nothing
	 * to return.
	 * @tparam Value type of the value
	 * @tparam Error type of the error
	 */
	template<class Value, class Error>
	class [[nodiscard]] expected {
		/// @brief Value or error.
		std::variant<Value, Error> _data;

	public:
		/// @brief Type of the value.
		using value_type	  = Value;
		/// @brief Type of the error.
		using error_type	  = Error;
		/// @brief Type which keeps only the error.
		using unexpected_type = unexpected<Error>;

		/// @brief Default value.
		constexpr expected()  = default;

		/// @brief Result with a value.
		_PCRE2CPP_ENABLE_IF_TEMPLATE(Other,
		  (std::is_convertible_v<Other&&, Value> && !std::is_same_v<std::decay_t<Other>, expected>))

		constexpr expected(Other&& value) noexcept(std::is_nothrow_constructible_v<Value, Other&&>) // NOLINT(*-explicit-*)
			: _data(std::in_place_index<0>, std::forward<Other>(value)) {}

		/// @brief Result with an error.
		constexpr expected(unexpected_type error) noexcept( // NOLINT(*-explicit-*)
		  std::is_nothrow_move_constructible_v<Error>
		)
			: _data(std::in_place_index<1>, std::move(error).error()) {}

		/// @brief Returns true when the result has a value.
		[[nodiscard]] constexpr bool has_value() const noexcept { return _data.index() == 0; }

		/// @brief Returns true when the result has a value.
		[[nodiscard]] constexpr explicit operator bool() const noexcept { return has_value(); }

		/// @brief Returns the value (only when it exists).
		[[nodiscard]] constexpr const Value& operator*() const& noexcept { return *std::get_if<0>(&_data); }

		/// @brief Returns the value (only when it exists).
		[[nodiscard]] constexpr Value& operator*() & noexcept { return *std::get_if<0>(&_data); }

		/// @brief Returns the value (moved, only when it exists).
		[[nodiscard]] constexpr Value&& operator*() && noexcept { return std::move(*std::get_if<0>(&_data)); }

		/// @brief Returns a pointer to the value (only when it exists).
		[[nodiscard]] constexpr const Value* operator->() const noexcept { return std::get_if<0>(&_data); }

		/// @brief Returns a pointer to the value (only when it exists).
		[[nodiscard]] constexpr Value* operator->() noexcept { return std::get_if<0>(&_data); }

		/// @brief Returns the value (assert and std::abort for an error).
		[[nodiscard]] const Value& value() const& noexcept {
			_check(0);
			return **this;
		}

		/// @brief Returns the value (assert and std::abort for an error).
		[[nodiscard]] Value& value() & noexcept {
			_check(0);
			return **this;
		}

		/// @brief Returns the value (moved, assert and std::abort for an error).
		[[nodiscard]] Value&& value() && noexcept {
			_check(0);
			return *std::move(*this);
		}

		/// @brief Returns the error (assert and std::abort for a value).
		[[nodiscard]] const Error& error() const noexcept {
			_check(1);
			return *std::get_if<1>(&_data);
		}

		/**
		 * @brief Returns the value or another one for an error.
		 * @param other returned value for an error
		 */
		template<class Other>
		[[nodiscard]] constexpr Value value_or(Other&& other) const& {
			return has_value() ? **this : static_cast<Value>(std::forward<Other>(other));
		}

		/**
		 * @brief Returns the value (moved) or another one for an error.
		 * @param other returned value for an error
		 */
		template<class Other>
		[[nodiscard]] constexpr Value value_or(Other&& other) && {
			return has_value() ? *std::move(*this) : static_cast<Value>(std::forward<Other>(other));
		}

	private:
		/// @brief Reports a wrong use: the result has something else than it was asked for (0: a value, 1: an error).
		void _check(const size_t index) const noexcept {
			pcre2cpp_assert(_data.index() == index, "The result has {}",
			  has_value() ? "a value, not an error" : "an error, not a value");
				if (_data.index() != index) { std::abort(); }
		}
	};
} // namespace pcre2cpp

/// @}
#endif // _PCRE2CPP_EXPECTED_HPP_
