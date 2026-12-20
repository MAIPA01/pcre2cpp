// character_tables: tables of the current locale (pcre2_maketables) used by compile contexts and kept by patterns.
#include <pch.hpp>

#include <clocale>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace pcre2cpp::test {
	template<class T>
	class character_tables_tests : public ::testing::Test {
	protected:
		static constexpr utf_type Utf = T::Value;
		using regex_type			  = basic_regex<Utf>;
		using string_type			  = string_t<Utf>;

		[[nodiscard]] static string_type s(const std::string_view ascii) { return str<Utf>(ascii); }
	};

	TYPED_TEST_SUITE(character_tables_tests, all_utf_types, utf_type_names);

	TEST(character_tables, default_and_locale_tables) {
		const character_tables defaults;
		EXPECT_TRUE(defaults.is_default());
		EXPECT_EQ(defaults.data(), nullptr);

		const auto tables = character_tables::from_current_locale();
		EXPECT_FALSE(tables.is_default());
		EXPECT_NE(tables.data(), nullptr);
		const auto copy = tables; // NOLINT(performance-unnecessary-copy-initialization): the copy is tested
		EXPECT_EQ(copy, tables);
		EXPECT_NE(copy, defaults);
		EXPECT_NE(character_tables::from_current_locale(), tables) << "every call creates new tables";
	}

	TEST(character_tables, allocated_by_general_context) {
		size_t allocations = 0;
		size_t frees	   = 0;
		{
			const general_context context(
			  [&allocations](const size_t size) -> void* {
				  ++allocations;
				  return ::operator new(size);
			  },
			  [&frees](void* const pointer) -> void {
				  ++frees;
				  ::operator delete(pointer);
			  }
			);
			const auto tables = character_tables::from_current_locale(context);
			EXPECT_FALSE(tables.is_default());
		}
		EXPECT_GT(allocations, 0u);
		EXPECT_EQ(allocations, frees);
	}

	TYPED_TEST(character_tables_tests, patterns_keep_the_tables) {
		// the "C" locale: the same classes as the default tables
		const char* const previous = std::setlocale(LC_CTYPE, nullptr);
		const std::string saved	   = previous != nullptr ? previous : "C";
		std::setlocale(LC_CTYPE, "C");
		std::unique_ptr<typename TestFixture::regex_type> expression;
		{
			compile_context context;
			context.set_character_tables(character_tables::from_current_locale());
			EXPECT_FALSE(context.get_character_tables().is_default());
			expression = std::make_unique<typename TestFixture::regex_type>(TestFixture::s(R"(\w+\s\d)"),
			  compile_options_bits::Caseless, context);
		}
		std::setlocale(LC_CTYPE, saved.c_str());
		EXPECT_TRUE(expression->match(TestFixture::s("Word 1")));
		EXPECT_FALSE(expression->match(TestFixture::s("Word x")));

		// JIT copies and serialization keep the tables
		auto copy = *expression;
		static_cast<void>(copy.jit_compile());
		expression.reset();
		EXPECT_TRUE(copy.match(TestFixture::s("a 2")));
		const auto loaded = TestFixture::regex_type::deserialize(copy.serialize());
		ASSERT_EQ(loaded.size(), 1u);
		EXPECT_TRUE(loaded[0].match(TestFixture::s("a 3")));
	}

	TYPED_TEST(character_tables_tests, mixed_tables_cannot_be_serialized_together) {
		compile_context context;
		context.set_character_tables(character_tables::from_current_locale());
		const std::vector<typename TestFixture::regex_type> regexes { typename TestFixture::regex_type(TestFixture::s("a")),
			typename TestFixture::regex_type(TestFixture::s("b"), compile_options_bits::None, context) };
		std::vector<uint8_t> bytes;
		PCRE2CPP_EXPECT_MISUSE(bytes = TestFixture::regex_type::serialize(regexes), basic_regex_exception<TestFixture::Utf>,
		  "Failed to serialize patterns");
		EXPECT_TRUE(bytes.empty());
	}
} // namespace pcre2cpp::test
