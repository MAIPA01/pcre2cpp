// general_context: custom allocation of every memory block of PCRE2 used by a regex, its lifetime and failures.
#include <pch.hpp>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <memory>
#include <memory_resource>
#include <new>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <type_traits>
#include <vector>

namespace pcre2cpp::test {
	static_assert(utils::allocator_functions<std::allocator<char>>::blocks(0) == 1);
	static_assert(utils::allocator_functions<std::allocator<char>>::blocks(sizeof(std::max_align_t) + 1) == 2);
	static_assert(utils::allocator_functions<std::allocator<char>>::blocks(std::numeric_limits<size_t>::max()) ==
					(std::numeric_limits<size_t>::max() / sizeof(std::max_align_t)) + 1,
	  "no overflow");

	/// @brief Allocator which counts its blocks (raw functions with user data).
	struct counting_allocator {
		/// @brief Live blocks with their sizes.
		std::map<void*, size_t> blocks;
		/// @brief Number of allocations.
		size_t allocations = 0;
		/// @brief Number of blocks freed with a wrong size.
		size_t wrong_sizes = 0;
		/// @brief Allocations fail when true.
		bool fail		   = false;

		static void* allocate(void* const user_data, const size_t size) {
			auto* const self = static_cast<counting_allocator*>(user_data);
				if (self->fail) { return nullptr; }
			void* const pointer	  = ::operator new(size);
			self->blocks[pointer] = size;
			++self->allocations;
			return pointer;
		}

		static void deallocate(void* const user_data, void* const pointer, const size_t size) {
			auto* const self = static_cast<counting_allocator*>(user_data);
				if (self->blocks[pointer] != size) { ++self->wrong_sizes; }
			self->blocks.erase(pointer);
			::operator delete(pointer);
		}

		[[nodiscard]] general_context make_context() {
			return general_context(pcre2cpp::allocator(&allocate, &deallocate, this));
		}
	};

	/// @brief Raw allocate function which always fails.
	void* allocate_nothing(void* /*user_data*/, size_t /*size*/) { return nullptr; }

	/// @brief Raw deallocate function which does nothing.
	void deallocate_nothing(void* /*user_data*/, void* /*pointer*/, size_t /*size*/) {}

	/// @brief Allocator which gives a number of blocks and then fails or throws.
	struct limited_allocator {
		/// @brief Blocks which can still be allocated.
		size_t remaining = 0;
		/// @brief Live blocks.
		size_t live		 = 0;
		/// @brief Throws instead of returning nullptr.
		bool throws		 = false;

		static void* allocate(void* const user_data, const size_t size) {
			auto* const self = static_cast<limited_allocator*>(user_data);
				if (self->remaining == 0) {
						if (self->throws) { throw std::bad_alloc(); }
					return nullptr;
				}
			--self->remaining;
			++self->live;
			return ::operator new(size);
		}

		static void deallocate(void* const user_data, void* const pointer, size_t /*size*/) {
			--static_cast<limited_allocator*>(user_data)->live;
			::operator delete(pointer);
		}

		[[nodiscard]] pcre2cpp::allocator functions() noexcept { return { &allocate, &deallocate, this }; }
	};

	template<class T>
	class general_context_tests : public ::testing::Test {
	protected:
		static constexpr utf_type utf = T::value;
		using regex_type			  = basic_regex<utf>;
		using result_type			  = basic_match_result<utf>;
		using string_type			  = string_t<utf>;

		[[nodiscard]] static string_type s(const std::string_view ascii) { return str<utf>(ascii); }
	};

	TYPED_TEST_SUITE(general_context_tests, all_utf_types, utf_type_names);

	TEST(general_context, default_uses_the_allocator_of_pcre2) {
		const general_context context;
		EXPECT_TRUE(context.is_default());
		EXPECT_EQ(context.get_native<default_utf_type>(), nullptr);
		EXPECT_EQ(context, general_context());
	}

