// the whole library without exceptions (-fno-exceptions), GoogleTest needs them, so it is a program without it
#include <pcre2cpp/pcre2cpp.hpp>

#include <cstddef>
#include <cstdlib>
#include <memory>
#include <string>
#include <string_view>

namespace {
	void require(const bool condition) {
			if (!condition) { std::abort(); }
	}

	template<pcre2cpp::utf_type Utf>
	void check() {
		using regex_type  = pcre2cpp::basic_regex<Utf>;
		using char_type	  = typename regex_type::string_type::value_type;
		using string_type = typename regex_type::string_type;

		const auto str	  = [](const std::string_view ascii) -> string_type { return string_type(ascii.begin(), ascii.end()); };

		// the functions called by PCRE2: allocator, recursion guard and callouts
		pcre2cpp::compile_context compile_context;
		compile_context.set_general_context(pcre2cpp::general_context(pcre2cpp::allocator::of<std::allocator<char>>()))
		  .set_recursion_guard([](const size_t depth) -> bool { return depth < 2; });
		require(!pcre2cpp::is_pattern_valid<Utf>(str("(((a)))"), pcre2cpp::compile_options_bits::None, compile_context));

		regex_type regex(str("(\\w)(?C1)(\\d)"), pcre2cpp::compile_options_bits::None, compile_context);
		require(regex.is_valid() && !regex_type::try_compile(str("(")).has_value());
		int callouts = 0;
		pcre2cpp::basic_match_context<Utf> match_context;
		match_context.set_jit_stack(32 * 1024, 64 * 1024).set_callout([&callouts](const auto&) -> int {
			++callouts;
			return 0;
		});
		regex.set_match_context(match_context);

		const string_type text = str("a1 b2");
		typename regex_type::match_result_type result;
		require(regex.match(text, result) && result.get_result_value() == str("a1") && callouts != 0);
		require(regex.get_callouts().size() == 1);
		require(regex.replace(text, [](const auto& match) -> string_type {
			return string_type(match.get_sub_result_value(1)) + char_type('-');
		}) == str("1- 2-"));
		require(regex_type::deserialize(regex.serialize()).size() == 1);
		require(pcre2cpp::convert_pattern<Utf>(str("*.txt"), pcre2cpp::convert_options_bits::Glob).has_result());
		pcre2cpp::release_thread_match_data();
	}
} // namespace

int main() {
	pcre2cpp::utils::for_each_utf([](const auto utf) -> void { check<decltype(utf)::value>(); });
	return 0;
}
