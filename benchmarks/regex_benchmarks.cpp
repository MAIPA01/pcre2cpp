// pcre2cpp compared with the C API of PCRE2 (the cost of the wrapper) and with std::regex: every benchmark
// BM_<operation>_pcre2cpp has a BM_<operation>_pcre2 and BM_<operation>_std_regex doing the same work (and JIT and DFA
// variants of matching). Finding all matches of a long text is in match_all_benchmarks.cpp.
#include <pcre2cpp/pcre2cpp.hpp>

#include <benchmark/benchmark.h>

#include <pcre2.h>

#include <iterator>
#include <regex>
#include <string>
#include <string_view>
#include <vector>

namespace {
	constexpr std::string_view Pattern = R"((\w+([-+.']\w+)*@\w+([-.]\w+)*\.\w+([-.]\w+)*))";
	constexpr std::string_view Subject = "My address is test.email@example.com, another one is contact@company.pl";

	/// @brief Compiled pattern of the C API of PCRE2 with its match data.
	class pcre2_pattern {
		pcre2_code_8* _code				= nullptr;
		pcre2_match_data_8* _match_data = nullptr;

	public:
		pcre2_pattern() {
			int error_code			= 0;
			PCRE2_SIZE error_offset = 0;
			_code = pcre2_compile_8(reinterpret_cast<PCRE2_SPTR8>(Pattern.data()), Pattern.size(), 0, &error_code, &error_offset,
			  nullptr);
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

		[[nodiscard]] int match(const std::string_view text, const size_t offset = 0) const {
			return pcre2_match_8(_code, reinterpret_cast<PCRE2_SPTR8>(text.data()), text.size(), offset, 0, _match_data, nullptr);
		}

		[[nodiscard]] const size_t* ovector() const { return pcre2_get_ovector_pointer_8(_match_data); }

		[[nodiscard]] uint32_t ovector_count() const { return pcre2_get_ovector_count_8(_match_data); }
	};

#pragma region COMPILE

	void BM_compile_std_regex(benchmark::State& state) {
		const std::string pattern(Pattern);
			for (auto _ : state) {
				std::regex expression(pattern);
				benchmark::DoNotOptimize(expression);
			}
	}

	void BM_compile_pcre2(benchmark::State& state) {
			for (auto _ : state) {
				const pcre2_pattern pattern;
				benchmark::DoNotOptimize(&pattern);
			}
	}

	void BM_compile_pcre2cpp(benchmark::State& state) {
			for (auto _ : state) {
				pcre2cpp::regex expression(Pattern);
				benchmark::DoNotOptimize(expression);
			}
	}

	void BM_compile_is_pattern_valid_pcre2cpp(benchmark::State& state) {
			for (auto _ : state) { benchmark::DoNotOptimize(pcre2cpp::is_pattern_valid(Pattern)); }
	}

	void BM_compile_pcre2cpp_jit(benchmark::State& state) {
			for (auto _ : state) {
				pcre2cpp::regex expression(Pattern);
				benchmark::DoNotOptimize(expression.jit_compile());
			}
	}

	// the pattern of the cache is compiled once: every get is a lookup and a copy of the regex
	void BM_compile_cache_pcre2cpp_jit(benchmark::State& state) {
		pcre2cpp::regex_cache cache(pcre2cpp::regex_cache::default_capacity, pcre2cpp::jit_options_bits::Complete);
			for (auto _ : state) {
				pcre2cpp::regex expression = cache.get(Pattern);
				benchmark::DoNotOptimize(expression);
			}
	}

#pragma endregion

#pragma region MATCH

	void BM_match_std_regex(benchmark::State& state) {
		const std::regex expression { std::string(Pattern) };
		const std::string subject(Subject);
			for (auto _ : state) { benchmark::DoNotOptimize(std::regex_search(subject, expression)); }
	}

	void BM_match_pcre2(benchmark::State& state) {
		const pcre2_pattern pattern;
			for (auto _ : state) { benchmark::DoNotOptimize(pattern.match(Subject) > 0); }
	}

	void BM_match_pcre2cpp(benchmark::State& state) {
		const pcre2cpp::regex expression(Pattern);
			for (auto _ : state) { benchmark::DoNotOptimize(expression.match(Subject)); }
	}

	void BM_match_pcre2cpp_jit(benchmark::State& state) {
		pcre2cpp::regex expression(Pattern);
		static_cast<void>(expression.jit_compile());
			for (auto _ : state) { benchmark::DoNotOptimize(expression.match(Subject)); }
	}

	void BM_match_dfa_pcre2cpp(benchmark::State& state) {
		const pcre2cpp::regex expression(Pattern);
		pcre2cpp::dfa_match_result result;
			for (auto _ : state) { benchmark::DoNotOptimize(expression.dfa_match(Subject, result)); }
	}

#pragma endregion

#pragma region MATCH_WITH_GROUPS

