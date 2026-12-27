#pragma once
#ifndef _PCRE2CPP_TESTS_PCH_HPP_
#define _PCRE2CPP_TESTS_PCH_HPP_

#include <pcre2cpp/pcre2cpp.hpp>

#include <gtest/gtest.h>

#include <deque>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace pcre2cpp::test {
	/// @brief UTF type as a type (parameter of typed tests).
	template<utf_type Utf>
	struct utf_constant {
		static constexpr utf_type value = Utf;
	};

	/// @brief Every enabled UTF type.
	using all_utf_types = ::testing::Types<
#if _PCRE2CPP_HAS_UTF8
	  utf_constant<utf_type::Utf8>
#if _PCRE2CPP_HAS_UTF16 || _PCRE2CPP_HAS_UTF32
	  ,
#endif
#endif
#if _PCRE2CPP_HAS_UTF16
	  utf_constant<utf_type::Utf16>
#if _PCRE2CPP_HAS_UTF32
	  ,
#endif
#endif
#if _PCRE2CPP_HAS_UTF32
	  utf_constant<utf_type::Utf32>
#endif
	>;

	/// @brief Names of the typed tests: utf8, utf16, utf32.
	struct utf_type_names {
		template<class T>
		static std::string GetName(int /*index*/) {
			return "utf" + std::to_string(static_cast<int>(T::value));
		}
	};

	/// @brief String type of a UTF type.
	template<utf_type Utf>
	using string_t = typename utils::pcre2_data<Utf>::string_type;

	/// @brief ASCII text as a string of a UTF type.
	template<utf_type Utf>
	[[nodiscard]] string_t<Utf> str(const std::string_view ascii) {
		return utils::widen_ascii<typename string_t<Utf>::value_type>(ascii);
	}

	/**
	 * @brief ASCII text as a string of a UTF type which exists until the end of the tests: match results are views of the
	 * searched text, so the text of a match cannot be a temporary string.
	 */
	template<utf_type Utf>
	[[nodiscard]] typename utils::pcre2_data<Utf>::string_view_type text(const std::string_view ascii) {
		static std::deque<string_t<Utf>> texts;
		return texts.emplace_back(str<Utf>(ascii));
	}

	/// @brief Text of any UTF type as UTF-8 (messages of failed expectations).
	template<class Char>
	[[nodiscard]] std::string utf8(const std::basic_string<Char>& value) {
		return utils::to_utf8(std::basic_string_view<Char>(value));
	}

	/// @brief View of any UTF type as UTF-8 (messages of failed expectations).
	template<class Char>
	[[nodiscard]] std::string utf8(const std::basic_string_view<Char> value) {
		return utils::to_utf8(value);
	}

	/// @brief True when pcre2cpp_assert writes messages (not with PCRE2CPP_DISABLE_ASSERT_ON_RELEASE in release builds).
	inline constexpr bool asserts_log =
#if _PCRE2CPP_HAS_ASSERTS && !(defined(NDEBUG) && defined(PCRE2CPP_DISABLE_ASSERT_ON_RELEASE))
	  true;
#else
	  false;
#endif

	/// @brief Runs a function and returns what it wrote to stderr (messages of failed asserts).
	template<class Func>
	[[nodiscard]] std::string capture_stderr(const Func& func) {
		::testing::internal::CaptureStderr();
		func();
		return ::testing::internal::GetCapturedStderr();
	}

	/// @brief Number of the native contexts of a general context (one for every enabled code unit width).
	constexpr size_t native_contexts = _PCRE2CPP_HAS_UTF8 + _PCRE2CPP_HAS_UTF16 + _PCRE2CPP_HAS_UTF32;

	/// @brief Counters of counting_std_allocator.
	struct allocation_counters {
		/// @brief Live bytes.
		size_t live		   = 0;
		/// @brief Number of allocations.
		size_t allocations = 0;
	};

	/// @brief Standard allocator which counts its allocations and live bytes.
	template<class T>
	struct counting_std_allocator {
		using value_type			  = T;

		/// @brief Counters (shared by the rebound copies).
		allocation_counters* counters = nullptr;

		explicit counting_std_allocator(allocation_counters* const shared) noexcept : counters(shared) {}

		template<class U>
		explicit counting_std_allocator(const counting_std_allocator<U>& other) noexcept : counters(other.counters) {}

		[[nodiscard]] T* allocate(const size_t count) {
			counters->live += count * sizeof(T);
			++counters->allocations;
			return std::allocator<T>().allocate(count);
		}

		void deallocate(T* const pointer, const size_t count) noexcept {
			counters->live -= count * sizeof(T);
			std::allocator<T>().deallocate(pointer, count);
		}

		template<class U>
		[[nodiscard]] bool operator==(const counting_std_allocator<U>& other) const noexcept {
			return counters == other.counters;
		}

		template<class U>
		[[nodiscard]] bool operator!=(const counting_std_allocator<U>& other) const noexcept {
			return counters != other.counters;
		}
	};

} // namespace pcre2cpp::test

/// @brief Expects that the statement fails an assert with the message (asserts mode) or throws EXCEPTION (exceptions mode).
#if _PCRE2CPP_HAS_EXCEPTIONS
#define PCRE2CPP_EXPECT_MISUSE(statement, exception, message) EXPECT_THROW(statement, exception)
#else
#define PCRE2CPP_EXPECT_MISUSE(statement, exception, message)                                            \
		do {                                                                                             \
			const std::string captured = ::pcre2cpp::test::capture_stderr([&]() -> void { statement; }); \
				if constexpr (::pcre2cpp::test::asserts_log) {                                           \
					EXPECT_NE(captured.find(message), std::string::npos) << captured;                    \
				}                                                                                        \
				else { EXPECT_TRUE(captured.empty()) << captured; }                                      \
	} while (false)
#endif

/// @brief Expects that wrong external data (e.g. serialized patterns) throw EXCEPTION only in the exceptions mode and are never
/// reported with an assert (the error is in the result).
#if _PCRE2CPP_HAS_EXCEPTIONS
#define PCRE2CPP_EXPECT_DATA_ERROR(statement, exception) EXPECT_THROW(statement, exception)
#else
#define PCRE2CPP_EXPECT_DATA_ERROR(statement, exception)                          \
	EXPECT_EQ(::pcre2cpp::test::capture_stderr([&]() -> void { statement; }), "")
#endif

#endif // _PCRE2CPP_TESTS_PCH_HPP_
