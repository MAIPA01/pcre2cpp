// basic_regex::serialize and deserialize: saving compiled patterns and loading them without compiling.
#include <pch.hpp>

#include <cstdint>
#include <optional>
#if _PCRE2CPP_HAS_CXX20
#include <span>
#endif
#include <string>
#include <string_view>
#include <vector>

namespace pcre2cpp::test {
	template<class T>
	class serialization_tests : public ::testing::Test {
	protected:
		static constexpr utf_type Utf = T::Value;
		using regex_type			  = basic_regex<Utf>;
		using result_type			  = basic_match_result<Utf>;
		using string_type			  = string_t<Utf>;

		[[nodiscard]] static regex_type make(const std::string_view pattern,
		  const compile_options opts = compile_options_bits::None) {
			return regex_type(str<Utf>(pattern), opts);
		}

		[[nodiscard]] static string_type s(const std::string_view ascii) { return str<Utf>(ascii); }
	};

	TYPED_TEST_SUITE(serialization_tests, all_utf_types, utf_type_names);

	TYPED_TEST(serialization_tests, one_pattern) {
		const std::vector<uint8_t> bytes = TestFixture::make("(?<word>[a-z]+)", compile_options_bits::Caseless).serialize();
		ASSERT_FALSE(bytes.empty());
		EXPECT_EQ(TestFixture::regex_type::get_serialized_patterns_count(bytes), 1);

		const auto regexes = TestFixture::regex_type::deserialize(bytes);
		ASSERT_EQ(regexes.size(), 1u);
		const auto& expression = regexes.front();
		EXPECT_TRUE(expression.is_valid());
		EXPECT_EQ(expression.get_sub_expressions_count(), 1u);
		typename TestFixture::result_type result;
		ASSERT_TRUE(expression.match(text<TestFixture::Utf>("12 ABc"), result));
		EXPECT_EQ(result.get_sub_result_value(TestFixture::s("word")), TestFixture::s("ABc")) << "options and names are kept";
	}

#if _PCRE2CPP_HAS_CXX20
	TYPED_TEST(serialization_tests, any_contiguous_bytes) {
		const std::vector<uint8_t> bytes = TestFixture::make("a+").serialize();
		// e.g. a part of a bigger buffer, without a copy
		std::vector<uint8_t> buffer(3, 0);
		buffer.insert(buffer.end(), bytes.begin(), bytes.end());
		const std::span<const uint8_t> part = std::span<const uint8_t>(buffer).subspan(3);
		EXPECT_EQ(TestFixture::regex_type::get_serialized_patterns_count(part), 1);
		const auto regexes = TestFixture::regex_type::deserialize(part);
		ASSERT_EQ(regexes.size(), 1u);
		EXPECT_TRUE(regexes[0].match(TestFixture::s("baa")));
	}
#endif

	TYPED_TEST(serialization_tests, many_patterns_in_order) {
		const std::vector<typename TestFixture::regex_type> regexes { TestFixture::make("a"), TestFixture::make("b+"),
			TestFixture::make("(c)(d)") };
		const auto bytes = TestFixture::regex_type::serialize(regexes);
		EXPECT_EQ(TestFixture::regex_type::get_serialized_patterns_count(bytes), 3);
		const auto loaded = TestFixture::regex_type::deserialize(bytes);
		ASSERT_EQ(loaded.size(), 3u);
		EXPECT_TRUE(loaded[0].match(text<TestFixture::Utf>("xa")));
		EXPECT_FALSE(loaded[0].match(text<TestFixture::Utf>("xb")));
		EXPECT_TRUE(loaded[1].match(text<TestFixture::Utf>("bb")));
		EXPECT_EQ(loaded[2].get_sub_expressions_count(), 2u);

		// copies of deserialized regexes and JIT
		auto copy = loaded[1];
		EXPECT_TRUE(copy.match(text<TestFixture::Utf>("b")));
			if (is_jit_available()) {
				EXPECT_TRUE(copy.jit_compile());
				EXPECT_TRUE(copy.match(text<TestFixture::Utf>("b")));
			}
	}

	TYPED_TEST(serialization_tests, empty_vector) { EXPECT_TRUE(TestFixture::regex_type::serialize({}).empty()); }

	TYPED_TEST(serialization_tests, count_of_invalid_data) {
		EXPECT_EQ(TestFixture::regex_type::get_serialized_patterns_count({}), PCRE2_ERROR_BADSERIALIZEDDATA);
		EXPECT_LT(TestFixture::regex_type::get_serialized_patterns_count(std::vector<uint8_t>(16, 0)), 0);
		std::vector<uint8_t> bytes = TestFixture::make("a").serialize();
		bytes[0] ^= 0xFFu;
		EXPECT_EQ(TestFixture::regex_type::get_serialized_patterns_count(bytes), PCRE2_ERROR_BADMAGIC);
	}

	TYPED_TEST(serialization_tests, invalid_data_is_reported) {
		std::vector<typename TestFixture::regex_type> regexes;
		std::vector<uint8_t> bytes = TestFixture::make("a").serialize();
		bytes[0] ^= 0xFFu;
		PCRE2CPP_EXPECT_MISUSE(regexes = TestFixture::regex_type::deserialize(bytes), basic_regex_exception<TestFixture::Utf>,
		  "Failed to deserialize patterns: magic number missing");
		EXPECT_TRUE(regexes.empty());
		PCRE2CPP_EXPECT_MISUSE(regexes = TestFixture::regex_type::deserialize(std::vector<uint8_t>(32, 0)),
		  basic_regex_exception<TestFixture::Utf>, "Failed to deserialize patterns");
		EXPECT_TRUE(regexes.empty());
		PCRE2CPP_EXPECT_MISUSE(regexes = TestFixture::regex_type::deserialize({}), basic_regex_exception<TestFixture::Utf>,
		  "Failed to deserialize patterns");
		EXPECT_TRUE(regexes.empty());
	}

#if _PCRE2CPP_HAS_ASSERTS
	TYPED_TEST(serialization_tests, invalid_regex_is_reported) {
		std::optional<typename TestFixture::regex_type> expression;
		static_cast<void>(capture_stderr([&]() -> void { expression.emplace(TestFixture::make("(")); }));
		ASSERT_TRUE(expression.has_value());
		std::vector<uint8_t> bytes { 1 };
		PCRE2CPP_EXPECT_MISUSE(bytes = expression->serialize(), std::exception, "Cannot serialize an invalid regex");
		EXPECT_TRUE(bytes.empty());
		bytes = { 1 };
		PCRE2CPP_EXPECT_MISUSE(bytes = TestFixture::regex_type::serialize({ *expression }), std::exception,
		  "Cannot serialize an invalid regex");
		EXPECT_TRUE(bytes.empty());

		// the other new functions of an invalid regex
		EXPECT_FALSE(expression->jit_compile());
		EXPECT_FALSE(expression->is_jit_compiled());
		EXPECT_TRUE(expression->get_callouts().empty());
		EXPECT_FALSE(expression->dfa_match(text<TestFixture::Utf>("a")));
		EXPECT_EQ(expression->substitute(TestFixture::s("a"), TestFixture::s("b")).get_error_code(), match_error_codes::Null);
	}
#endif
} // namespace pcre2cpp::test