	TEST(general_context, copies_share_the_allocator) {
		counting_allocator allocator;
		const general_context context = allocator.make_context();
		const general_context copy	  = context; // NOLINT(performance-unnecessary-copy-initialization): the copy is tested
		EXPECT_FALSE(context.is_default());
		EXPECT_NE(context.get_native<default_utf_type>(), nullptr);
		EXPECT_EQ(copy, context);
		EXPECT_NE(copy, allocator.make_context());
	}

	TYPED_TEST(general_context_tests, every_block_of_a_regex_uses_the_allocator) {
		counting_allocator allocator;
		{
			compile_context compile;
			compile.set_general_context(allocator.make_context());
			typename TestFixture::regex_type expression(TestFixture::s("(a+)(?C1)"), compile_options_bits::None, compile);
			ASSERT_TRUE(expression.is_valid());
			const size_t after_compile = allocator.allocations;
			EXPECT_GT(after_compile, 0u);

			basic_match_context<TestFixture::utf> context;
			context.set_jit_stack(32 * 1024, 64 * 1024).set_callout([](const auto&) -> int { return 0; });
			expression.set_match_context(context);
			static_cast<void>(expression.jit_compile());
			const auto subject = TestFixture::s("baa");
			typename TestFixture::result_type result;
			EXPECT_TRUE(expression.match(subject, result));
			EXPECT_EQ(result.get_result_value(), TestFixture::s("aa"));
			EXPECT_TRUE(expression.dfa_match(subject));
			const auto copy = expression;
			EXPECT_TRUE(copy.match(subject));
			EXPECT_GT(allocator.allocations, after_compile);
			EXPECT_FALSE(allocator.blocks.empty());
		}
		EXPECT_TRUE(allocator.blocks.empty()) << "every block is freed";
		EXPECT_EQ(allocator.wrong_sizes, 0u) << "every block is freed with its size";
	}

	TYPED_TEST(general_context_tests, allocator_lives_while_patterns_exist) {
		counting_allocator allocator;
		std::unique_ptr<typename TestFixture::regex_type> expression;
		{
			compile_context compile;
			compile.set_general_context(allocator.make_context());
			expression =
			  std::make_unique<typename TestFixture::regex_type>(TestFixture::s("a"), compile_options_bits::None, compile);
		}
		EXPECT_TRUE(expression->match(TestFixture::s("a")));
		expression.reset();
		EXPECT_TRUE(allocator.blocks.empty());
	}

	TYPED_TEST(general_context_tests, assignments_free_memory_in_order) {
		counting_allocator allocator;
		{
			compile_context compile;
			compile.set_general_context(allocator.make_context());
			// the native contexts of PCRE2 are allocated by the allocator too
			const size_t context_blocks = allocator.blocks.size();
			auto expression =
			  std::make_unique<typename TestFixture::regex_type>(TestFixture::s("a+"), compile_options_bits::None, compile);
			EXPECT_TRUE(expression->dfa_match(TestFixture::s("aa")));
			typename TestFixture::regex_type plain(TestFixture::s("b"));
			EXPECT_TRUE(plain.dfa_match(TestFixture::s("b")));
			// the last owner of the allocator is replaced: its memory is freed before the allocator
			plain = *expression;
			EXPECT_TRUE(plain.dfa_match(TestFixture::s("a")));
			expression.reset();
			plain = typename TestFixture::regex_type(TestFixture::s("c"));
			EXPECT_EQ(allocator.blocks.size(), context_blocks);
			plain = typename TestFixture::regex_type(TestFixture::s("d"), compile_options_bits::None, compile);
			EXPECT_TRUE(plain.dfa_match(TestFixture::s("d")));
			plain = typename TestFixture::regex_type(TestFixture::s("e"));
		}
		EXPECT_TRUE(allocator.blocks.empty());
	}

	TYPED_TEST(general_context_tests, failed_allocation_is_a_compile_error) {
		counting_allocator allocator;
		compile_context compile;
		compile.set_general_context(allocator.make_context());
		allocator.fail = true;
		EXPECT_FALSE(is_pattern_valid<TestFixture::utf>(TestFixture::s("a"), compile_options_bits::None, compile));
	}

