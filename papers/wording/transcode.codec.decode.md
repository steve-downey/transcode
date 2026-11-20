::: wording

## Class template `decode_view` [transcode.codec.decode] {-}

```cpp
constexpr const R& base() const& noexcept;
```

[#]{.pnum} *Returns*: `$base$`.

```cpp
constexpr R base() &&;
```

[#]{.pnum} *Returns*: `std::move($base$)`.

[#]{.pnum} *Remarks*: `decode_view<Codec, R, E>` presents the bytes of `R` as the Unicode scalar values `Codec` decodes them to, and decodes lazily.  When `E` is `error_mode::replacement`, its value type is `char32_t` and a decoding error yields U+FFFD.  When `E` is `error_mode::report`, its value type is `expected<char32_t, whatwg::error>` and a decoding error yields an element holding the error.  The view does not validate a successful `code_point`; the program-supplied `Codec` is responsible for returning Unicode scalar values as required by `text_decoder`.

[#]{.pnum} The view models `random_access_range` when `Codec` models `single_byte_text_decoder` and `R` models `random_access_range`. When it does, a byte whose value is `0x80` or above and for which `Codec::decode_byte` returns U+FFFD is reported as `whatwg::error::invalid_byte` in report mode and yields U+FFFD in replacement mode.  This follows from the U+FFFD reservation required by `single_byte_text_decoder` ([transcode.codec.reqs]).

```cpp
constexpr explicit decode_view(R base, Codec codec = {});
```

[#]{.pnum} *Effects*: Initializes `$base$` with `std::move(base)` and `$codec$` with `codec`.

```cpp
constexpr $iterator$ begin();
```

[#]{.pnum} *Returns*: An `$iterator$` over `$base$` and a copy of `$codec$`, positioned at its first decoded element.

```cpp
constexpr $iterator$ begin() const;
```

[#]{.pnum} *Constraints*: `R` models `$const-iterator-compatible-range$` and `R` models `$const-sentinel-compatible-range$`.

[#]{.pnum} *Returns*: An `$iterator$` over `$base$` and a copy of `$codec$`, positioned at its first decoded element.

```cpp
constexpr $iterator$ end();
```

[#]{.pnum} *Constraints*: `R` models `forward_range` and `R` models `common_range`.

[#]{.pnum} *Returns*: An `$iterator$` that compares equal to an iterator that has decoded every element of `$base$`.

```cpp
constexpr $iterator$ end() const;
```

[#]{.pnum} *Constraints*:

- [#.#]{.pnum} `const R` models `forward_range`,
- [#.#]{.pnum} `const R` models `common_range`,
- [#.#]{.pnum} `R` models `$const-iterator-compatible-range$`,
- [#.#]{.pnum} `R` models `$const-sentinel-compatible-range$`.

[#]{.pnum} *Returns*: An `$iterator$` that compares equal to an iterator that has decoded every element of `$base$`.

```cpp
constexpr default_sentinel_t end() const;
```

[#]{.pnum} *Returns*: `default_sentinel`.

```cpp
template<text_decoder Codec>
  constexpr $see below$ decode(Codec codec = {});
```

[#]{.pnum} *Returns*: A range adaptor object over `codec`.  Given a subexpression `E` that models `legacy_byte_range`, `decode(codec)(E)` and `E | decode(codec)` are each expression-equivalent to a `decode_view<Codec, views::all_t<decltype((E))>>` over `E` and a copy of `codec`.  An `E` of array type is ill-formed.

```cpp
template<text_decoder Codec>
  constexpr $see below$ decode_or_error(Codec codec = {});
```

[#]{.pnum} *Returns*: `decode(codec)` with `error_mode::report`: the view it adapts to has value type `expected<char32_t, whatwg::error>`, and a decoding error is the error rather than U+FFFD.

### Class `decode_view::iterator` [transcode.codec.decode.iterator] {-}

```cpp
constexpr $iterator$(base_iter current, base_sent end, Codec codec);
```

[#]{.pnum} *Effects*: Initializes `$current$` with `std::move(current)`, `$end$` with `std::move(end)` and the iterator's own copy of the codec with `codec`, then decodes the first element.  When `Codec` models `bom_aware_text_decoder` and `current != end`, that element is decoded by `decode_first`, and, if its result has `is_empty`, decoding goes on as `operator++` does.

```cpp
constexpr const base_iter& base() const noexcept;
```

[#]{.pnum} *Constraints*: `R` models `forward_range`.

[#]{.pnum} *Returns*: The iterator into `R` at the first byte of the input decoded to produce the current element.  The bytes of any preceding `decode_one` or `decode_first` results with `is_empty`, such as an escape sequence or a byte order mark, count as input to the element that follows them, including an element yielded by `flush()`.  For an iterator equal to `end()`, it is the end of the base range.

[#]{.pnum} *Remarks*: As a consequence, the inputs of successive elements are adjacent and together are the whole base range, except for bytes after the last element that yielded nothing.

```cpp
constexpr auto base_code_units() const;
```

[#]{.pnum} *Constraints*: `R` models `forward_range`.

[#]{.pnum} *Returns*: `subrange(base(), $current$)`, the bytes decoded to produce the current element.  When the next element exists, `$current$` is where decoding of it begins, so this is `subrange(base(), ranges::next(*this).base())`.

[#]{.pnum} *Remarks*: The range is empty for an element that a codec yields without consuming input, such as the second of two scalar values that one byte sequence decodes to, or the second of two elements yielded by `flush()`.

```cpp
constexpr result_t operator*() const;
```

[#]{.pnum} *Returns*: `$value$`.

```cpp
constexpr $iterator$& operator++();
```

[#]{.pnum} *Effects*: Decodes the next element of the base range, or, if none remains, makes `*this` equal to `end()`.  A `decode_one` result with `is_empty` yields no element and decoding goes on.  When `Codec` models `flushable_text_decoder`, exhausting the base range calls `flush()`, and calls it again after each engaged result, yielding what it returns until it returns `nullopt` or a result with `is_empty`.

[#]{.pnum} *Returns*: `*this`.

```cpp
constexpr $iterator$ operator++(int);
```

[#]{.pnum} *Constraints*: `R` models `forward_range`.

[#]{.pnum} *Effects*: Equivalent to:

```cpp
auto tmp = *this;
++*this;
return tmp;
```

```cpp
constexpr void operator++(int);
```

[#]{.pnum} *Constraints*: `ranges::forward_range<R>` is `false`.

[#]{.pnum} *Effects*: Equivalent to:

```cpp
++*this;
```

:::
