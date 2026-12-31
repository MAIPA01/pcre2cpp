// Reads the named groups of every match into a struct (reflection of C++26: GCC 16 with -std=c++26 -freflection).
// Output:
// 404: /index.html
// 200: /about.html (cached)
#include <pcre2cpp/match/to_struct.hpp>
#include <pcre2cpp/pcre2cpp.hpp>

#include <iostream>
#include <optional>
#include <string_view>

struct request {
	int status = 0;
	std::string_view path;
	std::optional<std::string_view> note;
};

int main() {
	const pcre2cpp::regex expression("(?<status>\\d{3}) (?<path>[^\\s;]+)(?: (?<note>\\(\\w+\\)))?");
		for (const pcre2cpp::match_result& match : expression.matches("404 /index.html; 200 /about.html (cached)")) {
				if (const std::optional<request> read = pcre2cpp::to_struct<request>(match)) {
					std::cout << read->status << ": " << read->path;
						if (read->note) { std::cout << ' ' << *read->note; }
					std::cout << '\n';
				}
		}
	return 0;
}
