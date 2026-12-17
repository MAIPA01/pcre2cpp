// libFuzzer target: compiling and matching never crash, results of match and match_all are consistent with the text.
// Input: the first byte splits the data into a pattern and a subject.
#include <pcre2cpp/pcre2cpp.hpp>

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>

namespace {
	void require(const bool condition) {
			if (!condition) { std::abort(); }
	}

	void check_result(const pcre2cpp::match_result& result, const std::string_view subject) {
			if (!result.has_value()) { return; }
		const size_t offset = result.get_result_global_offset();
		require(offset <= subject.size());
		require(subject.substr(offset, result.get_result_size()) == result.get_result_value());
			for (size_t i = 0; i != result.get_sub_results_count(); ++i) {
					if (!result.has_sub_value(i)) { continue; }
				require(subject.substr(result.get_sub_result_global_offset(i), result.get_sub_result_size(i)) ==
						result.get_sub_result_value(i));
			}
	}
} // namespace

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, const size_t size) {
		if (size == 0) { return 0; }
	const std::string_view input(reinterpret_cast<const char*>(data) + 1, size - 1);
	const size_t split			   = data[0] % (input.size() + 1);
	const std::string_view pattern = input.substr(0, split);
	const std::string_view subject = input.substr(split);

	// the highest bit of the first byte enables caseless matching
	const pcre2cpp::compile_options options =
	  (data[0] & 0x80u) != 0 ? pcre2cpp::compile_options_bits::Caseless : pcre2cpp::compile_options_bits::None;
		if (!pcre2cpp::is_pattern_valid(pattern, options)) { return 0; }
	const pcre2cpp::regex expression(pattern, options);
	require(expression.is_valid());

	pcre2cpp::match_result result;
	require(expression.match(subject, result) == expression.match(subject));
	check_result(result, subject);

	std::vector<pcre2cpp::match_result> results;
	expression.match_all(subject, results);
	// at most an empty and a non-empty match at every offset (like Perl: "|b" finds "", "", "b" and "" in "ab")
	require(results.size() <= (2 * subject.size()) + 2);
	size_t previous_end = 0;
		for (const auto& match : results) {
			check_result(match, subject);
			// matches do not overlap and go forward
			require(match.get_result_global_offset() >= previous_end);
			previous_end = match.get_result_global_offset() + match.get_result_size();
		}
	return 0;
}
