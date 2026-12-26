// Finding all matches of a long text: match_all (results are views of the text with shared offsets), the lazy range
// matches (no copies) and the C API of PCRE2, with and without JIT, and reading every value of the results. Every
// benchmark keeps the values of the matches and of their groups as string views. Also split and replace with the same
// loops of the C API.
#include <pcre2cpp/pcre2cpp.hpp>

#include <benchmark/benchmark.h>

#include <pcre2.h>

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace {
	/// @brief Text with many short matches: words and e-mail addresses.
	[[nodiscard]] const std::string& long_text() {
		static const std::string subject = []() -> std::string {
			std::string text;
				for (int i = 0; i != 500; ++i) {
					text += "Lorem ipsum dolor sit amet, user" + std::to_string(i) + "@example" + std::to_string(i % 7) +
							".com consectetur adipiscing elit. ";
				}
			return text;
		}();
		return subject;
	}

	/// @brief Words: many matches without groups.
	constexpr std::string_view WordPattern		= R"(\w+)";
	/// @brief E-mail addresses: fewer matches with 3 groups.
	constexpr std::string_view EmailPattern		= R"((\w+)@(\w+)\.(\w+))";

	/// @brief Separators of words: many parts of split.
	constexpr std::string_view SeparatorPattern = R"(\W+)";

	/// @brief Pattern of the benchmark (0: words, 1: e-mails).
	[[nodiscard]] std::string_view pattern_of(const benchmark::State& state) {
		return state.range(0) == 0 ? WordPattern : EmailPattern;
	}

	/// @brief Compiled pattern of the C API of PCRE2 (optionally with JIT).
	class pcre2_pattern {
		pcre2_code_8* _code				= nullptr;
		pcre2_match_data_8* _match_data = nullptr;

	public:
		pcre2_pattern(const std::string_view pattern, const bool jit) {
			int error_code			= 0;
			PCRE2_SIZE error_offset = 0;
			_code = pcre2_compile_8(reinterpret_cast<PCRE2_SPTR8>(pattern.data()), pattern.size(), 0, &error_code, &error_offset,
			  nullptr);
				if (jit) { pcre2_jit_compile_8(_code, PCRE2_JIT_COMPLETE); }
			_match_data = pcre2_match_data_create_from_pattern_8(_code, nullptr);
		}

		pcre2_pattern(const pcre2_pattern&)			   = delete;
		pcre2_pattern(pcre2_pattern&&)				   = delete;
		pcre2_pattern& operator=(const pcre2_pattern&) = delete;
		pcre2_pattern& operator=(pcre2_pattern&&)	   = delete;

		~pcre2_pattern() {
			pcre2_match_data_free_8(_match_data);
			pcre2_code_free_8(_code);
		}

		/// @brief Calls on_match with the offsets of every match (no empty matches in these patterns).
		template<class OnMatch>
		void for_each(const std::string_view text, const OnMatch& on_match) const {
			size_t offset = 0;
				while (pcre2_match_8(_code, reinterpret_cast<PCRE2_SPTR8>(text.data()), text.size(), offset, 0, _match_data,
						 nullptr) > 0) {
					const size_t* const ovector = pcre2_get_ovector_pointer_8(_match_data);
					on_match(ovector, pcre2_get_ovector_count_8(_match_data));
					offset = ovector[1];
				}
		}

		/// @brief All matches with their groups as string views.
		[[nodiscard]] std::vector<std::string_view> match_all(const std::string_view text) const {
			std::vector<std::string_view> values;
			for_each(text, [&](const size_t* const ovector, const uint32_t count) -> void {
				for (size_t i = 0; i != count; ++i) {
					values.push_back(text.substr(ovector[2 * i], ovector[(2 * i) + 1] - ovector[2 * i]));
				}
			});
			return values;
		}

		/// @brief Parts of the text between the matches.
		[[nodiscard]] std::vector<std::string_view> split(const std::string_view text) const {
			std::vector<std::string_view> parts;
			size_t position = 0;
			for_each(text, [&](const size_t* const ovector, uint32_t /*count*/) -> void {
				parts.push_back(text.substr(position, ovector[0] - position));
				position = ovector[1];
			});
			parts.push_back(text.substr(position));
			return parts;
		}

		/// @brief The text with every match replaced.
		[[nodiscard]] std::string replace(const std::string_view text, const std::string_view replacement) const {
			std::string output;
			size_t position = 0;
			for_each(text, [&](const size_t* const ovector, uint32_t /*count*/) -> void {
				output.append(text.substr(position, ovector[0] - position));
				output.append(replacement);
				position = ovector[1];
			});
			output.append(text.substr(position));
			return output;
		}
	};

	/// @brief Regex of the benchmark (optionally with JIT).
	[[nodiscard]] pcre2cpp::regex make_regex(const benchmark::State& state, const bool jit) {
		pcre2cpp::regex expression(pattern_of(state));
			if (jit) { static_cast<void>(expression.jit_compile()); }
		return expression;
	}

	void BM_find_all_pcre2(benchmark::State& state, const bool jit) {
		const pcre2_pattern pattern(pattern_of(state), jit);
		const std::string_view text = long_text();
			for (auto _ : state) {
				std::vector<std::string_view> values = pattern.match_all(text);
				benchmark::DoNotOptimize(values);
			}
	}

	void BM_find_all_match_all(benchmark::State& state, const bool jit) {
		const pcre2cpp::regex expression = make_regex(state, jit);
		const std::string_view text		 = long_text();
			for (auto _ : state) {
				std::vector<pcre2cpp::match_result> results;
				expression.match_all(text, results);
				benchmark::DoNotOptimize(results);
			}
	}

	void BM_find_all_match_all_values(benchmark::State& state, const bool jit) {
		const pcre2cpp::regex expression = make_regex(state, jit);
		const std::string_view text		 = long_text();
			for (auto _ : state) {
				std::vector<pcre2cpp::match_result> results;
				expression.match_all(text, results);
				size_t size = 0;
					for (const pcre2cpp::match_result& result : results) {
						size += result.get_result_value().size();
							for (size_t i = 0; i != result.get_sub_results_count(); ++i) {
								size += result.get_sub_result_value(i).size();
							}
					}
				benchmark::DoNotOptimize(size);
			}
	}

	void BM_find_all_matches(benchmark::State& state, const bool jit) {
		const pcre2cpp::regex expression = make_regex(state, jit);
		const std::string_view text		 = long_text();
			for (auto _ : state) {
				// the same values as BM_find_all_pcre2: the lazy range reads them from its match data
				std::vector<std::string_view> values;
					for (const pcre2cpp::match_result& match : expression.matches(text)) {
						values.push_back(match.get_result_value());
							for (size_t i = 0; i != match.get_sub_results_count(); ++i) {
								values.push_back(match.get_sub_result_value(i));
							}
					}
				benchmark::DoNotOptimize(values);
			}
	}

	void BM_split_pcre2(benchmark::State& state, const bool jit) {
		const pcre2_pattern pattern(SeparatorPattern, jit);
		const std::string_view text = long_text();
			for (auto _ : state) {
				std::vector<std::string_view> parts = pattern.split(text);
				benchmark::DoNotOptimize(parts);
			}
	}

	void BM_split(benchmark::State& state, const bool jit) {
		pcre2cpp::regex expression(SeparatorPattern);
			if (jit) { static_cast<void>(expression.jit_compile()); }
		const std::string_view text = long_text();
			for (auto _ : state) {
				std::vector<std::string_view> parts;
					for (const std::string_view part : expression.split(text)) { parts.push_back(part); }
				benchmark::DoNotOptimize(parts);
			}
	}

	void BM_replace_pcre2(benchmark::State& state, const bool jit) {
		const pcre2_pattern pattern(pattern_of(state), jit);
		const std::string_view text = long_text();
			for (auto _ : state) {
				std::string output = pattern.replace(text, "<>");
				benchmark::DoNotOptimize(output);
			}
	}

	void BM_replace(benchmark::State& state, const bool jit) {
		const pcre2cpp::regex expression = make_regex(state, jit);
		const std::string_view text		 = long_text();
			for (auto _ : state) {
				std::string output =
				  expression.replace(text, [](const pcre2cpp::match_result&) { return std::string_view("<>"); });
				benchmark::DoNotOptimize(output);
			}
	}

	void BM_substitute_all(benchmark::State& state, const bool jit) {
		const pcre2cpp::regex expression = make_regex(state, jit);
		const std::string_view text		 = long_text();
			for (auto _ : state) {
				pcre2cpp::substitute_result result =
				  expression.substitute(text, "<$0>", 0, pcre2cpp::substitute_options_bits::Global);
				benchmark::DoNotOptimize(result);
			}
	}
} // namespace

