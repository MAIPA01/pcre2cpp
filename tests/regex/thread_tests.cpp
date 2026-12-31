// A regex has no state of matching: one regex is used by many threads at the same time, a nested match in a callout
// gets its own match data.
#include <pch.hpp>

#include <atomic>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

namespace pcre2cpp::test {
	template<class T>
	class thread_tests : public ::testing::Test {
	protected:
		static constexpr utf_type utf = T::value;
		using regex_type			  = basic_regex<utf>;
		using result_type			  = basic_match_result<utf>;
		using string_type			  = string_t<utf>;

		[[nodiscard]] static string_type s(const std::string_view ascii) { return str<utf>(ascii); }
	};

	TYPED_TEST_SUITE(thread_tests, all_utf_types, utf_type_names);

	TYPED_TEST(thread_tests, one_regex_in_many_threads) {
		typename TestFixture::regex_type expression(TestFixture::s("(\\w+)@(\\w+)"));
		static_cast<void>(expression.jit_compile(jit_options_bits::Complete));
		const auto subject = TestFixture::s("a@b, cc@dd, eee@fff");
		std::atomic<size_t> failures { 0 };
		std::vector<std::thread> threads;
			for (size_t thread = 0; thread != 4; ++thread) {
				threads.emplace_back([&]() -> void {
					for (size_t i = 0; i != 200; ++i) {
						typename TestFixture::result_type result;
						std::vector<typename TestFixture::result_type> all;
						const bool ok =
						  expression.match(subject, result, 3) && result.get_sub_result_value(1) == TestFixture::s("dd") &&
						  expression.match_all(subject, all) && all.size() == 3 &&
						  expression.match(subject, 0, match_options_bits::NoJIT) && expression.dfa_match(subject, 4) &&
						  !expression.dfa_match(subject, 18) &&
						  expression.substitute(subject, TestFixture::s("$2"), 0, substitute_options_bits::Global)->value ==
							TestFixture::s("b, dd, fff");
							if (!ok) { ++failures; }
					}
				});
			}
			for (std::thread& thread : threads) { thread.join(); }
		EXPECT_EQ(failures.load(), 0u);
	}

	TEST(thread_object, is_destroyed_with_the_thread) {
		static std::atomic<size_t> destroyed { 0 };

		struct object {
			bool used = false;

			~object() { ++destroyed; }
		};

		std::thread([]() -> void { utils::thread_object<object>().used = true; }).join();
		EXPECT_EQ(destroyed.load(), 1u);
	}

	TYPED_TEST(thread_tests, exceptions_of_callouts_stay_in_their_threads) {
		// the callout throws for odd digits: every thread gets only the exceptions of its own searches
		typename TestFixture::regex_type expression(TestFixture::s("(\\d)(?C1)"));
		basic_match_context<TestFixture::utf> context;
		context.set_callout([](const basic_callout_block<TestFixture::utf>& block) -> int {
			if ((block.get_subject()[block.get_current_position() - 1] - '0') % 2 != 0) { throw std::runtime_error("odd"); }
		return 0;
		});
		expression.set_match_context(context);
		std::atomic<size_t> failures { 0 };
		std::vector<std::thread> threads;
			for (size_t thread = 0; thread != 4; ++thread) {
				threads.emplace_back([&, thread]() -> void {
					const auto subject = TestFixture::s(std::string(1, static_cast<char>('0' + thread)));
					const bool odd	   = thread % 2 != 0;
						for (size_t i = 0; i != 100; ++i) {
							bool thrown = false;
							bool found	= false;
								try {
									found = expression.match(subject) && expression.dfa_match(subject);
								}
								catch (const std::runtime_error&) {
									thrown = true;
								}
								if (thrown != odd || found == odd) { ++failures; }
						}
				});
			}
			for (std::thread& thread : threads) { thread.join(); }
		EXPECT_EQ(failures.load(), 0u);
	}

	TYPED_TEST(thread_tests, nested_match_in_a_callout) {
		typename TestFixture::regex_type outer(TestFixture::s("(\\d)(?C1)"));
		const typename TestFixture::regex_type inner(TestFixture::s("x+"));
		const auto inner_text = TestFixture::s("axxb");
		basic_match_context<TestFixture::utf> context;
		size_t nested = 0;
		context.set_callout([&](const auto&) -> int {
			typename TestFixture::result_type result;
				if (inner.match(inner_text, result) && result.get_result_size() == 2) { ++nested; }
			return 0;
		});
		outer.set_match_context(context);
		typename TestFixture::result_type result;
		ASSERT_TRUE(outer.match(text<TestFixture::utf>("a7"), result));
		EXPECT_EQ(result.get_sub_result_value(0), TestFixture::s("7")) << "the nested match has its own match data";
		EXPECT_EQ(nested, 1u);
	}

	TYPED_TEST(thread_tests, jit_stacks_of_the_threads) {
		typename TestFixture::regex_type expression(TestFixture::s("(a|b)*c"));
		static_cast<void>(expression.jit_compile());
		basic_match_context<TestFixture::utf> context;
		context.set_jit_stack(32 * 1024, 512 * 1024);
		expression.set_match_context(context);
		const auto subject = TestFixture::s(std::string(2000, 'a') + "c");
		std::atomic<size_t> failures { 0 };
		std::vector<std::thread> threads;
			for (size_t thread = 0; thread != 4; ++thread) {
				threads.emplace_back([&]() -> void {
					for (size_t i = 0; i != 50; ++i) {
							if (!expression.match(subject)) { ++failures; }
					}
				release_thread_match_data();
				});
			}
			for (std::thread& thread : threads) { thread.join(); }
		EXPECT_EQ(failures.load(), 0u);
	}

	TYPED_TEST(thread_tests, release_during_a_search) {
		typename TestFixture::regex_type expression(TestFixture::s("(\\d)(?C1)"));
		static_cast<void>(expression.jit_compile());
		basic_match_context<TestFixture::utf> context;
		context.set_jit_stack(32 * 1024, 64 * 1024).set_callout([&](const auto&) -> int {
			// a nested search with the same JIT stack settings, then a release in the middle of the search
			const typename TestFixture::regex_type inner(TestFixture::s("x"));
			const bool found = inner.match(TestFixture::s("x"));
			release_thread_match_data();
			return found ? 0 : 1;
		});
		expression.set_match_context(context);
		typename TestFixture::result_type result;
		ASSERT_TRUE(expression.match(text<TestFixture::utf>("a7"), result));
		EXPECT_EQ(result.get_sub_result_value(0), TestFixture::s("7")) << "the match data was kept until the end";
		EXPECT_EQ(TestFixture::regex_type::get_thread_heap_frames_size(), 0u) << "freed after the search";
		EXPECT_TRUE(expression.match(text<TestFixture::utf>("5")));
		release_thread_match_data();
		release_thread_match_data();
	}
} // namespace pcre2cpp::test
