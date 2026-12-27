// Enums: to_string of every value, All of the flags, MinNum and MaxNum of the other enums.
#include <pch.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string_view>
#include <type_traits>

#if _PCRE2CPP_HAS_REFLECTION
#include <meta>
#include <vector>
#endif

namespace pcre2cpp::test {
	// a constant expression in every standard
	static_assert(to_string(compile_options_bits::Caseless) == "Caseless");
	static_assert(to_string(match_error_codes::NoMatch) == "NoMatch");
	static_assert(to_string(match_error_codes::None) == "None");
	static_assert(to_string(default_utf_type) != "UNKNOWN");

	/// @brief True when the value has a name.
	template<class Enum>
	[[nodiscard]] constexpr bool has_name(const std::underlying_type_t<Enum> value) {
		// values out of range are tested too
		// NOLINTNEXTLINE(clang-analyzer-optin.core.EnumCastOutOfRange)
		return to_string(static_cast<Enum>(value)) != "UNKNOWN";
	}

	template<class Enum>
	class flags_enum_tests : public ::testing::Test {};

	using flags_enums = ::testing::Types<callout_flags_bits, compile_options_bits, convert_options_bits, dfa_match_options_bits,
	  extra_compile_options_bits, jit_options_bits, match_options_bits, split_options_bits, substitute_options_bits>;
	TYPED_TEST_SUITE(flags_enum_tests, flags_enums, ::testing::internal::DefaultNameGenerator);

	TYPED_TEST(flags_enum_tests, all_has_every_named_bit) {
		using value_type	 = std::underlying_type_t<TypeParam>;
		constexpr int digits = std::numeric_limits<value_type>::digits;
		const auto flag		 = [](const int bit) -> value_type {
			return static_cast<value_type>(value_type { 1 } << static_cast<unsigned>(bit));
		};
		const mstd::flags<TypeParam> all(TypeParam::All);
		EXPECT_EQ(to_string(TypeParam::None), "None");
		EXPECT_EQ(to_string(TypeParam::All), "All");
			for (int bit = 0; bit != digits; ++bit) {
				bool named = has_name<TypeParam>(flag(bit));
					// some values are two bits, e.g. GlobNoStarStar has the bit of Glob too
					for (int other = 0; other != digits && !named; ++other) {
						named = has_name<TypeParam>(static_cast<value_type>(flag(bit) | flag(other)));
					}
				EXPECT_EQ(all.contains(static_cast<TypeParam>(flag(bit))), named) << "bit " << bit;
			}
		EXPECT_FALSE(has_name<TypeParam>(static_cast<value_type>(~all.value()))) << "more than one unknown bit";
			for (const TypeParam value : mstd::enum_range<TypeParam>) {
				EXPECT_EQ(to_string(mstd::flags<TypeParam>(value)), to_string(value));
			}
	}

	template<class Enum>
	class enumeration_tests : public ::testing::Test {};

	using enumerations =
	  ::testing::Types<bsr_type, match_error_codes, newline_type, optimize_directive, substitute_case, utf_type>;
	TYPED_TEST_SUITE(enumeration_tests, enumerations, ::testing::internal::DefaultNameGenerator);

	TYPED_TEST(enumeration_tests, min_and_max_are_the_first_and_the_last_value_with_a_name) {
		using value_type		 = std::underlying_type_t<TypeParam>;
		using limits			 = std::numeric_limits<value_type>;
		constexpr int64_t first	 = static_cast<int64_t>(TypeParam::MinNum);
		constexpr int64_t last	 = static_cast<int64_t>(TypeParam::MaxNum);
		constexpr int64_t margin = 256; // every value of the enums of one byte
		int64_t lowest			 = limits::max();
		int64_t highest			 = limits::min();
			for (int64_t value = std::max<int64_t>(first - margin, limits::min());
			  value <= std::min<int64_t>(last + margin, limits::max()); ++value) {
					if (has_name<TypeParam>(static_cast<value_type>(value))) {
						lowest	= std::min(lowest, value);
						highest = std::max(highest, value);
					}
			}
		EXPECT_EQ(lowest, first);
		EXPECT_EQ(highest, last);
	}

