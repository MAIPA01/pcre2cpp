// general_context: custom allocation of every memory block of PCRE2 used by a regex, its lifetime and failures.
#include <pch.hpp>

#include <cstdlib>
#include <map>
#include <memory>
#include <new>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace pcre2cpp::test {
	/// @brief Allocator which counts its blocks.
	struct counting_allocator {
		/// @brief Live blocks with their sizes.
		std::map<void*, size_t> blocks;
		/// @brief Number of allocations.
		size_t allocations = 0;
		/// @brief Allocations fail when true.
		bool fail		   = false;

		[[nodiscard]] general_context make_context() {
			auto allocate = [this](const size_t size) -> void* {
				if (fail) { return nullptr; }
			void* const pointer = std::malloc(size); // NOLINT(cppcoreguidelines-no-malloc)
			blocks[pointer]		= size;
			++allocations;
			return pointer;
			};
			auto deallocate = [this](void* const pointer) -> void {
				blocks.erase(pointer);
				std::free(pointer); // NOLINT(cppcoreguidelines-no-malloc)
			};
			return { allocate, deallocate };
		}
	};

	template<class T>
	class general_context_tests : public ::testing::Test {
	protected:
		static constexpr utf_type Utf = T::Value;
		using regex_type			  = basic_regex<Utf>;
		using result_type			  = basic_match_result<Utf>;
		using string_type			  = string_t<Utf>;

		[[nodiscard]] static string_type s(const std::string_view ascii) { return str<Utf>(ascii); }
	};

	TYPED_TEST_SUITE(general_context_tests, all_utf_types, utf_type_names);

	TEST(general_context, default_uses_the_allocator_of_pcre2) {
		const general_context context;
		EXPECT_TRUE(context.is_default());
		EXPECT_EQ(context.get_native<DefaultUtfType>(), nullptr);
		EXPECT_EQ(context, general_context());
	}

	TEST(general_context, copies_share_the_allocator) {
		counting_allocator allocator;
		const general_context context = allocator.make_context();
		const general_context copy	  = context; // NOLINT(performance-unnecessary-copy-initialization): the copy is tested
		EXPECT_FALSE(context.is_default());
		EXPECT_NE(context.get_native<DefaultUtfType>(), nullptr);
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

			basic_match_context<TestFixture::Utf> context;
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
		EXPECT_FALSE(is_pattern_valid<TestFixture::Utf>(TestFixture::s("a"), compile_options_bits::None, compile));
	}

	TYPED_TEST(general_context_tests, exception_of_allocator_is_a_failed_allocation) {
		// the first allocations (the contexts of PCRE2) succeed, the next ones throw
		size_t allowed = _PCRE2CPP_HAS_UTF8 + _PCRE2CPP_HAS_UTF16 + _PCRE2CPP_HAS_UTF32;
		const general_context context(
		  [&allowed](const size_t size) -> void* {
			  if (allowed == 0) { throw std::bad_alloc(); }
		  --allowed;
		  return ::operator new(size);
		  },
		  [](void* const pointer) -> void { ::operator delete(pointer); }
		);
		compile_context compile;
		compile.set_general_context(context);
		EXPECT_FALSE(is_pattern_valid<TestFixture::Utf>(TestFixture::s("a"), compile_options_bits::None, compile));
	}

	TEST(general_context, allocator_which_cannot_allocate_the_contexts) {
		EXPECT_THROW(general_context([](size_t) -> void* { return nullptr; }, [](void*) -> void {}), std::bad_alloc);

		// only some contexts are created: the created ones are freed
		const size_t widths = _PCRE2CPP_HAS_UTF8 + _PCRE2CPP_HAS_UTF16 + _PCRE2CPP_HAS_UTF32;
			for (size_t allowed = 1; allowed < widths; ++allowed) {
				size_t remaining = allowed;
				size_t live		 = 0;
				auto allocate	 = [&remaining, &live](const size_t size) -> void* {
					if (remaining == 0) { return nullptr; }
				--remaining;
				++live;
				return ::operator new(size);
				};
				auto deallocate = [&live](void* const pointer) -> void {
					--live;
					::operator delete(pointer);
				};
				EXPECT_THROW(static_cast<void>(general_context(allocate, deallocate)), std::bad_alloc) << allowed;
				EXPECT_EQ(live, 0u) << allowed;
			}
	}

	TYPED_TEST(general_context_tests, serialization_with_allocator) {
		counting_allocator allocator;
		{
			const auto context = allocator.make_context();
			const std::vector<typename TestFixture::regex_type> regexes {
				typename TestFixture::regex_type(TestFixture::s("(?<d>\\d)"))
			};
			const auto bytes = TestFixture::regex_type::serialize(regexes, context);
			ASSERT_FALSE(bytes.empty());
			const size_t after_serialize = allocator.allocations;
			EXPECT_GT(after_serialize, 0u);
			const auto loaded = TestFixture::regex_type::deserialize(bytes, context);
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
