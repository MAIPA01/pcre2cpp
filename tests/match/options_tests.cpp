// Options, enums and error codes: values of PCRE2 (every option of PCRE2 10.50) and combining with operator|.
#include <pch.hpp>

#include <cstdint>
#include <type_traits>

namespace pcre2cpp::test {
	static_assert(std::is_same_v<compile_options, mstd::flags<compile_options_bits>>);
	static_assert(std::is_same_v<match_options, mstd::flags<match_options_bits>>);
	static_assert(std::is_same_v<decltype(compile_options_bits::Caseless | compile_options_bits::UTF), compile_options>);
	static_assert(std::is_same_v<decltype(match_options_bits::NotBOL | match_options_bits::NotEOL), match_options>);
	// the options are constant expressions
	static_assert((compile_options_bits::Caseless | compile_options_bits::Multiline).value() ==
				  (PCRE2_CASELESS | PCRE2_MULTILINE));
	static_assert((match_options_bits::Anchored | match_options_bits::NotEmpty).value() == (PCRE2_ANCHORED | PCRE2_NOTEMPTY));

	TEST(compile_options, have_values_of_pcre2) {
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::None), 0u);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::Anchored), PCRE2_ANCHORED);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::Caseless), PCRE2_CASELESS);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::DotAll), PCRE2_DOTALL);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::Extended), PCRE2_EXTENDED);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::Multiline), PCRE2_MULTILINE);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::UCP), PCRE2_UCP);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::UTF), PCRE2_UTF);
	}

	TEST(compile_options, combine_with_operator_or) {
		const compile_options opts = compile_options_bits::Caseless | compile_options_bits::DotAll;
		EXPECT_TRUE(opts.contains(compile_options_bits::Caseless));
		EXPECT_TRUE(opts.contains(compile_options_bits::DotAll));
		EXPECT_FALSE(opts.contains(compile_options_bits::UTF));
		EXPECT_EQ((opts | compile_options_bits::UTF).value(), PCRE2_CASELESS | PCRE2_DOTALL | PCRE2_UTF);
	}

	TEST(match_options, have_values_of_pcre2) {
		EXPECT_EQ(static_cast<uint32_t>(match_options_bits::None), 0u);
		EXPECT_EQ(static_cast<uint32_t>(match_options_bits::NotBOL), PCRE2_NOTBOL);
		EXPECT_EQ(static_cast<uint32_t>(match_options_bits::NotEmptyAtStart), PCRE2_NOTEMPTY_ATSTART);
		EXPECT_EQ(static_cast<uint32_t>(match_options_bits::PartialHard), PCRE2_PARTIAL_HARD);
		EXPECT_EQ(static_cast<uint32_t>(match_options_bits::NoUTFCheck), PCRE2_NO_UTF_CHECK);
	}

	TEST(match_options, combine_with_operator_or) {
		const match_options opts = match_options_bits::NotBOL | match_options_bits::NotEOL;
		EXPECT_EQ(opts.value(), PCRE2_NOTBOL | PCRE2_NOTEOL);
		EXPECT_TRUE(opts.contains(match_options_bits::NotEOL));
	}

	TEST(match_error_codes, have_values_of_pcre2) {
		EXPECT_EQ(static_cast<int>(match_error_codes::None), 1);
		EXPECT_EQ(static_cast<int>(match_error_codes::NoMatch), PCRE2_ERROR_NOMATCH);
		EXPECT_EQ(static_cast<int>(match_error_codes::Partial), PCRE2_ERROR_PARTIAL);
		EXPECT_EQ(static_cast<int>(match_error_codes::BadOffset), PCRE2_ERROR_BADOFFSET);
		EXPECT_EQ(static_cast<int>(match_error_codes::Null), PCRE2_ERROR_NULL);
		EXPECT_EQ(static_cast<int>(match_error_codes::RecurseLoop), PCRE2_ERROR_RECURSELOOP);
	}

	// every option of PCRE2 has a value (PCRE2_SUBSTITUTE_OVERFLOW_LENGTH is always used by pcre2cpp, the obsolete
	// PCRE2_JIT_INVALID_UTF and PCRE2_JIT_TEST_ALLOC are not options of jit_compile)
	TEST(compile_options, every_option_of_pcre2) {
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::Anchored), PCRE2_ANCHORED);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::AllowEmptyClass), PCRE2_ALLOW_EMPTY_CLASS);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::AltBSUX), PCRE2_ALT_BSUX);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::AltCircumflex), PCRE2_ALT_CIRCUMFLEX);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::AltExtendedClass), PCRE2_ALT_EXTENDED_CLASS);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::AltVerbNames), PCRE2_ALT_VERBNAMES);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::AutoCallout), PCRE2_AUTO_CALLOUT);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::Caseless), PCRE2_CASELESS);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::DollarEndonly), PCRE2_DOLLAR_ENDONLY);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::DotAll), PCRE2_DOTALL);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::DupNames), PCRE2_DUPNAMES);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::EndAnchored), PCRE2_ENDANCHORED);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::Extended), PCRE2_EXTENDED);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::ExtendedMore), PCRE2_EXTENDED_MORE);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::FirstLine), PCRE2_FIRSTLINE);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::Literal), PCRE2_LITERAL);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::MatchInvalidUTF), PCRE2_MATCH_INVALID_UTF);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::MatchUnsetBackRef), PCRE2_MATCH_UNSET_BACKREF);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::Multiline), PCRE2_MULTILINE);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::NeverBackslashC), PCRE2_NEVER_BACKSLASH_C);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::NeverUCP), PCRE2_NEVER_UCP);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::NeverUTF), PCRE2_NEVER_UTF);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::NoAutoCapture), PCRE2_NO_AUTO_CAPTURE);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::NoAutoPossess), PCRE2_NO_AUTO_POSSESS);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::NoDotStarAnchor), PCRE2_NO_DOTSTAR_ANCHOR);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::NoStartOptimize), PCRE2_NO_START_OPTIMIZE);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::NoUTFCheck), PCRE2_NO_UTF_CHECK);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::UCP), PCRE2_UCP);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::UnGreedy), PCRE2_UNGREEDY);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::UseOffsetLimit), PCRE2_USE_OFFSET_LIMIT);
		EXPECT_EQ(static_cast<uint32_t>(compile_options_bits::UTF), PCRE2_UTF);
		compile_options all_options;
			for (const auto bit :
			  { compile_options_bits::Anchored, compile_options_bits::AllowEmptyClass, compile_options_bits::AltBSUX,
				  compile_options_bits::AltCircumflex, compile_options_bits::AltExtendedClass, compile_options_bits::AltVerbNames,
				  compile_options_bits::AutoCallout, compile_options_bits::Caseless, compile_options_bits::DollarEndonly,
				  compile_options_bits::DotAll, compile_options_bits::DupNames, compile_options_bits::EndAnchored,
				  compile_options_bits::Extended, compile_options_bits::ExtendedMore, compile_options_bits::FirstLine,
				  compile_options_bits::Literal, compile_options_bits::MatchInvalidUTF, compile_options_bits::MatchUnsetBackRef,
				  compile_options_bits::Multiline, compile_options_bits::NeverBackslashC, compile_options_bits::NeverUCP,
				  compile_options_bits::NeverUTF, compile_options_bits::NoAutoCapture, compile_options_bits::NoAutoPossess,
				  compile_options_bits::NoDotStarAnchor, compile_options_bits::NoStartOptimize, compile_options_bits::NoUTFCheck,
				  compile_options_bits::UCP, compile_options_bits::UnGreedy, compile_options_bits::UseOffsetLimit,
				  compile_options_bits::UTF }) {
				all_options = all_options | bit;
			}
		// every public compile option bit of PCRE2 (pcre2.h)
		EXPECT_EQ(all_options.value(), 0xFFFFFFFu | PCRE2_ANCHORED | PCRE2_NO_UTF_CHECK | PCRE2_ENDANCHORED);
	}

	TEST(extra_compile_options, every_option_of_pcre2) {
		EXPECT_EQ(static_cast<uint32_t>(extra_compile_options_bits::None), 0u);
		EXPECT_EQ(static_cast<uint32_t>(extra_compile_options_bits::AllowSurrogateEscapes), PCRE2_EXTRA_ALLOW_SURROGATE_ESCAPES);
		EXPECT_EQ(static_cast<uint32_t>(extra_compile_options_bits::BadEscapeIsLiteral), PCRE2_EXTRA_BAD_ESCAPE_IS_LITERAL);
		EXPECT_EQ(static_cast<uint32_t>(extra_compile_options_bits::MatchWord), PCRE2_EXTRA_MATCH_WORD);
		EXPECT_EQ(static_cast<uint32_t>(extra_compile_options_bits::MatchLine), PCRE2_EXTRA_MATCH_LINE);
		EXPECT_EQ(static_cast<uint32_t>(extra_compile_options_bits::EscapedCrIsLf), PCRE2_EXTRA_ESCAPED_CR_IS_LF);
		EXPECT_EQ(static_cast<uint32_t>(extra_compile_options_bits::AltBSUX), PCRE2_EXTRA_ALT_BSUX);
		EXPECT_EQ(static_cast<uint32_t>(extra_compile_options_bits::AllowLookaroundBSK), PCRE2_EXTRA_ALLOW_LOOKAROUND_BSK);
		EXPECT_EQ(static_cast<uint32_t>(extra_compile_options_bits::CaselessRestrict), PCRE2_EXTRA_CASELESS_RESTRICT);
		EXPECT_EQ(static_cast<uint32_t>(extra_compile_options_bits::AsciiBSD), PCRE2_EXTRA_ASCII_BSD);
		EXPECT_EQ(static_cast<uint32_t>(extra_compile_options_bits::AsciiBSS), PCRE2_EXTRA_ASCII_BSS);
		EXPECT_EQ(static_cast<uint32_t>(extra_compile_options_bits::AsciiBSW), PCRE2_EXTRA_ASCII_BSW);
		EXPECT_EQ(static_cast<uint32_t>(extra_compile_options_bits::AsciiPosix), PCRE2_EXTRA_ASCII_POSIX);
		EXPECT_EQ(static_cast<uint32_t>(extra_compile_options_bits::AsciiDigit), PCRE2_EXTRA_ASCII_DIGIT);
		EXPECT_EQ(static_cast<uint32_t>(extra_compile_options_bits::PythonOctal), PCRE2_EXTRA_PYTHON_OCTAL);
		EXPECT_EQ(static_cast<uint32_t>(extra_compile_options_bits::NoBS0), PCRE2_EXTRA_NO_BS0);
		EXPECT_EQ(static_cast<uint32_t>(extra_compile_options_bits::NeverCallout), PCRE2_EXTRA_NEVER_CALLOUT);
		EXPECT_EQ(static_cast<uint32_t>(extra_compile_options_bits::TurkishCasing), PCRE2_EXTRA_TURKISH_CASING);
		const extra_compile_options opts = extra_compile_options_bits::MatchWord | extra_compile_options_bits::AsciiBSD;
		EXPECT_EQ(opts.value(), PCRE2_EXTRA_MATCH_WORD | PCRE2_EXTRA_ASCII_BSD);
	}

	TEST(match_options, every_option_of_pcre2) {
		EXPECT_EQ(static_cast<uint32_t>(match_options_bits::Anchored), PCRE2_ANCHORED);
		EXPECT_EQ(static_cast<uint32_t>(match_options_bits::CopyMatchedSubject), PCRE2_COPY_MATCHED_SUBJECT);
		EXPECT_EQ(static_cast<uint32_t>(match_options_bits::DisableRecurseLoopCheck), PCRE2_DISABLE_RECURSELOOP_CHECK);
		EXPECT_EQ(static_cast<uint32_t>(match_options_bits::EndAnchored), PCRE2_ENDANCHORED);
		EXPECT_EQ(static_cast<uint32_t>(match_options_bits::NotBOL), PCRE2_NOTBOL);
		EXPECT_EQ(static_cast<uint32_t>(match_options_bits::NotEOL), PCRE2_NOTEOL);
		EXPECT_EQ(static_cast<uint32_t>(match_options_bits::NotEmpty), PCRE2_NOTEMPTY);
		EXPECT_EQ(static_cast<uint32_t>(match_options_bits::NotEmptyAtStart), PCRE2_NOTEMPTY_ATSTART);
		EXPECT_EQ(static_cast<uint32_t>(match_options_bits::NoJIT), PCRE2_NO_JIT);
		EXPECT_EQ(static_cast<uint32_t>(match_options_bits::NoUTFCheck), PCRE2_NO_UTF_CHECK);
		EXPECT_EQ(static_cast<uint32_t>(match_options_bits::PartialHard), PCRE2_PARTIAL_HARD);
		EXPECT_EQ(static_cast<uint32_t>(match_options_bits::PartialSoft), PCRE2_PARTIAL_SOFT);
	}

	TEST(dfa_match_options, every_option_of_pcre2_dfa_match) {
		EXPECT_EQ(static_cast<uint32_t>(dfa_match_options_bits::None), 0u);
		EXPECT_EQ(static_cast<uint32_t>(dfa_match_options_bits::Anchored), PCRE2_ANCHORED);
		EXPECT_EQ(static_cast<uint32_t>(dfa_match_options_bits::CopyMatchedSubject), PCRE2_COPY_MATCHED_SUBJECT);
		EXPECT_EQ(static_cast<uint32_t>(dfa_match_options_bits::EndAnchored), PCRE2_ENDANCHORED);
		EXPECT_EQ(static_cast<uint32_t>(dfa_match_options_bits::NotBOL), PCRE2_NOTBOL);
		EXPECT_EQ(static_cast<uint32_t>(dfa_match_options_bits::NotEOL), PCRE2_NOTEOL);
		EXPECT_EQ(static_cast<uint32_t>(dfa_match_options_bits::NotEmpty), PCRE2_NOTEMPTY);
		EXPECT_EQ(static_cast<uint32_t>(dfa_match_options_bits::NotEmptyAtStart), PCRE2_NOTEMPTY_ATSTART);
		EXPECT_EQ(static_cast<uint32_t>(dfa_match_options_bits::NoUTFCheck), PCRE2_NO_UTF_CHECK);
		EXPECT_EQ(static_cast<uint32_t>(dfa_match_options_bits::PartialHard), PCRE2_PARTIAL_HARD);
		EXPECT_EQ(static_cast<uint32_t>(dfa_match_options_bits::PartialSoft), PCRE2_PARTIAL_SOFT);
		EXPECT_EQ(static_cast<uint32_t>(dfa_match_options_bits::Restart), PCRE2_DFA_RESTART);
		EXPECT_EQ(static_cast<uint32_t>(dfa_match_options_bits::Shortest), PCRE2_DFA_SHORTEST);
		const dfa_match_options opts = dfa_match_options_bits::Shortest | dfa_match_options_bits::NotBOL;
		EXPECT_EQ(opts.value(), PCRE2_DFA_SHORTEST | PCRE2_NOTBOL);
	}

	TEST(substitute_options, every_option_of_pcre2_substitute) {
		EXPECT_EQ(static_cast<uint32_t>(substitute_options_bits::None), 0u);
		EXPECT_EQ(static_cast<uint32_t>(substitute_options_bits::Global), PCRE2_SUBSTITUTE_GLOBAL);
		EXPECT_EQ(static_cast<uint32_t>(substitute_options_bits::Extended), PCRE2_SUBSTITUTE_EXTENDED);
		EXPECT_EQ(static_cast<uint32_t>(substitute_options_bits::UnsetEmpty), PCRE2_SUBSTITUTE_UNSET_EMPTY);
		EXPECT_EQ(static_cast<uint32_t>(substitute_options_bits::UnknownUnset), PCRE2_SUBSTITUTE_UNKNOWN_UNSET);
		EXPECT_EQ(static_cast<uint32_t>(substitute_options_bits::Literal), PCRE2_SUBSTITUTE_LITERAL);
		EXPECT_EQ(static_cast<uint32_t>(substitute_options_bits::Matched), PCRE2_SUBSTITUTE_MATCHED);
		EXPECT_EQ(static_cast<uint32_t>(substitute_options_bits::ReplacementOnly), PCRE2_SUBSTITUTE_REPLACEMENT_ONLY);
		const substitute_options opts = substitute_options_bits::Global | substitute_options_bits::Extended;
		EXPECT_EQ(opts.value(), PCRE2_SUBSTITUTE_GLOBAL | PCRE2_SUBSTITUTE_EXTENDED);
	}

	TEST(jit_options, every_mode_of_pcre2_jit_compile) {
		EXPECT_EQ(static_cast<uint32_t>(jit_options_bits::None), 0u);
		EXPECT_EQ(static_cast<uint32_t>(jit_options_bits::Complete), PCRE2_JIT_COMPLETE);
		EXPECT_EQ(static_cast<uint32_t>(jit_options_bits::PartialSoft), PCRE2_JIT_PARTIAL_SOFT);
		EXPECT_EQ(static_cast<uint32_t>(jit_options_bits::PartialHard), PCRE2_JIT_PARTIAL_HARD);
		const jit_options opts = jit_options_bits::Complete | jit_options_bits::PartialHard;
		EXPECT_EQ(opts.value(), PCRE2_JIT_COMPLETE | PCRE2_JIT_PARTIAL_HARD);
	}

	TEST(compile_context_enums, have_values_of_pcre2) {
		EXPECT_EQ(static_cast<uint32_t>(newline_type::Cr), static_cast<uint32_t>(PCRE2_NEWLINE_CR));
		EXPECT_EQ(static_cast<uint32_t>(newline_type::Lf), static_cast<uint32_t>(PCRE2_NEWLINE_LF));
		EXPECT_EQ(static_cast<uint32_t>(newline_type::CrLf), static_cast<uint32_t>(PCRE2_NEWLINE_CRLF));
		EXPECT_EQ(static_cast<uint32_t>(newline_type::Any), static_cast<uint32_t>(PCRE2_NEWLINE_ANY));
		EXPECT_EQ(static_cast<uint32_t>(newline_type::AnyCrLf), static_cast<uint32_t>(PCRE2_NEWLINE_ANYCRLF));
		EXPECT_EQ(static_cast<uint32_t>(newline_type::Nul), static_cast<uint32_t>(PCRE2_NEWLINE_NUL));
		EXPECT_EQ(static_cast<uint32_t>(bsr_type::Unicode), static_cast<uint32_t>(PCRE2_BSR_UNICODE));
		EXPECT_EQ(static_cast<uint32_t>(bsr_type::AnyCrLf), static_cast<uint32_t>(PCRE2_BSR_ANYCRLF));
		EXPECT_EQ(static_cast<uint32_t>(optimize_directive::None), static_cast<uint32_t>(PCRE2_OPTIMIZATION_NONE));
		EXPECT_EQ(static_cast<uint32_t>(optimize_directive::Full), static_cast<uint32_t>(PCRE2_OPTIMIZATION_FULL));
		EXPECT_EQ(static_cast<uint32_t>(optimize_directive::AutoPossess), static_cast<uint32_t>(PCRE2_AUTO_POSSESS));
		EXPECT_EQ(static_cast<uint32_t>(optimize_directive::AutoPossessOff), static_cast<uint32_t>(PCRE2_AUTO_POSSESS_OFF));
		EXPECT_EQ(static_cast<uint32_t>(optimize_directive::DotStarAnchor), static_cast<uint32_t>(PCRE2_DOTSTAR_ANCHOR));
		EXPECT_EQ(static_cast<uint32_t>(optimize_directive::DotStarAnchorOff), static_cast<uint32_t>(PCRE2_DOTSTAR_ANCHOR_OFF));
		EXPECT_EQ(static_cast<uint32_t>(optimize_directive::StartOptimize), static_cast<uint32_t>(PCRE2_START_OPTIMIZE));
		EXPECT_EQ(static_cast<uint32_t>(optimize_directive::StartOptimizeOff), static_cast<uint32_t>(PCRE2_START_OPTIMIZE_OFF));
		EXPECT_EQ(static_cast<uint32_t>(substitute_case::Lower), static_cast<uint32_t>(PCRE2_SUBSTITUTE_CASE_LOWER));
		EXPECT_EQ(static_cast<uint32_t>(substitute_case::Upper), static_cast<uint32_t>(PCRE2_SUBSTITUTE_CASE_UPPER));
		EXPECT_EQ(static_cast<uint32_t>(substitute_case::TitleFirst), static_cast<uint32_t>(PCRE2_SUBSTITUTE_CASE_TITLE_FIRST));
		EXPECT_EQ(static_cast<uint32_t>(callout_flags_bits::StartMatch), static_cast<uint32_t>(PCRE2_CALLOUT_STARTMATCH));
		EXPECT_EQ(static_cast<uint32_t>(callout_flags_bits::Backtrack), static_cast<uint32_t>(PCRE2_CALLOUT_BACKTRACK));
		EXPECT_EQ(static_cast<uint32_t>(callout_flags_bits::None), 0u);
	}

	TEST(match_error_codes, every_runtime_error_of_pcre2) {
		EXPECT_EQ(static_cast<int>(match_error_codes::NoMatch), PCRE2_ERROR_NOMATCH);
		EXPECT_EQ(static_cast<int>(match_error_codes::Partial), PCRE2_ERROR_PARTIAL);
		EXPECT_EQ(static_cast<int>(match_error_codes::BadData), PCRE2_ERROR_BADDATA);
		EXPECT_EQ(static_cast<int>(match_error_codes::MixedTables), PCRE2_ERROR_MIXEDTABLES);
		EXPECT_EQ(static_cast<int>(match_error_codes::BadMagic), PCRE2_ERROR_BADMAGIC);
		EXPECT_EQ(static_cast<int>(match_error_codes::BadMode), PCRE2_ERROR_BADMODE);
		EXPECT_EQ(static_cast<int>(match_error_codes::BadOffset), PCRE2_ERROR_BADOFFSET);
		EXPECT_EQ(static_cast<int>(match_error_codes::BadOption), PCRE2_ERROR_BADOPTION);
		EXPECT_EQ(static_cast<int>(match_error_codes::BadReplacement), PCRE2_ERROR_BADREPLACEMENT);
		EXPECT_EQ(static_cast<int>(match_error_codes::BadUTFOffset), PCRE2_ERROR_BADUTFOFFSET);
		EXPECT_EQ(static_cast<int>(match_error_codes::Callout), PCRE2_ERROR_CALLOUT);
		EXPECT_EQ(static_cast<int>(match_error_codes::DfaBadRestart), PCRE2_ERROR_DFA_BADRESTART);
		EXPECT_EQ(static_cast<int>(match_error_codes::DfaRecurse), PCRE2_ERROR_DFA_RECURSE);
		EXPECT_EQ(static_cast<int>(match_error_codes::DfaUCond), PCRE2_ERROR_DFA_UCOND);
		EXPECT_EQ(static_cast<int>(match_error_codes::DfaUFunc), PCRE2_ERROR_DFA_UFUNC);
		EXPECT_EQ(static_cast<int>(match_error_codes::DfaUItem), PCRE2_ERROR_DFA_UITEM);
		EXPECT_EQ(static_cast<int>(match_error_codes::DfaWorkspaceSize), PCRE2_ERROR_DFA_WSSIZE);
		EXPECT_EQ(static_cast<int>(match_error_codes::Internal), PCRE2_ERROR_INTERNAL);
		EXPECT_EQ(static_cast<int>(match_error_codes::JITBadOption), PCRE2_ERROR_JIT_BADOPTION);
		EXPECT_EQ(static_cast<int>(match_error_codes::JITStackLimit), PCRE2_ERROR_JIT_STACKLIMIT);
		EXPECT_EQ(static_cast<int>(match_error_codes::MatchLimit), PCRE2_ERROR_MATCHLIMIT);
		EXPECT_EQ(static_cast<int>(match_error_codes::NoMemory), PCRE2_ERROR_NOMEMORY);
		EXPECT_EQ(static_cast<int>(match_error_codes::NoSubstring), PCRE2_ERROR_NOSUBSTRING);
		EXPECT_EQ(static_cast<int>(match_error_codes::NoUniqueSubstring), PCRE2_ERROR_NOUNIQUESUBSTRING);
		EXPECT_EQ(static_cast<int>(match_error_codes::Null), PCRE2_ERROR_NULL);
		EXPECT_EQ(static_cast<int>(match_error_codes::RecurseLoop), PCRE2_ERROR_RECURSELOOP);
		EXPECT_EQ(static_cast<int>(match_error_codes::DepthLimit), PCRE2_ERROR_DEPTHLIMIT);
		EXPECT_EQ(static_cast<int>(match_error_codes::Unavailable), PCRE2_ERROR_UNAVAILABLE);
		EXPECT_EQ(static_cast<int>(match_error_codes::Unset), PCRE2_ERROR_UNSET);
		EXPECT_EQ(static_cast<int>(match_error_codes::BadOffsetLimit), PCRE2_ERROR_BADOFFSETLIMIT);
		EXPECT_EQ(static_cast<int>(match_error_codes::BadRepEscape), PCRE2_ERROR_BADREPESCAPE);
		EXPECT_EQ(static_cast<int>(match_error_codes::RepMissingBrace), PCRE2_ERROR_REPMISSINGBRACE);
		EXPECT_EQ(static_cast<int>(match_error_codes::BadSubstitution), PCRE2_ERROR_BADSUBSTITUTION);
		EXPECT_EQ(static_cast<int>(match_error_codes::BadSubsPattern), PCRE2_ERROR_BADSUBSPATTERN);
		EXPECT_EQ(static_cast<int>(match_error_codes::TooManyReplace), PCRE2_ERROR_TOOMANYREPLACE);
		EXPECT_EQ(static_cast<int>(match_error_codes::BadSerializedData), PCRE2_ERROR_BADSERIALIZEDDATA);
		EXPECT_EQ(static_cast<int>(match_error_codes::HeapLimit), PCRE2_ERROR_HEAPLIMIT);
		EXPECT_EQ(static_cast<int>(match_error_codes::DfaUInvalidUTF), PCRE2_ERROR_DFA_UINVALID_UTF);
		EXPECT_EQ(static_cast<int>(match_error_codes::InvalidOffset), PCRE2_ERROR_INVALIDOFFSET);
		EXPECT_EQ(static_cast<int>(match_error_codes::JITUnsupported), PCRE2_ERROR_JIT_UNSUPPORTED);
		EXPECT_EQ(static_cast<int>(match_error_codes::ReplaceCase), PCRE2_ERROR_REPLACECASE);
		EXPECT_EQ(static_cast<int>(match_error_codes::TooLargeReplace), PCRE2_ERROR_TOOLARGEREPLACE);
		EXPECT_EQ(static_cast<int>(match_error_codes::DiffSubsPattern), PCRE2_ERROR_DIFFSUBSPATTERN);
		EXPECT_EQ(static_cast<int>(match_error_codes::DiffSubsSubject), PCRE2_ERROR_DIFFSUBSSUBJECT);
		EXPECT_EQ(static_cast<int>(match_error_codes::DiffSubsOffset), PCRE2_ERROR_DIFFSUBSOFFSET);
		EXPECT_EQ(static_cast<int>(match_error_codes::DiffSubsOptions), PCRE2_ERROR_DIFFSUBSOPTIONS);
		EXPECT_EQ(static_cast<int>(match_error_codes::BadBackslashK), PCRE2_ERROR_BAD_BACKSLASH_K);
#ifdef PCRE2_ERROR_PARTIALSUBS
		EXPECT_EQ(static_cast<int>(match_error_codes::PartialSubs), PCRE2_ERROR_PARTIALSUBS);
#endif
#ifdef PCRE2_ERROR_BADOFFSETLIMITVALUE
		EXPECT_EQ(static_cast<int>(match_error_codes::BadOffsetLimitValue), PCRE2_ERROR_BADOFFSETLIMITVALUE);
#endif
#ifdef PCRE2_ERROR_FRESHMATCHDATA
		EXPECT_EQ(static_cast<int>(match_error_codes::FreshMatchData), PCRE2_ERROR_FRESHMATCHDATA);
#endif
	}
} // namespace pcre2cpp::test