	TEST(enums, every_error_code_of_pcre2_has_a_name) {
		// a new version of PCRE2 with a new error code fails here: the code has to be added to match_error_codes
		int code = PCRE2_ERROR_NOMATCH;
			for (; !generate_error_message<default_utf_type>(code).empty(); --code) {
				// the errors of the UTF check, of convert_pattern and the internal errors have no names
				const bool utf_error = code <= PCRE2_ERROR_UTF8_ERR1 && code >= PCRE2_ERROR_UTF32_ERR2;
				const bool unnamed	 = utf_error || code == PCRE2_ERROR_CONVERT_SYNTAX || code == PCRE2_ERROR_INTERNAL_DUPMATCH;
				EXPECT_NE(has_name<match_error_codes>(code), unnamed) << code;
			}
		EXPECT_LE(code, PCRE2_ERROR_BAD_BACKSLASH_K);
		EXPECT_FALSE(has_name<match_error_codes>(code));
	}

	TEST(enums, number_of_the_values) {
		EXPECT_EQ(mstd::enum_size<optimize_directive>(), 8u);
		EXPECT_EQ(mstd::enum_size<utf_type>(), native_contexts) << "the enabled UTF types";
		EXPECT_EQ(mstd::enum_size<newline_type>(), 6u);
		EXPECT_EQ(mstd::enum_size<bsr_type>(), 2u);
		EXPECT_EQ(mstd::enum_size<substitute_case>(), 3u);
		EXPECT_EQ(mstd::enum_size<split_options_bits>(), 2u);
	}

	TEST(enums, names_of_a_set_of_flags) {
		EXPECT_EQ(to_string(compile_options_bits::Caseless | compile_options_bits::UTF), "Caseless | UTF");
		EXPECT_EQ(to_string(compile_options()), "None");
		EXPECT_EQ(to_string(split_options(split_options_bits::All)), "All");
		// two bits with one name
		EXPECT_EQ(to_string(convert_options_bits::GlobNoStarStar | convert_options_bits::UTF), "UTF | GlobNoStarStar");
	}

	TEST(enums, values_without_a_name_are_unknown) {
		EXPECT_EQ(to_string(newline_type::MinNum), "Cr") << "the name of the value, not of its alias";
		EXPECT_EQ(to_string(newline_type::MaxNum), "Nul");
		EXPECT_EQ(to_string(optimize_directive::StartOptimizeOff), "StartOptimizeOff");
		// NOLINTBEGIN(clang-analyzer-optin.core.EnumCastOutOfRange): values out of range are tested here
		EXPECT_EQ(to_string(static_cast<match_error_codes>(PCRE2_ERROR_UTF8_ERR1)), "UNKNOWN");
		EXPECT_EQ(to_string(static_cast<match_error_codes>(0)), "UNKNOWN");
		EXPECT_EQ(to_string(static_cast<optimize_directive>(2)), "UNKNOWN");
		EXPECT_EQ(to_string(static_cast<utf_type>(7)), "UNKNOWN");
		// NOLINTEND(clang-analyzer-optin.core.EnumCastOutOfRange)
	}

#if _PCRE2CPP_HAS_REFLECTION
	/// @brief True when to_string returns the identifier of every value (of the first enumerator with the value).
	template<class Enum>
	[[nodiscard]] consteval bool names_are_identifiers() {
		std::vector<Enum> values;
			for (const std::meta::info enumerator : std::meta::enumerators_of(^^Enum)) {
				const Enum value = std::meta::extract<Enum>(enumerator);
					if (std::ranges::contains(values, value)) { continue; }
				values.push_back(value);
					if (to_string(value) != std::meta::identifier_of(enumerator)) { return false; }
			}
		return !values.empty();
	}

	template<class... Enums>
	inline constexpr bool names_are_identifiers_v = (names_are_identifiers<Enums>() && ...);

	static_assert(names_are_identifiers_v<bsr_type, callout_flags_bits, compile_options_bits, convert_options_bits,
	  dfa_match_options_bits, extra_compile_options_bits, jit_options_bits, match_error_codes, match_options_bits, newline_type,
	  optimize_directive, split_options_bits, substitute_case, substitute_options_bits, utf_type>);

	/// @brief Number of the enums of namespace pcre2cpp.
	[[nodiscard]] consteval size_t count_enums() {
		return static_cast<size_t>(std::ranges::count_if(std::meta::members_of(^^pcre2cpp, std::meta::access_context::current()),
		  [](const std::meta::info member) { return std::meta::is_type(member) && std::meta::is_enum_type(member); }));
	}

	static_assert(count_enums() == 15, "a new enum has to be added to the tests of this file");
#endif
} // namespace pcre2cpp::test
