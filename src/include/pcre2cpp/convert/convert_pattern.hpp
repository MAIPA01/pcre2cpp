/*
 * pcre2cpp - PCRE2 C++ wrapper
 *
 * Licensed under the BSD 3-Clause License with Attribution Requirement.
 * See the LICENSE file for details: https://github.com/MAIPA01/pcre2cpp/blob/main/LICENSE
 *
 * Copyright (c) 2025, Patryk Antosik (MAIPA01)
 *
 * PCRE2 library used by this project:
 * Copyright (c) 2016-2024, University of Cambridge.
 *
 * See the LICENSE_PCRE2 file for details: https://github.com/MAIPA01/pcre2cpp/blob/main/LICENSE_PCRE2
 */

#pragma once
#ifndef _PCRE2CPP_CONVERT_PATTERN_HPP_
#define _PCRE2CPP_CONVERT_PATTERN_HPP_

#include <pcre2cpp/config.hpp>

#include <pcre2cpp/errors/error.hpp>
#include <pcre2cpp/errors/error_codes.hpp>
#include <pcre2cpp/memory/general_context.hpp>
#include <pcre2cpp/types.hpp>
#include <pcre2cpp/utils/callbacks.hpp>
#include <pcre2cpp/utils/pcre2_data.hpp>

#include <mstd/enums.hpp>
#include <mstd/expected.hpp>
#include <mstd/flags.hpp>

#include <pcre2.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

/**
 * @defgroup pcre2cpp_convert convert
 * @ingroup pcre2cpp
 * @brief Conversion of glob and POSIX patterns to PCRE2 patterns (pcre2_pattern_convert)
 * (<pcre2cpp/convert/convert_pattern.hpp>).
 * @details The conversion is experimental in PCRE2 (its output can change between versions of PCRE2).
 * @{
 */
namespace pcre2cpp {
	/// @brief Type of the converted pattern and options of the conversion, combined into convert_options with operator|.
	enum class convert_options_bits : uint32_t { // NOLINT(performance-enum-size)
		/// @brief No options set
		None				= 0u,
		/// @brief The pattern is in UTF
		UTF					= PCRE2_CONVERT_UTF,
		/// @brief Do not check the pattern for UTF validity
		NoUTFCheck			= PCRE2_CONVERT_NO_UTF_CHECK,
		/// @brief POSIX basic regular expression
		PosixBasic			= PCRE2_CONVERT_POSIX_BASIC,
		/// @brief POSIX extended regular expression
		PosixExtended		= PCRE2_CONVERT_POSIX_EXTENDED,
		/// @brief Glob (shell wildcards: * and ? do not match the separator, ** does, [...])
		Glob				= PCRE2_CONVERT_GLOB,
		/// @brief Glob where * and ? can match the separator (includes Glob)
		GlobNoWildSeparator = PCRE2_CONVERT_GLOB_NO_WILD_SEPARATOR,
		/// @brief Glob without the special meaning of ** (includes Glob)
		GlobNoStarStar		= PCRE2_CONVERT_GLOB_NO_STARSTAR,
		/// @brief Every value of the enum (all bits which have a name, e.g. to check or to iterate them).
		All					= UTF | NoUTFCheck | PosixBasic | PosixExtended | Glob | GlobNoWildSeparator | GlobNoStarStar
	};

	/// @brief Returns the name of the value ("UNKNOWN" for a value without a name, e.g. more than one flag).
	[[nodiscard]] constexpr std::string_view to_string(const convert_options_bits value) noexcept {
			switch (value) {
			case convert_options_bits::None:				return "None";
			case convert_options_bits::UTF:					return "UTF";
			case convert_options_bits::NoUTFCheck:			return "NoUTFCheck";
			case convert_options_bits::PosixBasic:			return "PosixBasic";
			case convert_options_bits::PosixExtended:		return "PosixExtended";
			case convert_options_bits::Glob:				return "Glob";
			case convert_options_bits::GlobNoWildSeparator: return "GlobNoWildSeparator";
			case convert_options_bits::GlobNoStarStar:		return "GlobNoStarStar";
			case convert_options_bits::All:					return "All";
			}
		return "UNKNOWN";
	}

	/// @brief Set of convert options (mstd::flags of convert_options_bits).
	using convert_options = mstd::flags<convert_options_bits>;

	MSTD_FLAGS_OPERATORS(convert_options_bits)

	/**
	 * @brief Settings of a conversion (PCRE2 convert context): escape and separator characters of globs and the
	 * allocator.
	 * @details A setting which was not set keeps the default of PCRE2 (the getters return std::nullopt then): the escape
	 * character is a backslash (a grave accent on Windows) and the separator a slash (a backslash on Windows).
	 */
	class convert_context {
	private:
		/// @brief Escape character of globs.
		std::optional<char32_t> _glob_escape;
		/// @brief Separator of paths in globs.
		std::optional<char32_t> _glob_separator;
		/// @brief Allocator.
		general_context _general_context;

