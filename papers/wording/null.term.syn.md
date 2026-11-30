```{=latex}
\begingroup\RecustomVerbatimEnvironment{Highlighting}{Verbatim}{commandchars=\\\{\},fontsize=\small}
```

::: wording

## Header `<null_term>` synopsis [null.term.syn] {-}

```cpp
namespace std {
  struct null_sentinel_t {
    // @[null.term.sentinel]@, comparison
    template<input_iterator I> friend constexpr bool operator==(const I& it, null_sentinel_t);
  };

  inline constexpr null_sentinel_t null_sentinel{};

  template<contiguous_iterator I>
  class null_term_view : public ranges::view_interface<null_term_view<I>> {
    I $ptr${}; // exposition only

  public:
    // @[null.term.view]@, construction and access
    constexpr null_term_view() = default;
    constexpr explicit null_term_view(I ptr);

    constexpr I begin() const;
    constexpr null_sentinel_t end() const;
  };

  namespace views {
    // @[null.term.adaptor]@, range adaptor object

    inline constexpr $unspecified$ null_term;
  }
}
```

:::

```{=latex}
\endgroup
```
