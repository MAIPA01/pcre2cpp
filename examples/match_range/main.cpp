// Lazy ranges: every match without copies (matches), the parts between the matches (split), a replacement computed by
// a function (replace) and formatting of results with fmt.
// Output:
// key=a value=1
// key=bb value=22
// parts: [x] [y] [] [z]
// limited: [x] [y,,z]
// tokens: [1] [+] [2] [*] [3]
// replaced: a=2 bb=44
// formatted: [  bb|22]
// substituted: a=1 bb=<22>
#include <pcre2cpp/pcre2cpp.hpp>

#include <fmt/format.h>

#include <iostream>
#include <string>
#include <string_view>

int main() {
	const pcre2cpp::regex pair("(?<key>\\w+)=(?<value>\\d+)");
	const std::string text = "a=1 bb=22";

	// a match is searched when the range is advanced, the current one is read from the match data of the range
		for (const pcre2cpp::match_result& match : pair.matches(text)) {
			std::cout << "key=" << match.get_sub_result_value("key") << " value=" << match.get_sub_result_value("value") << '\n';
		}

	const pcre2cpp::regex comma(",\\s*");
	const std::string list = "x, y,,z";
	std::cout << "parts:";
		for (const std::string_view part : comma.split(list)) { std::cout << " [" << part << ']'; }
	std::cout << '\n';

	// at most one split, then the groups of the separators kept as parts and the empty parts skipped
	std::cout << "limited:";
		for (const std::string_view part : comma.split(list, 1)) { std::cout << " [" << part << ']'; }
	std::cout << '\n';
	const pcre2cpp::regex operators("([+*])");
	const std::string formula = "1+2*3";
	std::cout << "tokens:";
		for (const std::string_view part : operators.split(formula, 0, pcre2cpp::split_options_bits::KeepGroups)) {
			std::cout << " [" << part << ']';
		}
	std::cout << '\n';

	const std::string doubled =
	  pair
		.replace(text,
		  [](const pcre2cpp::match_result& match) {
			  return fmt::format("{:key}={}", match, 2 * std::stoi(std::string(match.get_sub_result_value("value"))));
		  })
		.value();
	std::cout << "replaced: " << doubled << '\n';

	pcre2cpp::match_result last;
		if (pair.match(text, last, 3) && last == "bb=22") {
			std::cout << fmt::format("formatted: [{:key:>4}|{:2}]", last, last) << '\n';
			// a match found before replaced (like PCRE2_SUBSTITUTE_MATCHED)
			std::cout << "substituted: " << pair.substitute(last, "$1=<$2>")->value << '\n';
		}
	return 0;
}
