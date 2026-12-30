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
#ifndef _PCRE2CPP_REGEX_CACHE_HPP_
#define _PCRE2CPP_REGEX_CACHE_HPP_

#include <pcre2cpp/config.hpp>

#include <pcre2cpp/errors/error.hpp>
#include <pcre2cpp/regex/compile_context.hpp>
#include <pcre2cpp/regex/compile_options.hpp>
#include <pcre2cpp/regex/jit_options.hpp>
#include <pcre2cpp/regex/regex.hpp>
#include <pcre2cpp/types.hpp>
#include <pcre2cpp/utils/pcre2_data.hpp>

#include <mstd/expected.hpp>
#include <mstd/hash.hpp>

#include <cstddef>
#include <list>
#include <mutex>
#include <optional>
#include <unordered_map>

/**
 * @defgroup pcre2cpp_regex_regex_cache regex_cache
 * @ingroup pcre2cpp_regex
 * @brief Cache of compiled patterns (<pcre2cpp/regex/regex_cache.hpp>).
 * @{
 */
namespace pcre2cpp {
	/**
	 * @brief Optional cache of compiled patterns: a pattern used many times (e.g. read from a configuration or created
	 * in a loop) is compiled (and JIT compiled) only once.
	 * @details get() returns a copy of the cached regex (the copy shares the compiled pattern, it does not compile
	 * again). The least recently used pattern is removed when the cache is full. Invalid patterns are not kept. The cache
	 * can be used by many threads at the same time (a pattern is compiled outside of the lock). Regexes created with
	 * the constructor of basic_regex are not affected by any cache.
	 * @code
	 * pcre2cpp::regex_cache cache(64, pcre2cpp::jit_options_bits::Complete);
	 * for (const auto& [pattern, text] : rules) {
	 *     if (cache.get(pattern).match(text)) { ... } // compiled once for every pattern
	 * }
	 * @endcode
	 * @tparam Utf UTF type of the patterns
	 */
	template<utf_type Utf = default_utf_type>
	class basic_regex_cache {
	public:
		/// @brief Regex of the cache.
		using regex_type						 = basic_regex<Utf>;
		/// @brief String view type of the UTF type.
		using string_view_type					 = typename utils::pcre2_data<Utf>::string_view_type;

		/// @brief Number of patterns kept by default.
		static constexpr size_t default_capacity = 128;

	private:
		using _string_type = typename utils::pcre2_data<Utf>::string_type;

		/// @brief Pattern and compile options of a cached regex.
		struct _key {
			/// @brief Pattern (a view of the pattern of the entry).
			string_view_type pattern;
			/// @brief Compile options.
			compile_options options;

			/// @brief Returns true for the same pattern and options.
			[[nodiscard]] friend bool operator==(const _key& left, const _key& right) noexcept {
				return left.options == right.options && left.pattern == right.pattern;
			}
		};

		/// @brief Hash of a key.
		struct _key_hash {
			/// @brief Returns the hash of the key.
			[[nodiscard]] size_t operator()(const _key& key) const noexcept {
				return mstd::hash_combine(key.pattern, key.options);
			}
		};

		/// @brief Cached regex with its own copy of the pattern.
		struct _entry {
			/// @brief Pattern.
			_string_type pattern;
			/// @brief Compile options.
			compile_options options;
			/// @brief Compiled regex.
			regex_type regex;
		};

		using _entries_type = std::list<_entry>;

		/// @brief Guards the entries, the index and the capacity.
		mutable std::mutex _mutex;
		/// @brief Entries from the most to the least recently used.
		_entries_type _entries;
		/// @brief Entries by pattern and options.
		std::unordered_map<_key, typename _entries_type::iterator, _key_hash> _index;
		/// @brief Maximum number of kept patterns (0: nothing is kept).
		size_t _capacity;
		/// @brief Compile context of every pattern (std::nullopt: the default settings).
		std::optional<compile_context> _context;
		/// @brief Match modes compiled with JIT (jit_options_bits::None: no JIT).
		jit_options _jit;

		/// @brief Returns the cached regex of the key as the most recently used one (nullptr when not cached). Called
		/// with the lock.
		[[nodiscard]] const regex_type* _touch(const _key& key) noexcept {
			const auto found = _index.find(key);
				if (found == _index.end()) { return nullptr; }
			_entries.splice(_entries.begin(), _entries, found->second);
			return &found->second->regex;
		}

		/// @brief Removes the least recently used entries above the capacity. Called with the lock.
		void _trim() noexcept {
				while (_entries.size() > _capacity) {
					const _entry& last = _entries.back();
					_index.erase(_key { last.pattern, last.options });
					_entries.pop_back();
				}
		}

