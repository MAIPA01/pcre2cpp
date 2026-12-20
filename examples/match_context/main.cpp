// Limits of matching: a pattern with catastrophic backtracking stops at the match limit.
// Output:
// error: match limit exceeded
// matched with the limit: aaab
#include <pcre2cpp/pcre2cpp.hpp>

#include <iostream>
#include <string>

int main() {
	pcre2cpp::regex expression("(a+)+b", pcre2cpp::compile_options_bits::NoStartOptimize);

	pcre2cpp::match_context context;
	context.set_match_limit(10'000);
	expression.set_match_context(context);

	// the result refers to the text, so the text is a variable (not a temporary string)
	const std::string text = std::string(30, 'a') + "c";
	pcre2cpp::match_result result;
		if (!expression.match(text, result)) { std::cout << "error: " << result.get_error_message() << '\n'; }
		if (expression.match("aaab", result)) { std::cout << "matched with the limit: " << result.get_result_value() << '\n'; }
	return 0;
}