	public:
		/**
		 * @brief Sets the escape character of globs (0: no escape character, otherwise an ASCII punctuation character except
		 * !, *, -, :, ?, [, ] and ^).
		 * @param value escape character
		 * @return this context
		 */
		convert_context& set_glob_escape(const char32_t value) noexcept {
			_glob_escape = value;
			return *this;
		}

		/// @brief Returns the escape character of globs (std::nullopt: the default of PCRE2).
		[[nodiscard]] std::optional<char32_t> get_glob_escape() const noexcept { return _glob_escape; }

		/**
		 * @brief Sets the separator of paths in globs (a slash, a backslash or a dot).
		 * @param value separator
		 * @return this context
		 */
		convert_context& set_glob_separator(const char32_t value) noexcept {
			_glob_separator = value;
			return *this;
		}

		/// @brief Returns the separator of paths in globs (std::nullopt: the default of PCRE2).
		[[nodiscard]] std::optional<char32_t> get_glob_separator() const noexcept { return _glob_separator; }

		/**
		 * @brief Sets the allocator of the conversion.
		 * @param context allocator
		 * @return this context
		 */
		convert_context& set_general_context(general_context context) noexcept {
			_general_context = std::move(context);
			return *this;
		}

		/// @brief Returns the allocator of the conversion.
		[[nodiscard]] const general_context& get_general_context() const noexcept { return _general_context; }
	};

	/**
	 * @brief Converts a glob or a POSIX pattern to a PCRE2 pattern (pcre2_pattern_convert).
	 * @details The result is compiled like any other pattern, e.g. basic_regex(*result). A glob matches the
	 * whole text (the converted pattern is anchored).
	 * @tparam Utf UTF type of the pattern
	 * @param pattern glob or POSIX pattern
	 * @param opts type of the pattern (convert_options_bits::Glob, PosixBasic or PosixExtended) and options
	 * @param context escape and separator characters of globs and the allocator
	 * @return the PCRE2 pattern or the error (its offset is the offset in the converted pattern)
	 */
	template<utf_type Utf = default_utf_type>
	mstd::expected<typename utils::pcre2_data<Utf>::string_type, basic_error<Utf>> convert_pattern(
	  const typename utils::pcre2_data<Utf>::string_view_type pattern, const convert_options opts,
	  const convert_context& context = convert_context()
	) {
		using pcre2_data_t = utils::pcre2_data<Utf>;
		using char_type	   = typename pcre2_data_t::string_char_type;
		const auto error   = [](const int code, const size_t offset = basic_error<Utf>::bad_offset) -> auto {
			return mstd::unexpected(basic_error<Utf> { static_cast<error_codes>(code), offset });
		};

		struct deleter {
			void operator()(typename pcre2_data_t::convert_ctx_type* const ctx) const noexcept {
				pcre2_data_t::convert_context_free(ctx);
			}

			void operator()(typename pcre2_data_t::uchar_type* const converted) const noexcept {
				pcre2_data_t::converted_pattern_free(converted);
			}
		};

		std::unique_ptr<typename pcre2_data_t::convert_ctx_type, deleter> native(
		  pcre2_data_t::convert_context_create(context.get_general_context().template get_native<Utf>())
		);
		utils::rethrow_pending_exception();
			if (native == nullptr) { return error(PCRE2_ERROR_NOMEMORY); }
			if (const auto escape = context.get_glob_escape()) {
					if (const int code = pcre2_data_t::set_glob_escape(native.get(), static_cast<uint32_t>(*escape)); code != 0) {
						return error(code);
					}
			}
			if (const auto separator = context.get_glob_separator()) {
					if (const int code = pcre2_data_t::set_glob_separator(native.get(), static_cast<uint32_t>(*separator));
					  code != 0) {
						return error(code);
					}
			}

		typename pcre2_data_t::uchar_type* buffer = nullptr;
		size_t length							  = 0;
		const int code = pcre2_data_t::pattern_convert(utils::text_ptr<Utf>(pattern), pattern.size(), opts.value(), &buffer,
		  &length, native.get());
		const std::unique_ptr<typename pcre2_data_t::uchar_type, deleter> owner(buffer);
		utils::rethrow_pending_exception();
			if (code != 0) { return error(code, length); }
		return typename pcre2_data_t::string_type(reinterpret_cast<const char_type*>(buffer), length);
	}
} // namespace pcre2cpp

/// @}

/// @cond
// values of the enumerators: to_string(convert_options) uses also the names of two bits ("GlobNoStarStar")
template<>
inline constexpr auto mstd::enum_values<pcre2cpp::convert_options_bits> = std::array {
	pcre2cpp::convert_options_bits::UTF,
	pcre2cpp::convert_options_bits::NoUTFCheck,
	pcre2cpp::convert_options_bits::PosixBasic,
	pcre2cpp::convert_options_bits::PosixExtended,
	pcre2cpp::convert_options_bits::Glob,
	pcre2cpp::convert_options_bits::GlobNoWildSeparator,
	pcre2cpp::convert_options_bits::GlobNoStarStar,
};
/// @endcond

#endif // _PCRE2CPP_CONVERT_PATTERN_HPP_
