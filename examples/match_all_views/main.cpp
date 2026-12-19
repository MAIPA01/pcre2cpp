// All matches without copies of the text: match_all_views keeps views, for_each_match calls a function.
// Output:
// key=a value=1
// key=bc value=23
// sum: 24
// first key: a
#include <pcre2cpp/pcre2cpp.hpp>

#include <iostream>
#include <string>

int main() {
	const pcre2cpp::regex expression("(?<key>\\w+)=(?<value>\\d+)");
	const std::string text			  = "a=1; bc=23";

	// the views refer to the text: it has to outlive them
	const pcre2cpp::match_views views = expression.match_all_views(text);
		for (const pcre2cpp::match_view view : views) {
			std::cout << "key=" << view.get_sub_result_value("key") << " value=" << view.get_sub_result_value("value") << '\n';
		}

	// no allocations: the view is valid only in the function
	int sum = 0;
	expression.for_each_match(text,
	  [&sum](const pcre2cpp::match_view& view) -> void { sum += std::stoi(std::string(view.get_sub_result_value("value"))); });
	std::cout << "sum: " << sum << '\n';

	// a function returning bool stops the search with false
	expression.for_each_match(text, [](const pcre2cpp::match_view& view) -> bool {
		std::cout << "first key: " << view.get_sub_result_value("key") << '\n';
		return false;
	});
	return 0;
}