// range 0: words (many matches without groups), 1: e-mail addresses (3 groups)
BENCHMARK_CAPTURE(BM_find_all_pcre2, interpreter, false)->Arg(0)->Arg(1);
BENCHMARK_CAPTURE(BM_find_all_match_all, interpreter, false)->Arg(0)->Arg(1);
BENCHMARK_CAPTURE(BM_find_all_match_all_values, interpreter, false)->Arg(0)->Arg(1);
BENCHMARK_CAPTURE(BM_find_all_matches, interpreter, false)->Arg(0)->Arg(1);
BENCHMARK_CAPTURE(BM_find_all_pcre2, jit, true)->Arg(0)->Arg(1);
BENCHMARK_CAPTURE(BM_find_all_match_all, jit, true)->Arg(0)->Arg(1);
BENCHMARK_CAPTURE(BM_find_all_match_all_values, jit, true)->Arg(0)->Arg(1);
BENCHMARK_CAPTURE(BM_find_all_matches, jit, true)->Arg(0)->Arg(1);
BENCHMARK_CAPTURE(BM_substitute_all, interpreter, false)->Arg(0)->Arg(1);
BENCHMARK_CAPTURE(BM_substitute_all, jit, true)->Arg(0)->Arg(1);
BENCHMARK_CAPTURE(BM_split_pcre2, interpreter, false);
BENCHMARK_CAPTURE(BM_split, interpreter, false);
BENCHMARK_CAPTURE(BM_split_pcre2, jit, true);
BENCHMARK_CAPTURE(BM_split, jit, true);
BENCHMARK_CAPTURE(BM_replace_pcre2, interpreter, false)->Arg(0)->Arg(1);
BENCHMARK_CAPTURE(BM_replace, interpreter, false)->Arg(0)->Arg(1);
BENCHMARK_CAPTURE(BM_replace_pcre2, jit, true)->Arg(0)->Arg(1);
BENCHMARK_CAPTURE(BM_replace, jit, true)->Arg(0)->Arg(1);