	// the match and the values of all its groups as strings
	void BM_match_groups_std_regex(benchmark::State& state) {
		const std::regex expression { std::string(Pattern) };
		const std::string subject(Subject);
			for (auto _ : state) {
				std::smatch match;
				std::regex_search(subject, match, expression);
				std::vector<std::string> values;
				values.reserve(match.size());
					for (const auto& group : match) { values.push_back(group.str()); }
				benchmark::DoNotOptimize(values);
			}
	}

	void BM_match_groups_pcre2(benchmark::State& state) {
		const pcre2_pattern pattern;
			for (auto _ : state) {
					if (pattern.match(Subject) <= 0) { continue; }
				const size_t* const ovector = pattern.ovector();
				std::vector<std::string> values;
				values.reserve(pattern.ovector_count());
					for (size_t i = 0; i != pattern.ovector_count(); ++i) {
						const size_t start = ovector[2 * i];
						const size_t end   = ovector[(2 * i) + 1];
							if (start == PCRE2_UNSET) { values.emplace_back(); }
							else { values.emplace_back(Subject.substr(start, end - start)); }
					}
				benchmark::DoNotOptimize(values);
			}
	}

	void BM_match_groups_pcre2cpp(benchmark::State& state) {
		const pcre2cpp::regex expression(Pattern);
		pcre2cpp::match_result result;
			for (auto _ : state) {
					if (!expression.match(Subject, result)) { continue; }
				// the same work as the other benchmarks: copies of the values (a result has views of the text)
				std::vector<std::string> values;
				values.reserve(result.get_sub_results_count() + 1);
				values.emplace_back(result.get_result_value());
					for (const std::string_view value : result.get_sub_results_values()) { values.emplace_back(value); }
				benchmark::DoNotOptimize(values);
			}
	}

#pragma endregion

#pragma region MATCH_ALL

	void BM_match_all_std_regex(benchmark::State& state) {
		const std::regex expression { std::string(Pattern) };
		const std::string subject(Subject);
			for (auto _ : state) {
				std::vector<std::smatch> matches(std::sregex_iterator(subject.begin(), subject.end(), expression),
				  std::sregex_iterator());
				benchmark::DoNotOptimize(matches);
			}
	}

	void BM_match_all_pcre2(benchmark::State& state) {
		const pcre2_pattern pattern;
			for (auto _ : state) {
				std::vector<std::string> values;
				size_t offset = 0;
					while (pattern.match(Subject, offset) > 0) {
						const size_t* const ovector = pattern.ovector();
						values.emplace_back(Subject.substr(ovector[0], ovector[1] - ovector[0]));
						offset = ovector[1] > ovector[0] ? ovector[1] : ovector[1] + 1;
					}
				benchmark::DoNotOptimize(values);
			}
	}

	void BM_match_all_pcre2cpp(benchmark::State& state) {
		const pcre2cpp::regex expression(Pattern);
			for (auto _ : state) {
				std::vector<pcre2cpp::match_result> results;
				expression.match_all(Subject, results);
				benchmark::DoNotOptimize(results);
			}
	}

#pragma endregion

#pragma region COPY

	// a copy shares the compiled pattern
	void BM_copy_pcre2cpp(benchmark::State& state) {
		const pcre2cpp::regex expression(Pattern);
			for (auto _ : state) {
				pcre2cpp::regex copy = expression; // NOLINT(performance-unnecessary-copy-initialization)
				benchmark::DoNotOptimize(copy);
			}
	}

#pragma endregion
} // namespace

BENCHMARK(BM_compile_std_regex);
BENCHMARK(BM_compile_pcre2);
BENCHMARK(BM_compile_pcre2cpp);
BENCHMARK(BM_compile_is_pattern_valid_pcre2cpp);
BENCHMARK(BM_compile_pcre2cpp_jit);
BENCHMARK(BM_compile_cache_pcre2cpp_jit);
BENCHMARK(BM_match_std_regex);
BENCHMARK(BM_match_pcre2);
BENCHMARK(BM_match_pcre2cpp);
BENCHMARK(BM_match_pcre2cpp_jit);
BENCHMARK(BM_match_dfa_pcre2cpp);
BENCHMARK(BM_match_groups_std_regex);
BENCHMARK(BM_match_groups_pcre2);
BENCHMARK(BM_match_groups_pcre2cpp);
BENCHMARK(BM_match_all_std_regex);
BENCHMARK(BM_match_all_pcre2);
BENCHMARK(BM_match_all_pcre2cpp);
BENCHMARK(BM_copy_pcre2cpp);
