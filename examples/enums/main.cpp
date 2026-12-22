// Names of the values of enums, every flag of a set and every value of an enum with consecutive values.
// Output:
// error: NoMatch
// options: Caseless UTF
// newlines: Cr Lf CrLf Any AnyCrLf Nul
// 100: UNKNOWN
#include <pcre2cpp/pcre2cpp.hpp>

#include <cstdint>
#include <iostream>

int main() {
	const pcre2cpp::compile_options options = pcre2cpp::compile_options_bits::Caseless | pcre2cpp::compile_options_bits::UTF;
	const pcre2cpp::regex expression("abc", options);

	pcre2cpp::match_result result;
	static_cast<void>(expression.match("xyz", result));
	std::cout << "error: " << to_string(result.get_error_code()) << '\n';

	std::cout << "options:";
		for (uint32_t bit = 1; bit != 0; bit <<= 1u) {
			const auto option = static_cast<pcre2cpp::compile_options_bits>(bit);
				if (options.contains(option)) { std::cout << ' ' << to_string(option); }
		}
	std::cout << "\nnewlines:";
		for (auto i = static_cast<int>(pcre2cpp::newline_type::MinNum); i <= static_cast<int>(pcre2cpp::newline_type::MaxNum);
		  ++i) {
			std::cout << ' ' << to_string(static_cast<pcre2cpp::newline_type>(i));
		}
	std::cout << "\n100: " << to_string(static_cast<pcre2cpp::newline_type>(100)) << '\n';
	return 0;
}
