// Compile and match options and error codes: values of PCRE2 and combining with operator|.
#include <pch.hpp>

#include <cstdint>
#include <type_traits>

namespace pcre2cpp::test {
	static_assert(std::is_same_v<compile_options, mstd::flags<compile_options_bits>>);
	static_assert(std::is_same_v<match_options, mstd::flags<match_options_bits>>);
	static_assert(std::is_same_v<decltype(compile_options_bits::Caseless | compile_options_bits::UTF), compile_options>);
	static_assert(std::is_same_v<decltype(match_options_bits::NotBOL | match_options_bits::NotEOL), match_options>);
	// the options are constant expressions
	static_assert((compile_options_bits::Caseless | compile_options_bits::Multiline).value() ==
				  (PCRE2_CASELESS | PCRE2_MULTILINE));
	static_assert((match_options_bits::Anchored | match_options_bits::NotEmpty).value() == (PCRE2_ANCHORED | PCRE2_NOTEMPTY));

	TEST(compile_options, have_values_of_pcre2) {
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::None), 0u);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::Anchored), PCRE2_ANCHORED);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::Caseless), PCRE2_CASELESS);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::DotAll), PCRE2_DOTALL);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::Extended), PCRE2_EXTENDED);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::Multiline), PCRE2_MULTILINE);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::UCP), PCRE2_UCP);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::UTF), PCRE2_UTF);
	}

	TEST(compile_options, combine_with_operator_or) {
		const compile_options opts = compile_options_bits::Caseless | compile_options_bits::DotAll;
		EXPECT_TRUE(opts.contains(compile_options_bits::Caseless));
		EXPECT_TRUE(opts.contains(compile_options_bits::DotAll));
		EXPECT_FALSE(opts.contains(compile_options_bits::UTF));
		EXPECT_EQ((opts | compile_options_bits::UTF).value(), PCRE2_CASELESS | PCRE2_DOTALL | PCRE2_UTF);
	}

	TEST(match_options, have_values_of_pcre2) {
		EXPECT_EQ(static_cast<uint32_t>(match_options_bits::None), 0u);
		EXPECT_EQ(static_cast<uint32_t>(match_options_bits::NotBOL), PCRE2_NOTBOL);
		EXPECT_EQ(static_cast<uint32_t>(match_options_bits::NotEmptyAtStart), PCRE2_NOTEMPTY_ATSTART);
		EXPECT_EQ(static_cast<uint32_t>(match_options_bits::PartialHard), PCRE2_PARTIAL_HARD);
		EXPECT_EQ(static_cast<uint32_t>(match_options_bits::NoUTFCheck), PCRE2_NO_UTF_CHECK);
	}

	TEST(match_options, combine_with_operator_or) {
		const match_options opts = match_options_bits::NotBOL | match_options_bits::NotEOL;
		EXPECT_EQ(opts.value(), PCRE2_NOTBOL | PCRE2_NOTEOL);
		EXPECT_TRUE(opts.contains(match_options_bits::NotEOL));
	}

	TEST(match_error_codes, have_values_of_pcre2) {
		EXPECT_EQ(static_cast<int>(match_error_codes::None), 1);
		EXPECT_EQ(static_cast<int>(match_error_codes::NoMatch), PCRE2_ERROR_NOMATCH);
		EXPECT_EQ(static_cast<int>(match_error_codes::Partial), PCRE2_ERROR_PARTIAL);
		EXPECT_EQ(static_cast<int>(match_error_codes::BadOffset), PCRE2_ERROR_BADOFFSET);
		EXPECT_EQ(static_cast<int>(match_error_codes::Null), PCRE2_ERROR_NULL);
		EXPECT_EQ(static_cast<int>(match_error_codes::RecurseLoop), PCRE2_ERROR_RECURSELOOP);
	}
} // namespace pcre2cpp::test
