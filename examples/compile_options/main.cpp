// Compile options (combined with operator|) change how a pattern matches.
// Output:
// caseless: HELLO
// multiline: 2 lines start with "b"
#include <pcre2cpp/pcre2cpp.hpp>

#include <iostream>
#include <vector>

int main() {
	using pcre2cpp::compile_options_bits;

	const pcre2cpp::regex caseless("hello", compile_options_bits::Caseless);
	pcre2cpp::match_result result;
		if (caseless.match("say HELLO", result)) { std::cout << "caseless: " << result.get_result_value() << '\n'; }

	const pcre2cpp::regex multiline("^b\\w*", compile_options_bits::Multiline | compile_options_bits::UTF);
	std::vector<pcre2cpp::match_result> results;
	multiline.match_all("bob\nalice\nbill", results);
	std::cout << "multiline: " << results.size() << " lines start with \"b\"\n";
	return 0;
}