	TYPED_TEST(general_context_tests, exception_of_allocator_is_rethrown) {
		// the first allocations (the contexts of PCRE2) succeed, the next ones throw
		limited_allocator allocator { native_contexts, 0, true };
		{
			compile_context compile;
			compile.set_general_context(general_context(allocator.functions()));
			using regex_type = typename TestFixture::regex_type;
			const auto none	 = compile_options_bits::None;
			EXPECT_THROW(static_cast<void>(is_pattern_valid<TestFixture::utf>(TestFixture::s("a"), none, compile)),
			  std::bad_alloc);
			EXPECT_THROW(static_cast<void>(regex_type(TestFixture::s("a"), none, compile)), std::bad_alloc);
			EXPECT_THROW(static_cast<void>(regex_type::try_compile(TestFixture::s("a"), none, compile)), std::bad_alloc);

			// every other function which allocates, the regex and the results stay valid
			allocator.remaining = 1000;
			regex_type expression(TestFixture::s("(a)"), none, compile);
			const auto subject = text<TestFixture::utf>("baa");
			basic_dfa_match_result<TestFixture::utf> dfa;
			typename TestFixture::result_type result;
			ASSERT_TRUE(expression.match(subject, result));
			const std::vector<uint8_t> bytes = expression.serialize().value();
			std::vector<typename TestFixture::result_type> all;
			allocator.remaining = 0;
			EXPECT_THROW(static_cast<void>(expression.match(subject)), std::bad_alloc);
			EXPECT_THROW(expression.match(subject, result), std::bad_alloc);
			EXPECT_THROW(expression.match_all(subject, all), std::bad_alloc);
			auto range = expression.matches(subject);
			EXPECT_THROW(static_cast<void>(range.begin()), std::bad_alloc);
			EXPECT_EQ(range.begin(), range.end()) << "an exception ends the range";
			EXPECT_THROW(expression.dfa_match(subject, dfa), std::bad_alloc);
			EXPECT_THROW(static_cast<void>(expression.substitute(subject, TestFixture::s("b"))), std::bad_alloc);
			EXPECT_THROW(static_cast<void>(expression.jit_compile()), std::bad_alloc);
			EXPECT_THROW(expression.set_match_context(basic_match_context<TestFixture::utf>()), std::bad_alloc);
			EXPECT_THROW(static_cast<void>(expression.serialize()), std::bad_alloc);
			EXPECT_THROW(static_cast<void>(regex_type::deserialize(bytes, compile.get_general_context())), std::bad_alloc);
			EXPECT_THROW(static_cast<void>(character_tables::from_current_locale(compile.get_general_context())), std::bad_alloc);
			convert_context convert;
			convert.set_general_context(compile.get_general_context());
			EXPECT_THROW(static_cast<void>(convert_pattern<TestFixture::utf>(TestFixture::s("*"), convert_options_bits::Glob,
						   convert)),
			  std::bad_alloc);
			allocator.remaining = 1; // the context of the conversion, then the converted pattern fails
			EXPECT_THROW(static_cast<void>(convert_pattern<TestFixture::utf>(TestFixture::s("*"), convert_options_bits::Glob,
						   convert)),
			  std::bad_alloc);

			// the exception is not kept after it was rethrown
			EXPECT_EQ(result.get_result_value(), TestFixture::s("a"));
			allocator.remaining = 1000;
			EXPECT_TRUE(expression.match(subject));
			EXPECT_TRUE(expression.match_all(subject, all));
			EXPECT_EQ(all.size(), 2u);
		}
		EXPECT_EQ(allocator.live, 0u);
	}

