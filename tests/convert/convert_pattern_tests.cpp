// convert_pattern: globs and POSIX patterns converted to PCRE2 patterns (pcre2_pattern_convert).
#include <pch.hpp>

#include <string>
#include <string_view>

namespace pcre2cpp::test {
	template<class T>
	class convert_pattern_tests : public ::testing::Test {
	protected:
		static constexpr utf_type utf = T::value;
		using regex_type			  = basic_regex<utf>;
		using result_type			  = basic_convert_result<utf>;
		using string_type			  = string_t<utf>;

		[[nodiscard]] static string_type s(const std::string_view ascii) { return str<utf>(ascii); }

		/// @brief Converts the pattern and compiles it.
		[[nodiscard]] static regex_type compile(const std::string_view pattern, const convert_options opts,
		  const convert_context& context = convert_context()) {
			const result_type result = convert_pattern<utf>(s(pattern), opts, context);
			EXPECT_FALSE(result.has_error()) << utf8(result.get_error_message());
			return regex_type(result.get_pattern());
		}
	};

	TYPED_TEST_SUITE(convert_pattern_tests, all_utf_types, utf_type_names);

	TEST(convert_options, values_of_pcre2) {
		EXPECT_EQ(static_cast<uint32_t>(convert_options_bits::None), 0u);
		EXPECT_EQ(static_cast<uint32_t>(convert_options_bits::UTF), PCRE2_CONVERT_UTF);
		EXPECT_EQ(static_cast<uint32_t>(convert_options_bits::NoUTFCheck), PCRE2_CONVERT_NO_UTF_CHECK);
		EXPECT_EQ(static_cast<uint32_t>(convert_options_bits::PosixBasic), PCRE2_CONVERT_POSIX_BASIC);
		EXPECT_EQ(static_cast<uint32_t>(convert_options_bits::PosixExtended), PCRE2_CONVERT_POSIX_EXTENDED);
		EXPECT_EQ(static_cast<uint32_t>(convert_options_bits::Glob), PCRE2_CONVERT_GLOB);
		EXPECT_EQ(static_cast<uint32_t>(convert_options_bits::GlobNoWildSeparator), PCRE2_CONVERT_GLOB_NO_WILD_SEPARATOR);
		EXPECT_EQ(static_cast<uint32_t>(convert_options_bits::GlobNoStarStar), PCRE2_CONVERT_GLOB_NO_STARSTAR);
		const convert_options opts = convert_options_bits::Glob | convert_options_bits::UTF;
		EXPECT_EQ(opts.value(), PCRE2_CONVERT_GLOB | PCRE2_CONVERT_UTF);
	}

	TEST(convert_context, defaults_and_setters) {
		convert_context context;
		EXPECT_FALSE(context.get_glob_escape().has_value());
		EXPECT_FALSE(context.get_glob_separator().has_value());
		EXPECT_TRUE(context.get_general_context().is_default());
		context.set_glob_escape('`').set_glob_separator('.').set_general_context(general_context());
		EXPECT_EQ(context.get_glob_escape(), U'`');
		EXPECT_EQ(context.get_glob_separator(), U'.');
	}

	TYPED_TEST(convert_pattern_tests, globs) {
		convert_context context;
		context.set_glob_separator('/');
		const auto glob = TestFixture::compile("*.txt", convert_options_bits::Glob, context);
		EXPECT_TRUE(glob.match(TestFixture::s("notes.txt")));
		EXPECT_FALSE(glob.match(TestFixture::s("notes.txt.bak"))) << "the whole text";
		EXPECT_FALSE(glob.match(TestFixture::s("dir/notes.txt"))) << "* does not match the separator";

		const auto any = TestFixture::compile("*.txt", convert_options_bits::GlobNoWildSeparator, context);
		EXPECT_TRUE(any.match(TestFixture::s("dir/notes.txt")));

		const auto star_star = TestFixture::compile("src/**/*.cpp", convert_options_bits::Glob, context);
		EXPECT_TRUE(star_star.match(TestFixture::s("src/a/b/main.cpp")));
		EXPECT_FALSE(star_star.match(TestFixture::s("include/main.cpp")));

		const auto question = TestFixture::compile("file?.[ch]", convert_options_bits::Glob, context);
		EXPECT_TRUE(question.match(TestFixture::s("file1.h")));
		EXPECT_FALSE(question.match(TestFixture::s("file12.c")));
	}

