// Names of the values of enums, of a set of flags and of every value of an enum.
// Output:
// error: NoMatch
// options: Caseless | UTF
// newlines: Cr Lf CrLf Any AnyCrLf Nul
// 100: UNKNOWN
#include <pcre2cpp/pcre2cpp.hpp>

#include <mstd/enums.hpp>

#include <iostream>

int main() {
	const pcre2cpp::compile_options options = pcre2cpp::compile_options_bits::Caseless | pcre2cpp::compile_options_bits::UTF;
	const pcre2cpp::regex expression("abc", options);

	pcre2cpp::match_result result;
	static_cast<void>(expression.match("xyz", result));
	std::cout << "error: " << to_string(result.get_error_code()) << '\n';

	std::cout << "options: " << options << "\nnewlines:";
		for (const auto newline : mstd::enum_range<pcre2cpp::newline_type>) { std::cout << ' ' << to_string(newline); }
	std::cout << "\n100: " << to_string(static_cast<pcre2cpp::newline_type>(100)) << '\n';
	return 0;
}
