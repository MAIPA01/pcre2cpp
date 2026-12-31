// Comparison and hash of regexes: the text of the pattern with the settings which decide the matches.
#include <pch.hpp>

#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

namespace pcre2cpp::test {
	template<class T>
	class regex_equality_tests : public ::testing::Test {
	protected:
		static constexpr utf_type utf = T::value;
		using regex_type			  = basic_regex<utf>;
		using string_type			  = string_t<utf>;

		[[nodiscard]] static string_type s(const std::string_view ascii) { return str<utf>(ascii); }
	};

	TYPED_TEST_SUITE(regex_equality_tests, all_utf_types, utf_type_names);

	TYPED_TEST(regex_equality_tests, text_and_settings) {
		using regex_type = typename TestFixture::regex_type;
		const regex_type expression(TestFixture::s("a+"));
		EXPECT_EQ(expression.get_pattern(), TestFixture::s("a+"));
		EXPECT_EQ(expression, regex_type(TestFixture::s("a+")));
		EXPECT_NE(expression, regex_type(TestFixture::s("a*")));
		EXPECT_NE(expression, regex_type(TestFixture::s("a+"), compile_options_bits::Caseless));

		compile_context context;
		context.set_newline(newline_type::Lf);
		EXPECT_NE(expression, regex_type(TestFixture::s("a+"), compile_options_bits::None, context));
		EXPECT_EQ(regex_type(TestFixture::s("a+"), compile_options_bits::None, context),
		  regex_type(TestFixture::s("a+"), compile_options_bits::None, context));
		// every setting which decides the matches makes the regexes different
		const auto with = [&](const compile_context& other) -> regex_type {
			return regex_type(TestFixture::s("a+"), compile_options_bits::None, other);
		};
		const regex_type with_lf = with(context);
		EXPECT_NE(with_lf, with(compile_context(context).set_extra_options(extra_compile_options_bits::MatchWord)));
		EXPECT_NE(with_lf, with(compile_context(context).set_bsr(bsr_type::AnyCrLf)));
		EXPECT_NE(with_lf, with(compile_context(context).set_character_tables(character_tables::from_current_locale())));

		// JIT and the match context do not change the matches
		regex_type compiled(TestFixture::s("a+"));
		static_cast<void>(compiled.jit_compile());
		compiled.set_match_context(basic_match_context<TestFixture::utf>().set_match_limit(10));
		EXPECT_EQ(compiled, expression);
		EXPECT_EQ(compiled.get_hash(), expression.get_hash());
		EXPECT_EQ(std::hash<regex_type>()(compiled), expression.get_hash());

		std::unordered_set<regex_type> set { expression, compiled, regex_type(TestFixture::s("b")) };
		EXPECT_EQ(set.size(), 2u);
	}

	TYPED_TEST(regex_equality_tests, deserialized_and_moved) {
		using regex_type = typename TestFixture::regex_type;
		const regex_type expression(TestFixture::s("a+"));
		const auto loaded = regex_type::deserialize(expression.serialize().value()).value();
		ASSERT_EQ(loaded.size(), 1u);
		EXPECT_TRUE(loaded[0].get_pattern().empty()) << "PCRE2 does not keep the text";
		EXPECT_NE(loaded[0], expression);
		const regex_type copy = loaded[0]; // NOLINT(performance-unnecessary-copy-initialization): a copy is compared
		EXPECT_EQ(copy, loaded[0]) << "a copy shares the compiled pattern";
		EXPECT_EQ(copy.get_hash(), loaded[0].get_hash());

		regex_type moved(TestFixture::s("b"));
		regex_type moved_too(TestFixture::s("c"));
		const regex_type other	   = std::move(moved);
		const regex_type other_too = std::move(moved_too);
		// NOLINTBEGIN(bugprone-use-after-move,clang-analyzer-cplusplus.Move): moved regexes are compared
		const bool moved_equal	   = moved == moved_too;
		const bool moved_differs   = moved != other;
		const size_t moved_hash	   = moved.get_hash();
		const bool moved_empty	   = moved.get_pattern().empty();
		// NOLINTEND(bugprone-use-after-move,clang-analyzer-cplusplus.Move)
		EXPECT_TRUE(moved_equal);
		EXPECT_TRUE(moved_differs);
		EXPECT_EQ(moved_hash, 0u);
		EXPECT_TRUE(moved_empty);
		EXPECT_NE(other, other_too);
	}
} // namespace pcre2cpp::test