	TYPED_TEST(convert_pattern_tests, glob_escape) {
		convert_context context;
		context.set_glob_escape('\\').set_glob_separator('/');
		const auto escaped = TestFixture::compile("a\\*", convert_options_bits::Glob, context);
		EXPECT_TRUE(escaped.match(TestFixture::s("a*")));
		EXPECT_FALSE(escaped.match(TestFixture::s("ab")));

		context.set_glob_escape('!');
		const auto result = convert_pattern<TestFixture::utf>(TestFixture::s("a"), convert_options_bits::Glob, context);
		EXPECT_TRUE(result.has_error());
		EXPECT_FALSE(result.has_result());
		EXPECT_EQ(result.get_error_code(), PCRE2_ERROR_BADDATA);

		convert_context separator;
		separator.set_glob_separator('x');
		EXPECT_EQ(convert_pattern<TestFixture::utf>(TestFixture::s("a"), convert_options_bits::Glob, separator).get_error_code(),
		  PCRE2_ERROR_BADDATA);
	}

	TYPED_TEST(convert_pattern_tests, posix) {
		const auto basic = TestFixture::compile("a\\{2\\}b", convert_options_bits::PosixBasic);
		EXPECT_TRUE(basic.match(TestFixture::s("xaab")));
		EXPECT_FALSE(basic.match(TestFixture::s("xab")));

		const auto extended = TestFixture::compile("(ab)+|c{2}", convert_options_bits::PosixExtended);
		EXPECT_TRUE(extended.match(TestFixture::s("abab")));
		EXPECT_TRUE(extended.match(TestFixture::s("cc")));
		EXPECT_FALSE(extended.match(TestFixture::s("c")));
	}

	TYPED_TEST(convert_pattern_tests, errors) {
		const auto result = convert_pattern<TestFixture::utf>(TestFixture::s("[a"), convert_options_bits::Glob);
		EXPECT_TRUE(result.has_error());
		EXPECT_NE(result.get_error_offset(), TestFixture::result_type::bad_offset);
		EXPECT_FALSE(result.get_error_message().empty());
		EXPECT_TRUE(result.get_pattern().empty());

		const auto no_type = convert_pattern<TestFixture::utf>(TestFixture::s("a"), convert_options_bits::None);
		EXPECT_TRUE(no_type.has_error());

		const typename TestFixture::result_type empty;
		EXPECT_FALSE(empty.has_error());
		EXPECT_EQ(empty.get_error_offset(), TestFixture::result_type::bad_offset);
		EXPECT_TRUE(empty.get_error_message().empty());
	}

	TYPED_TEST(convert_pattern_tests, allocator_and_empty_pattern) {
		allocation_counters counters;
		counting_std_allocator<char> counting(&counters);
		convert_context context;
		context.set_general_context(general_context(pcre2cpp::allocator(counting)));
		const auto result = convert_pattern<TestFixture::utf>(typename TestFixture::regex_type::string_view_type(),
		  convert_options_bits::Glob, context);
		EXPECT_FALSE(result.has_error()) << utf8(result.get_error_message());
		EXPECT_GT(counters.allocations, native_contexts) << "the conversion uses the allocator";
	}

#if _PCRE2CPP_HAS_EXCEPTIONS
	TYPED_TEST(convert_pattern_tests, throw_error) {
		const auto result = convert_pattern<TestFixture::utf>(TestFixture::s("[a"), convert_options_bits::Glob);
		EXPECT_THROW(result.throw_error(), basic_regex_exception<TestFixture::utf>);
		EXPECT_NO_THROW(convert_pattern<TestFixture::utf>(TestFixture::s("a"), convert_options_bits::Glob).throw_error());
	}
#endif
} // namespace pcre2cpp::test