	public:
		/**
		 * @brief Creates a cache of patterns compiled with the default settings.
		 * @param capacity maximum number of kept patterns (0: nothing is kept)
		 * @param jit match modes compiled with JIT (jit_options_bits::None: no JIT)
		 */
		explicit basic_regex_cache(const size_t capacity = default_capacity,
		  const jit_options jit							 = jit_options_bits::None) noexcept
			: _capacity(capacity), _jit(jit) {}

		/**
		 * @brief Creates a cache of patterns compiled with a compile context (copied).
		 * @param capacity maximum number of kept patterns (0: nothing is kept)
		 * @param context compile context of every pattern
		 * @param jit match modes compiled with JIT (jit_options_bits::None: no JIT)
		 */
		basic_regex_cache(const size_t capacity, const compile_context& context, const jit_options jit = jit_options_bits::None)
			: _capacity(capacity), _context(context), _jit(jit) {}

		basic_regex_cache(const basic_regex_cache&)			   = delete;
		basic_regex_cache(basic_regex_cache&&)				   = delete;
		basic_regex_cache& operator=(const basic_regex_cache&) = delete;
		basic_regex_cache& operator=(basic_regex_cache&&)	   = delete;
		/// @brief Destructor.
		~basic_regex_cache() noexcept						   = default;

		/**
		 * @brief Returns the regex of a pattern: a copy of the cached one or a newly compiled one (then kept).
		 * @param pattern pattern written in the program (try_get: a pattern from outside of it)
		 * @param opts compile options
		 * @return regex of the pattern
		 * @throws any exception thrown by the recursion guard of the compile context
		 */
		[[nodiscard]] regex_type get(const string_view_type pattern, const compile_options opts = compile_options_bits::None) {
				if (auto expression = try_get(pattern, opts)) { return *std::move(expression); }
			// the constructor reports the error
			return _context ? regex_type(pattern, opts, *_context) : regex_type(pattern, opts);
		}

		/**
		 * @brief Returns the regex of a pattern which can be wrong, e.g. from a user (like basic_regex::try_compile).
		 * @param pattern pattern
		 * @param opts compile options
		 * @return regex of the pattern or the error with its offset in the pattern
		 * @throws any exception thrown by the recursion guard of the compile context
		 */
		mstd::expected<regex_type, basic_error<Utf>> try_get(const string_view_type pattern,
		  const compile_options opts = compile_options_bits::None) {
			const _key key { pattern, opts };
			{
				const std::scoped_lock lock(_mutex);
					if (const regex_type* const cached = _touch(key)) { return *cached; }
			}
			auto expression =
			  _context ? regex_type::try_compile(pattern, opts, *_context) : regex_type::try_compile(pattern, opts);
				if (!expression) { return expression; }
			static_cast<void>(expression->jit_compile(_jit));
			const std::scoped_lock lock(_mutex);
				// another thread could compile the same pattern in the meantime
				if (const regex_type* const cached = _touch(key)) { return *cached; }
				if (_capacity == 0) { return expression; }
			// an exception of an allocation leaves the cache unchanged
			_entries_type added;
			added.push_front(_entry { _string_type(pattern), key.options, *expression });
			_index.emplace(_key { added.front().pattern, key.options }, added.begin());
			_entries.splice(_entries.begin(), added);
			_trim();
			return expression;
		}

		/// @brief Returns the number of kept patterns.
		[[nodiscard]] size_t size() const noexcept {
			const std::scoped_lock lock(_mutex);
			return _entries.size();
		}

		/// @brief Returns the maximum number of kept patterns.
		[[nodiscard]] size_t get_capacity() const noexcept {
			const std::scoped_lock lock(_mutex);
			return _capacity;
		}

		/**
		 * @brief Sets the maximum number of kept patterns (the least recently used ones above it are removed).
		 * @param capacity maximum number of kept patterns (0: nothing is kept)
		 */
		void set_capacity(const size_t capacity) noexcept {
			const std::scoped_lock lock(_mutex);
			_capacity = capacity;
			_trim();
		}

		/// @brief Removes every kept pattern (regexes returned before stay valid).
		void clear() noexcept {
			const std::scoped_lock lock(_mutex);
			_index.clear();
			_entries.clear();
		}
	};

	/// @brief basic_regex_cache for the default UTF type (also u8regex_cache, u16regex_cache and u32regex_cache).
	_PCRE2CPP_UTF_ALIASES(basic_regex_cache, regex_cache);
} // namespace pcre2cpp

/// @}

#endif // _PCRE2CPP_REGEX_CACHE_HPP_
