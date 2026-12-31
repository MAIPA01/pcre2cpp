# Offsets of a match {#offsets_page}

All offsets and sizes are in code units of the UTF type (bytes for UTF-8, `char16_t` for UTF-16, `char32_t` for UTF-32).
A match result has three kinds of offsets:

- **global offset** - from the beginning of the searched text (`get_result_global_offset()`,
  `get_sub_result_global_offset()`),
- **relative offset** - from the search offset passed to `match` (`get_result_relative_offset()`,
  `get_sub_result_relative_offset()`),
- **in result offset** - from the beginning of the matched value, only for groups (`get_sub_result_in_result_offset()`).

`bad_offset` (`basic_match_result::bad_offset`) is returned for a value that does not exist (no match, a group without
value).

![Offsets of a match result](offsets_graph.png)
