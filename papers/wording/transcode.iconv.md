```{=latex}
\begingroup\RecustomVerbatimEnvironment{Highlighting}{Verbatim}{commandchars=\\\{\},fontsize=\small}
```

::: wording

## iconv adaptors [transcode.iconv] {-}

```cpp
const R& base() const& noexcept;
```

[#]{.pnum} *Returns*: `$base$`.

```cpp
R base() &&;
```

[#]{.pnum} *Returns*: `std::move($base$)`.

```cpp
const R& base() const& noexcept;
```

[#]{.pnum} *Returns*: `$base$`.

```cpp
R base() &&;
```

[#]{.pnum} *Returns*: `std::move($base$)`.

```cpp
inline constexpr size_t iconv_min_buffer_size = 4;
```

[#]{.pnum} *Remarks*: The smallest output buffer `iconv_transcode_view` accepts. An `iconv` implementation can still report `E2BIG` without producing a byte when a destination encoding needs a larger indivisible output unit.

```cpp
inline constexpr size_t iconv_default_buffer_size = 256;
```

[#]{.pnum} *Remarks*: The size of the output buffer each iterator of an iconv view holds, when the program does not choose one.

```cpp
inline constexpr size_t iconv_max_name_size = 63;
```

[#]{.pnum} *Remarks*: The longest encoding name, in bytes, an iconv view keeps. A view copies the names it is given, so they need not outlive it; a longer name is not opened, and the view behaves as if `open` had failed.

[#]{.pnum} *Remarks*: The three POSIX `iconv` entry points a view calls, as a value the program supplies.  `open` opens a conversion descriptor, `convert` converts, and `close` closes it; each has the signature and the semantics POSIX gives the function of the same name.

[#]{.pnum} The facilities in this subclause are provided only when a POSIX-conforming `iconv` interface, including the required constants and typedefs, is available.  The interface may be supplied by the operating system or by a third-party library.  The type `iconv_t` is the type supplied by that interface and denotes its conversion descriptors.

[#]{.pnum} *Remarks*: `iconv_transcode_view<IconvFns, R, N>` presents the bytes of `R` converted from the encoding named by `$from$` to the encoding named by `$to$`, one element per output byte, using the `iconv` implementation `IconvFns` names.  Conversion is lazy and proceeds in batches of at most `N` bytes: an iterator converts into a buffer of its own, yields those bytes, and converts again.

[#]{.pnum} What the encoding names mean, which pairs convert, and what a conversion does with input the source encoding does not allow are determined by the supplied `iconv` interface, not this specification.

[#]{.pnum} A conversion failure is reported as `iconv_error` ([transcode.errors]).

[#]{.pnum} Each iterator owns its output buffer, so iterators of the same or of different views may be used at the same time. `$iconv-name$<M>` holds a copy of an encoding name of at most `M` bytes, or records that the name was longer. If `iconv` reports `E2BIG` without producing a byte, the range ends because its `char` value type has no error channel.  A program that needs to detect that condition uses `iconv_transcode_or_error`, which reports `iconv_error::output_full` instead.

```cpp
explicit iconv_transcode_view(R base, IconvFns fns, const char* from, const char* to);
```

[#]{.pnum} *Effects*: Initializes the view with `std::move(base)`, `std::move(fns)`, and copies of the strings `from` and `to` points to.  No conversion descriptor is opened: `begin` opens one.

```cpp
$iterator$ begin();
```

[#]{.pnum} *Returns*: An `$iterator$` over `$base$` holding a conversion descriptor opened by `$fns$.open($to$, $from$)`, or holding none, as if `open` had failed, if either name is longer than `iconv_max_name_size`.

[#]{.pnum} *Remarks*: Each call opens a descriptor, so a view converts once per `begin`. The iterator owns the descriptor and closes it, which is what makes the adaptor leak-free where the POSIX interface is not.

```cpp
default_sentinel_t end() const;
```

[#]{.pnum} *Returns*: `default_sentinel`.

[#]{.pnum} *Remarks*: `iconv_transcode_or_error_view<IconvFns, R, N>` is `iconv_transcode_view` ([transcode.iconv]) with the errors reported rather than skipped: its value type is `expected<char, iconv_error>`, and a conversion failure is an element holding the `iconv_error` POSIX reported rather than input the range passes over. `N` has no minimum.  If a buffer of `N` bytes cannot hold one indivisible conversion or flush unit, the view reports `iconv_error::output_full`.

```cpp
explicit iconv_transcode_or_error_view(R base, IconvFns fns, const char* from, const char* to);
```

[#]{.pnum} *Effects*: Initializes the view with `std::move(base)`, `std::move(fns)`, and copies of the strings `from` and `to` points to.

```cpp
$iterator$ begin();
```

[#]{.pnum} *Returns*: An `$iterator$` over `$base$` holding a conversion descriptor opened by `$fns$.open($to$, $from$)`, or holding none, as if `open` had failed, if either name is longer than `iconv_max_name_size`.

```cpp
default_sentinel_t end() const;
```

[#]{.pnum} *Returns*: `default_sentinel`.

```cpp
inline iconv_functions make_real_iconv_fns() noexcept;
```

[#]{.pnum} *Returns*: An `iconv_functions` whose members are the `iconv_open`, `iconv` and `iconv_close` functions supplied by the available POSIX-conforming `iconv` interface.

```cpp
template<size_t N = iconv_default_buffer_size>
  inline $see below$ iconv_transcode(const char* from, const char* to);
```

[#]{.pnum} *Constraints*: `N >= iconv_min_buffer_size` is `true`.

[#]{.pnum} *Returns*: A range adaptor object.  Given a subexpression `E` that models `legacy_byte_range`, `iconv_transcode<N>(from, to)(E)` and `E | iconv_transcode<N>(from, to)` are each expression-equivalent to an `iconv_transcode_view<iconv_functions, views::all_t<decltype((E))>, N>` ([transcode.iconv]) over `E`, `make_real_iconv_fns()`, `from` and `to`.

```cpp
template<size_t N = iconv_default_buffer_size>
  inline $see below$ iconv_transcode_or_error(const char* from, const char* to);
```

[#]{.pnum} *Returns*: `iconv_transcode<N>(from, to)` with the errors reported rather than skipped: the view it adapts to has value type `expected<char, iconv_error>`.

[#]{.pnum} *Remarks*: Unlike `iconv_transcode`, this adaptor accepts any `N`.  If `iconv` reports `E2BIG` without producing output, the adapted view reports `iconv_error::output_full`.

```cpp
template<typename Container = string, typename IconvFns, legacy_byte_range R>
  Container iconv_transcode_to(R&& source, const char* from, const char* to, IconvFns fns);
```

[#]{.pnum} *Returns*: A `Container` holding the bytes of `source` converted from `from` to `to` by `fns`.  Input the conversion does not accept is skipped, as it is by `iconv_transcode_view` ([transcode.iconv]).  The result is empty when the conversion descriptor cannot be opened -- which is what `iconv_open` failing means, and is not distinguishable here from an empty input.  An unexpected system failure ends conversion and returns the bytes produced before the failure.  Use `iconv_transcode_to_or_error` when either distinction matters.

```cpp
template<typename Container = string, legacy_byte_range R>
  Container iconv_transcode_to(R&& source, const char* from, const char* to);
```

[#]{.pnum} *Returns*: `iconv_transcode_to<Container>(std::forward<R>(source), from, to, make_real_iconv_fns())`.

```cpp
template<typename IconvFns, legacy_byte_range R, output_iterator<char> Output>
  Output iconv_transcode_into(R&& source, const char* from, const char* to, Output output,
                              IconvFns fns);
```

[#]{.pnum} *Effects*: Converts the bytes of `source` from `from` to `to` by `fns` and writes them through `output`.

[#]{.pnum} *Returns*: The value of `output` after the last byte written.

[#]{.pnum} *Remarks*: If the conversion descriptor cannot be opened, no bytes are written and the unchanged iterator is returned.  This is not distinguishable from empty input; use `iconv_transcode_to_or_error` when the distinction matters.  An unexpected system failure similarly returns the iterator after the last byte successfully written.

```cpp
template<legacy_byte_range R, output_iterator<char> Output>
  Output iconv_transcode_into(R&& source, const char* from, const char* to, Output output);
```

[#]{.pnum} *Returns*: `iconv_transcode_into(std::forward<R>(source), from, to, std::move(output), make_real_iconv_fns())`.

```cpp
template<typename Container = string, typename IconvFns, legacy_byte_range R>
  expected<Container, iconv_error> iconv_transcode_to_or_error(R&& source, const char* from,
                                                               const char* to, IconvFns fns);
```

[#]{.pnum} *Returns*: A `Container` holding the converted bytes, or the first `iconv_error` the conversion reported.

[#]{.pnum} *Remarks*: This is the eager form of `iconv_transcode_or_error` ([transcode.iconv]): it stops at the first failure rather than skipping it, which is the difference between a conversion a program wants to know about and one it wants to get through.

```cpp
template<typename Container = string, legacy_byte_range R>
  expected<Container, iconv_error> iconv_transcode_to_or_error(R&& source, const char* from,
                                                               const char* to);
```

[#]{.pnum} *Returns*: `iconv_transcode_to_or_error<Container>(std::forward<R>(source), from, to, make_real_iconv_fns())`.

### Classes `iconv_transcode_view::iterator` and `iconv_transcode_or_error_view::iterator` [transcode.iconv.iterator] {-}

```cpp
$iterator$($iterator$&&) noexcept;
```

[#]{.pnum} *Effects*: Takes over `other`'s conversion descriptor and leaves `other` holding none.

[#]{.pnum} *Remarks*: The iterator is move-only.  A conversion descriptor is an OS-owned handle that cannot be duplicated, so copying one would either close it twice or leak it.

```cpp
$iterator$& operator=($iterator$&&) noexcept;
```

[#]{.pnum} *Effects*: Closes the descriptor `*this` holds, if any, then takes over `other`'s and leaves `other` holding none.

[#]{.pnum} *Returns*: `*this`.

```cpp
~$iterator$();
```

[#]{.pnum} *Effects*: Closes the conversion descriptor, if `*this` holds one.

```cpp
char operator*() const;
```

[#]{.pnum} *Returns*: The converted byte at the current position of the output buffer.

```cpp
$iterator$& operator++();
```

[#]{.pnum} *Effects*: Advances to the next converted byte, converting more input when the buffer is exhausted; if no input and no unconverted bytes remain, makes `*this` equal to `default_sentinel`.

[#]{.pnum} *Returns*: `*this`.

[#]{.pnum} *Remarks*: Input the conversion does not accept is skipped one byte at a time -- what POSIX reports as `EILSEQ` -- so the range ends where the input does rather than at the first byte a converter refuses.  A program that needs to know *that* it happened uses `iconv_transcode_or_error` ([transcode.iconv]).

```cpp
void operator++(int);
```

[#]{.pnum} *Effects*: Equivalent to:

```cpp
++*this;
```

```cpp
$iterator$($iterator$&&) noexcept;
```

[#]{.pnum} *Effects*: Takes over `other`'s conversion descriptor and leaves `other` holding none.

```cpp
$iterator$& operator=($iterator$&&) noexcept;
```

[#]{.pnum} *Effects*: Closes the descriptor `*this` holds, if any, then takes over `other`'s and leaves `other` holding none.

[#]{.pnum} *Returns*: `*this`.

```cpp
~$iterator$();
```

[#]{.pnum} *Effects*: Closes the conversion descriptor, if `*this` holds one.

```cpp
expected<char, iconv_error> operator*() const;
```

[#]{.pnum} *Returns*: The converted byte at the current position of the output buffer, or the `iconv_error` the conversion reported there.

```cpp
$iterator$& operator++();
```

[#]{.pnum} *Effects*: Advances to the next element, converting more input when the buffer is exhausted; if no input and no unconverted bytes remain, makes `*this` equal to `default_sentinel`.

[#]{.pnum} *Returns*: `*this`.

```cpp
void operator++(int);
```

[#]{.pnum} *Effects*: Equivalent to:

```cpp
++*this;
```

:::

```{=latex}
\endgroup
```