	// an exception is kept for the thread which threw it, a nested call rethrows its own one
	TYPED_TEST(general_context_tests, exceptions_of_threads_and_nested_calls) {
		const auto subject = text<TestFixture::utf>("ab");
		std::atomic<size_t> failures { 0 };
		const auto search = [&](const size_t number) -> void {
			typename TestFixture::regex_type expression(TestFixture::s("a(?C1)b"));
			const typename TestFixture::regex_type inner(TestFixture::s("b"));
			basic_match_context<TestFixture::utf> context;
			context.set_callout([&](const auto&) -> int {
				limited_allocator allocator { native_contexts, 0, true };
				compile_context compile;
				compile.set_general_context(general_context(allocator.functions()));
					try {
						static_cast<void>(inner.match(subject));
						static_cast<void>(is_pattern_valid<TestFixture::utf>(TestFixture::s("a"), compile_options_bits::None,
						  compile));
					}
					catch (const std::bad_alloc&) {
						throw std::runtime_error(std::to_string(number));
					}
				return 0;
			});
			expression.set_match_context(context);
				for (size_t i = 0; i != 100; ++i) {
						try {
							static_cast<void>(expression.match(subject));
							++failures;
						}
						catch (const std::runtime_error& exception) {
								if (exception.what() != std::to_string(number)) { ++failures; }
						}
				}
		};
		std::vector<std::thread> threads;
			for (size_t thread = 0; thread != 4; ++thread) { threads.emplace_back(search, thread); }
			for (std::thread& thread : threads) { thread.join(); }
		EXPECT_EQ(failures.load(), 0u);
	}

	TEST(general_context, allocator_which_cannot_allocate_the_contexts) {
		EXPECT_THROW(general_context(pcre2cpp::allocator(&allocate_nothing, &deallocate_nothing)), std::bad_alloc);

			// only some contexts are created: the created ones are freed
			for (size_t allowed = 1; allowed < native_contexts; ++allowed) {
				limited_allocator allocator { allowed, 0, false };
				EXPECT_THROW(static_cast<void>(general_context(allocator.functions())), std::bad_alloc) << allowed;
				EXPECT_EQ(allocator.live, 0u) << allowed;
			}
	}

	TYPED_TEST(general_context_tests, standard_allocators) {
		allocation_counters counters;
		{
			counting_std_allocator<int> standard(&counters);
			compile_context compile;
			compile.set_general_context(general_context(pcre2cpp::allocator(standard)));
			const typename TestFixture::regex_type expression(TestFixture::s("(b+)"), compile_options_bits::None, compile);
			EXPECT_GT(counters.live, 0u);
			typename TestFixture::result_type result;
			EXPECT_TRUE(expression.match(text<TestFixture::utf>("abb"), result));
			EXPECT_EQ(result.get_sub_result_value(0), TestFixture::s("bb"));
		}
		EXPECT_EQ(counters.live, 0u) << "every block is freed with its size";

		compile_context compile;
		compile.set_general_context(general_context(pcre2cpp::allocator::of<std::allocator<char>>()));
		EXPECT_TRUE(
		  typename TestFixture::regex_type(TestFixture::s("a"), compile_options_bits::None, compile).match(TestFixture::s("a"))
		);

		// the allocator has to outlive the context which uses it
		std::pmr::unsynchronized_pool_resource pool;
		std::pmr::polymorphic_allocator<std::byte> polymorphic(&pool);
		compile_context pooled;
		pooled.set_general_context(general_context(pcre2cpp::allocator(polymorphic)));
		const typename TestFixture::regex_type expression(TestFixture::s("c"), compile_options_bits::None, pooled);
		EXPECT_TRUE(expression.match(TestFixture::s("c")));
	}

	TEST(general_context, allocator_adapters) {
		using standard = std::allocator<char>;
		static_assert(std::is_constructible_v<pcre2cpp::allocator, standard&>);
		static_assert(!std::is_constructible_v<pcre2cpp::allocator, standard>, "a temporary allocator is deleted");
		static_assert(!std::is_constructible_v<pcre2cpp::allocator, int&>);
#if _PCRE2CPP_HAS_CXX20
		static_assert(standard_allocator<standard>);
		static_assert(!standard_allocator<int>);
#endif
		allocation_counters counters;
		counting_std_allocator<char> counting(&counters);
		const pcre2cpp::allocator functions(counting);
		EXPECT_EQ(functions.user_data(), &counting);
		EXPECT_EQ(functions, pcre2cpp::allocator(counting));
		EXPECT_NE(functions, pcre2cpp::allocator::of<standard>());
		EXPECT_EQ(pcre2cpp::allocator::of<standard>().user_data(), nullptr);
		void* const block = functions.allocate(3);
		EXPECT_EQ(counters.live, sizeof(std::max_align_t));
		functions.deallocate(block, 3);
		EXPECT_EQ(counters.live, 0u);

		const general_context context(functions);
		ASSERT_NE(context.get_allocator(), nullptr);
		EXPECT_EQ(*context.get_allocator(), functions);
		EXPECT_EQ(general_context().get_allocator(), nullptr);
	}

