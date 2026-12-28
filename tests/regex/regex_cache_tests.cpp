// The cache compiles every pattern once, keeps the most recently used patterns and can be used by many threads.
#include <pch.hpp>

#include <atomic>
#include <optional>
#include <string>
#include <string_view>
#include <thread>
#include <type_traits>
#include <vector>

namespace pcre2cpp::test {
	static_assert(!std::is_copy_constructible_v<regex_cache> && !std::is_move_constructible_v<regex_cache>);

	template<class T>
	class regex_cache_tests : public ::testing::Test {
	protected:
		static constexpr utf_type utf = T::value;
		using cache_type			  = basic_regex_cache<utf>;
		using regex_type			  = basic_regex<utf>;

		/// @brief Number of compilations of patterns with groups (the recursion guard is called while compiling).
		std::atomic<size_t> compiles { 0 };

		[[nodiscard]] static string_t<utf> s(const std::string_view ascii) { return str<utf>(ascii); }

		/// @brief Compile context which counts the compilations.
		compile_context counting_context;

		regex_cache_tests() {
			counting_context.set_recursion_guard([this](uint32_t) -> bool {
				++compiles;
				return true;
			});
		}
	};

	TYPED_TEST_SUITE(regex_cache_tests, all_utf_types, utf_type_names);

	TYPED_TEST(regex_cache_tests, compiles_a_pattern_once) {
		typename TestFixture::cache_type cache(8, this->counting_context);
		const auto first	  = cache.get(TestFixture::s("(a+)"));
		const size_t compiles = this->compiles.load();
		EXPECT_GT(compiles, 0u);
		const auto second = cache.get(TestFixture::s("(a+)"));
		EXPECT_EQ(this->compiles.load(), compiles) << "the second regex is a copy of the cached one";
		EXPECT_EQ(first, second);
		EXPECT_TRUE(second.match(TestFixture::s("baa")));
		EXPECT_EQ(cache.size(), 1u);

		// other compile options are another pattern
		EXPECT_TRUE(cache.get(TestFixture::s("(a+)"), compile_options_bits::Caseless).match(TestFixture::s("A")));
		EXPECT_EQ(cache.size(), 2u);
		EXPECT_EQ(cache.get_capacity(), 8u);
	}

	TYPED_TEST(regex_cache_tests, removes_the_least_recently_used_pattern) {
		typename TestFixture::cache_type cache(2, this->counting_context);
		static_cast<void>(cache.get(TestFixture::s("(a)")));
		static_cast<void>(cache.get(TestFixture::s("(b)")));
		static_cast<void>(cache.get(TestFixture::s("(a)")));
		static_cast<void>(cache.get(TestFixture::s("(c)"))); // removes (b)
		EXPECT_EQ(cache.size(), 2u);
		const size_t compiles = this->compiles.load();
		static_cast<void>(cache.get(TestFixture::s("(a)")));
		EXPECT_EQ(this->compiles.load(), compiles) << "(a) was used recently";
		static_cast<void>(cache.get(TestFixture::s("(b)")));
		EXPECT_GT(this->compiles.load(), compiles) << "(b) was removed";

		cache.set_capacity(1);
		EXPECT_EQ(cache.size(), 1u);
		cache.clear();
		EXPECT_EQ(cache.size(), 0u);
		cache.set_capacity(0);
		EXPECT_TRUE(cache.get(TestFixture::s("x")).match(TestFixture::s("x")));
		EXPECT_EQ(cache.size(), 0u) << "nothing is kept without capacity";
	}

	TYPED_TEST(regex_cache_tests, jit_and_own_settings_of_copies) {
		typename TestFixture::cache_type cache(4, jit_options_bits::Complete);
		auto expression = cache.get(TestFixture::s("\\d+"));
		EXPECT_EQ(expression.is_jit_compiled(), is_jit_available());
		// the match context of a copy does not change the cached regex
		expression.set_match_context(basic_match_context<TestFixture::utf>().set_match_limit(1));
		EXPECT_NE(expression.get_match_context(), nullptr);
		EXPECT_EQ(cache.get(TestFixture::s("\\d+")).get_match_context(), nullptr);
		EXPECT_EQ(typename TestFixture::cache_type().get_capacity(), TestFixture::cache_type::default_capacity);
	}

	TYPED_TEST(regex_cache_tests, invalid_pattern_is_not_kept) {
		typename TestFixture::cache_type cache;
		std::optional<typename TestFixture::regex_type> expression;
		PCRE2CPP_EXPECT_MISUSE(expression.emplace(cache.get(TestFixture::s("(a"))),
		  "Failed to compile pattern \"(a\": error at 2 missing closing parenthesis");
		ASSERT_TRUE(expression.has_value());
		EXPECT_FALSE(expression->is_valid());
		EXPECT_EQ(cache.size(), 0u);
	}

	TYPED_TEST(regex_cache_tests, try_get_does_not_report_errors) {
		typename TestFixture::cache_type cache;
		EXPECT_EQ(capture_stderr([&]() -> void {
			const auto wrong = cache.try_get(TestFixture::s("(a"));
			ASSERT_FALSE(wrong.has_value());
			EXPECT_EQ(wrong.error().offset, 2u);
		}),
		  "");
		EXPECT_EQ(cache.size(), 0u);
		EXPECT_TRUE(cache.try_get(TestFixture::s("a")).has_value());
		EXPECT_EQ(cache.size(), 1u);
	}

	TYPED_TEST(regex_cache_tests, many_threads) {
		typename TestFixture::cache_type cache(4);
		std::atomic<size_t> failures { 0 };
		std::vector<std::thread> threads;
			for (size_t thread = 0; thread != 4; ++thread) {
				threads.emplace_back([&]() -> void {
					for (size_t i = 0; i != 200; ++i) {
						const std::string pattern = "x" + std::to_string(i % 6);
							if (!cache.get(TestFixture::s(pattern)).match(TestFixture::s("a" + pattern))) { ++failures; }
					}
				});
			}
			for (std::thread& thread : threads) { thread.join(); }
		EXPECT_EQ(failures.load(), 0u);
		EXPECT_EQ(cache.size(), 4u);
	}
} // namespace pcre2cpp::test
