// libFuzzer target: compiling, matching, DFA matching and substitution never crash; match, match_all, match_all_views,
// for_each_match, JIT and substitution find the same matches, consistent with the text.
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
	pcre2cpp::regex expression(pattern, options);
	require(expression.is_valid());
	// limits keep slow patterns fast (also for the DFA algorithm)
	pcre2cpp::match_context context;
	context.set_match_limit(100'000).set_depth_limit(10'000);
	expression.set_match_context(context);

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

	// views and for_each_match: the same matches without copies
	const pcre2cpp::match_views views = expression.match_all_views(subject);
	require(views.size() == results.size());
		for (size_t i = 0; i != views.size(); ++i) {
			const pcre2cpp::match_view view = views[i];
			require(view.get_result_global_offset() == results[i].get_result_global_offset());
			require(view.get_result_value() == results[i].get_result_value());
			require(view.get_sub_results_count() == results[i].get_sub_results_count());
				for (size_t group = 0; group != view.get_sub_results_count(); ++group) {
					require(view.has_sub_value(group) == results[i].has_sub_value(group));
					require(view.get_sub_result_value(group) == results[i].get_sub_result_value(group));
				}
		}
	require(expression.for_each_match(subject, [](const pcre2cpp::match_view&) -> void {}) == results.size());

	// JIT (bit 6 of the first byte): the same matches as the interpreter
		if ((data[0] & 0x40u) != 0 && expression.jit_compile()) {
			std::vector<pcre2cpp::match_result> jit_results;
			expression.match_all(subject, jit_results);
			require(jit_results.size() == results.size());
				for (size_t i = 0; i != jit_results.size(); ++i) {
					require(jit_results[i].get_result_global_offset() == results[i].get_result_global_offset());
					require(jit_results[i].get_result_value() == results[i].get_result_value());
				}
		}

	// DFA: all matches start at one offset, the longest first
	pcre2cpp::dfa_match_result dfa_result;
		if (expression.dfa_match(subject, dfa_result)) {
			require(dfa_result.get_result_global_offset() <= subject.size());
			require(subject.substr(dfa_result.get_result_global_offset(), dfa_result.get_result_size()) ==
					dfa_result.get_result_value());
				for (size_t i = 1; i < dfa_result.get_matches_count(); ++i) {
					require(dfa_result.get_match_size(i) <= dfa_result.get_match_size(i - 1));
				}
		}

	// substitution of all matches: the same number of matches as match_all (the error stops at a \K match which ends
	// before its start, where match_all stops too)
	const pcre2cpp::substitute_result replaced =
	  expression.substitute(subject, "<$0>", 0, pcre2cpp::substitute_options_bits::Global);
		if (!replaced.has_error()) { require(replaced.get_substitutions_count() == results.size()); }
	return 0;
}