	TYPED_TEST(general_context_tests, serialization_with_allocator) {
		counting_allocator allocator;
		{
			const auto context = allocator.make_context();
			const std::vector<typename TestFixture::regex_type> regexes {
				typename TestFixture::regex_type(TestFixture::s("(?<d>\\d)"))
			};
			const auto bytes = TestFixture::regex_type::serialize(regexes, context).value();
			ASSERT_FALSE(bytes.empty());
			const size_t after_serialize = allocator.allocations;
			EXPECT_GT(after_serialize, 0u);
			const auto loaded = TestFixture::regex_type::deserialize(bytes, context).value();
			ASSERT_EQ(loaded.size(), 1u);
			EXPECT_GT(allocator.allocations, after_serialize);
			EXPECT_TRUE(loaded[0].match(TestFixture::s("7")));
		}
		EXPECT_TRUE(allocator.blocks.empty());
	}

	TEST(general_context, jit_free_unused_memory) {
		counting_allocator allocator;
		jit_free_unused_memory();
		jit_free_unused_memory(allocator.make_context());
		SUCCEED();
	}
} // namespace pcre2cpp::test

namespace pcre2cpp::test {
	// with a custom allocator every search allocates its match data: a failed allocation is error_codes::NoMemory
	TYPED_TEST(general_context_tests, failed_allocation_of_a_search) {
		counting_allocator allocator;
		compile_context compile;
		compile.set_general_context(allocator.make_context());
		typename TestFixture::regex_type expression(TestFixture::s("(a)"), compile_options_bits::None, compile);
		ASSERT_TRUE(expression.is_valid());
		const auto subject = text<TestFixture::utf>("aa");
		allocator.fail	   = true;

		typename TestFixture::result_type result;
		EXPECT_FALSE(expression.match(subject, result));
		EXPECT_EQ(result.get_error_code(), error_codes::NoMemory);
		EXPECT_FALSE(expression.match(subject));
		std::vector<typename TestFixture::result_type> all;
		EXPECT_FALSE(expression.match_all(subject, all));
		auto range = expression.matches(subject);
		EXPECT_EQ(range.begin(), range.end());
		EXPECT_EQ(range.get_error_code(), error_codes::NoMemory);
		basic_dfa_match_result<TestFixture::utf> dfa;
		EXPECT_FALSE(expression.dfa_match(subject, dfa));
		EXPECT_EQ(dfa.get_error_code(), error_codes::NoMemory);
		EXPECT_EQ(expression.substitute(subject, TestFixture::s("b")).error().code, error_codes::NoMemory);

		// a match context which cannot be allocated: its limits are never ignored
		basic_match_context<TestFixture::utf> context;
		context.set_match_limit(10).set_jit_stack(32 * 1024, 64 * 1024);
		expression.set_match_context(context);
		allocator.fail = false;
		EXPECT_FALSE(expression.match(subject, result));
		EXPECT_EQ(result.get_error_code(), error_codes::NoMemory);
		EXPECT_FALSE(expression.dfa_match(subject));
		EXPECT_EQ(expression.substitute(subject, TestFixture::s("b")).error().code, error_codes::NoMemory);
		expression.set_match_context(context);
		EXPECT_TRUE(expression.match(subject));
		EXPECT_TRUE(expression.dfa_match(subject, dfa)) << "the result of a failed allocation can be used again";
	}
} // namespace pcre2cpp::test
