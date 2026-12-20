// Information about the PCRE2 library (pcre2_config).
#include <pch.hpp>

#include <string>

namespace pcre2cpp::test {
	TEST(pcre2_config, version) {
		const std::string version = get_pcre2_version();
		EXPECT_EQ(version.rfind(std::to_string(PCRE2_MAJOR) + "." + std::to_string(PCRE2_MINOR), 0), 0u) << version;
	}

	TEST(pcre2_config, unicode) {
		// the PCRE2 of pcre2cpp is built with Unicode
		EXPECT_TRUE(is_pcre2_unicode_supported());
		EXPECT_FALSE(get_pcre2_unicode_version().empty());
	}

	TEST(pcre2_config, jit) {
		EXPECT_EQ(is_pcre2_jit_supported(), !get_pcre2_jit_target().empty());
			if (is_jit_available()) { EXPECT_TRUE(is_pcre2_jit_supported()); }
	}

	TEST(pcre2_config, defaults) {
		EXPECT_GT(get_pcre2_default_match_limit(), 0u);
		EXPECT_GT(get_pcre2_default_depth_limit(), 0u);
		EXPECT_GT(get_pcre2_default_heap_limit(), 0u);
		EXPECT_GT(get_pcre2_default_parens_nest_limit(), 0u);
		const auto newline = get_pcre2_default_newline();
		EXPECT_TRUE(newline == newline_type::Cr || newline == newline_type::Lf || newline == newline_type::CrLf ||
					newline == newline_type::Any || newline == newline_type::AnyCrLf || newline == newline_type::Nul);
		const auto bsr = get_pcre2_default_bsr();
		EXPECT_TRUE(bsr == bsr_type::Unicode || bsr == bsr_type::AnyCrLf);
		EXPECT_FALSE(is_pcre2_backslash_c_disabled());
	}

	TEST(pcre2_config, sizes) {
		const uint32_t link_size = get_pcre2_link_size();
		EXPECT_TRUE(link_size == 2 || link_size == 3 || link_size == 4);
		EXPECT_GE(get_pcre2_effective_link_size(), 1u);
		EXPECT_EQ(get_pcre2_tables_length(), 1088u);
		EXPECT_NE(get_pcre2_compiled_widths(), 0u);
	}
} // namespace pcre2cpp::test
