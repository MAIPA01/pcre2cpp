// Serialization: compiled patterns saved as bytes and loaded without compiling them again.
// Output:
// patterns: 2
// number: 42
// word: answer
#include <pcre2cpp/pcre2cpp.hpp>

#include <cstdint>
#include <iostream>
#include <vector>

int main() {
	// the bytes can be saved to a file and loaded by the same version and configuration of PCRE2
	const std::vector<uint8_t> bytes =
	  pcre2cpp::regex::serialize({ pcre2cpp::regex("(?<number>\\d+)"), pcre2cpp::regex("(?<word>[a-z]+)") }).value();

	const auto regexes = pcre2cpp::regex::deserialize(bytes);
		if (!regexes) {
			std::cout << "wrong data: " << regexes.error().get_message() << '\n';
			return 1;
		}
	std::cout << "patterns: " << regexes->size() << '\n';
	pcre2cpp::match_result result;
		if ((*regexes)[0].match("the answer is 42", result)) {
			std::cout << "number: " << result.get_sub_result_value("number") << '\n';
		}
		if ((*regexes)[1].match("the answer is 42", result, 4)) {
			std::cout << "word: " << result.get_sub_result_value("word") << '\n';
		}
	return 0;
}
