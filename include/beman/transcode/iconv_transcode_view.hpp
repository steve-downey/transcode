// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#ifndef INCLUDE_BEMAN_TRANSCODE_ICONV_TRANSCODE_VIEW_HPP
#define INCLUDE_BEMAN_TRANSCODE_ICONV_TRANSCODE_VIEW_HPP

#include <beman/transcode/config.hpp>

#include <beman/transcode/concepts.hpp>
#include <beman/transcode/error.hpp>
#include <beman/transcode/detail/iconv_name.hpp>

#include <iconv.h>
#include <cassert>
#include <cerrno>

#if !BEMAN_TRANSCODE_USE_MODULES()
    #include <algorithm>
    #include <array>
    #include <iterator>
    #include <memory>
    #include <ranges>
    #include <utility>

#endif
namespace beman::transcoding {

// \ref{transcode.iconv}, iconv adaptors

//! \omit
inline constexpr size_t iconv_error_rc = static_cast<size_t>(-1);

//! \remarks The smallest output buffer `iconv_transcode_view` accepts.
//! An `iconv` implementation can still report `E2BIG` without producing a
//! byte when a destination encoding needs a larger indivisible output unit.
inline constexpr size_t iconv_min_buffer_size = 4;

//! \remarks The size of the output buffer each iterator of an iconv view
//! holds, when the program does not choose one.
inline constexpr size_t iconv_default_buffer_size = 256;

//! \remarks The longest encoding name, in bytes, an iconv view keeps.
//! A view copies the names it is given, so they need not outlive it; a longer
//! name is not opened, and the view behaves as if `open` had failed.
inline constexpr size_t iconv_max_name_size = 63;

namespace detail {

//! \omit
enum class iconv_flush_state { not_started, in_progress, done };

} // namespace detail

//! \at transcode.iconv
//! \remarks The three POSIX `iconv` entry points a view calls, as a value the
//! program supplies.  `open` opens a conversion descriptor, `convert`
//! converts, and `close` closes it; each has the signature and the semantics
//! POSIX gives the function of the same name.
//!
//! The facilities in this subclause are provided only when a POSIX-conforming
//! `iconv` interface, including the required constants and typedefs, is
//! available.  The interface may be supplied by the operating system or by a
//! third-party library.  The type `iconv_t` is the type supplied by that
//! interface and denotes its conversion descriptors.
struct iconv_functions {
    iconv_t (*open)(const char* tocode, const char* fromcode);
    size_t (*convert)(iconv_t cd, char** inbuf, size_t* inbytesleft, char** outbuf, size_t* outbytesleft);
    int (*close)(iconv_t cd);
};

// iconv_transcode_view<IconvFns, R>
//
// Adapts an input range R of legacy bytes into a byte-by-byte output range
// in the target encoding, using an injected iconv-compatible callable set.
// The iterator is intentionally move-only: iconv_t is an OS-managed opaque
// handle that cannot be copied or shared.
//
// Each iterator holds its own output buffer of N bytes, so the view
// allocates nothing and two iterators never share one.
//! \at transcode.iconv
//! \remarks `iconv_transcode_view<IconvFns, R, N>` presents the bytes of `R`
//! converted from the encoding named by `from` to the encoding named by `to`,
//! one element per output byte, using the `iconv` implementation `IconvFns`
//! names.  Conversion is lazy and proceeds in batches of at most `N` bytes:
//! an iterator converts into a buffer of its own, yields those bytes, and
//! converts again.
//!
//! What the encoding names mean, which pairs convert, and what a conversion
//! does with input the source encoding does not allow are determined by the
//! supplied `iconv` interface, not this specification.
//!
//! A conversion failure is reported as `iconv_error`
//! \iref{transcode.errors}.
//!
//! Each iterator owns its output buffer, so iterators of the same or of
//! different views may be used at the same time.
//! `$iconv-name$<M>` holds a copy of an encoding name of at most `M`
//! bytes, or records that the name was longer.
//! If `iconv` reports `E2BIG` without producing a byte, the range ends because
//! its `char` value type has no error channel.  A program that needs to detect
//! that condition uses `iconv_transcode_or_error`, which reports
//! `iconv_error::output_full` instead.
template <typename IconvFns, std::ranges::input_range R, size_t N = iconv_default_buffer_size>
    requires legacy_byte_range<R> && (N >= iconv_min_buffer_size)
class iconv_transcode_view : public std::ranges::view_interface<iconv_transcode_view<IconvFns, R, N>> {
    //! \expos
    R base_;
    //! \expos
    IconvFns fns_;
    //! \expos
    beman::transcoding::detail::iconv_name<iconv_max_name_size> from_;
    //! \expos
    beman::transcoding::detail::iconv_name<iconv_max_name_size> to_;

  public:
    //! \expos
    //! \seebelow
    class iterator {
        using base_iter = std::ranges::iterator_t<R>;
        using base_sent = std::ranges::sentinel_t<R>;

        //! \expos
        iconv_t handle_;
        //! \expos
        IconvFns fns_;
        //! \expos
        std::array<char, N> buffer_{};
        //! \expos
        char* output_pos_;
        //! \expos
        char* output_end_;
        // Accumulates unconsumed input bytes across load() calls so that
        // multi-byte sequences can be assembled before passing to iconv.
        //! \expos
        char staging_[64];
        //! \expos
        size_t staging_len_{0};
        //! \expos
        base_iter current_;
        //! \expos
        base_sent end_;
        //! \expos
        bool done_;
        //! \expos
        detail::iconv_flush_state flush_state_{detail::iconv_flush_state::not_started};
        //! \expos
        bool stop_after_output_{false};

        // Fills output_pos_/output_end_ with the next batch of converted bytes.
        // Handles EINVAL (incomplete sequence) by accumulating more input, and
        // E2BIG/EILSEQ by yielding partial output or skipping one staging byte.
        // Sets done_ = true when all input and staging bytes are exhausted.
        //! \expos
        void load();

        // Only iconv_transcode_view::begin() may construct an iterator.
        friend class iconv_transcode_view;
        //! \expos
        iterator(iconv_t handle, IconvFns fns, base_iter current, base_sent end);

      public:
        using iterator_concept = std::input_iterator_tag;
        using value_type       = char;
        using difference_type  = std::ptrdiff_t;
        using reference        = char;

        // \ref{transcode.iconv.iterator}, iterator operations
        iterator(const iterator&)            = delete;
        iterator& operator=(const iterator&) = delete;

        iterator(iterator&&) noexcept;
        iterator& operator=(iterator&&) noexcept;
        ~iterator();

        //! \returns The iterator into `R` this iterator reads from, positioned
        //! after the last byte handed to the conversion.
        const base_iter& base() const noexcept { return current_; }

        char      operator*() const;
        iterator& operator++();
        void      operator++(int);

        friend bool operator==(const iterator& it, std::default_sentinel_t) { return it.done_; }
    };

    // \ref{transcode.iconv}, construction and access
    explicit iconv_transcode_view(R base, IconvFns fns, const char* from, const char* to);

    //! \returns-expr
    const R& base() const& noexcept { return base_; }
    //! \returns-expr
    R base() && { return std::move(base_); }

    iterator                begin();
    std::default_sentinel_t end() const;
};

// ---------------------------------------------------------------------------
// Out-of-line definitions: iconv_transcode_view
// ---------------------------------------------------------------------------

template <typename IconvFns, std::ranges::input_range R, size_t N>
    requires legacy_byte_range<R> && (N >= iconv_min_buffer_size)
//! \effects Initializes the view with `std::move(base)`, `std::move(fns)`,
//! and copies of the strings `from` and `to` points to.  No conversion
//! descriptor is opened: `begin` opens one.
iconv_transcode_view<IconvFns, R, N>::iconv_transcode_view(R base, IconvFns fns, const char* from, const char* to)
    : base_(std::move(base)), fns_(std::move(fns)), from_(from), to_(to) {}

template <typename IconvFns, std::ranges::input_range R, size_t N>
    requires legacy_byte_range<R> && (N >= iconv_min_buffer_size)
//! \returns An `$iterator$` over `$base$` holding a conversion descriptor
//! opened by `$fns$.open($to$, $from$)`, or holding none, as if `open` had
//! failed, if either name is longer than `iconv_max_name_size`.
//! \remarks Each call opens a descriptor, so a view converts once per `begin`.
//! The iterator owns the descriptor and closes it, which is what makes the
//! adaptor leak-free where the POSIX interface is not.
auto iconv_transcode_view<IconvFns, R, N>::begin() -> iterator {
    return iterator(
        detail::iconv_open_names(fns_, to_, from_), fns_, std::ranges::begin(base_), std::ranges::end(base_));
}

template <typename IconvFns, std::ranges::input_range R, size_t N>
    requires legacy_byte_range<R> && (N >= iconv_min_buffer_size)
//! \returns `default_sentinel`.
std::default_sentinel_t iconv_transcode_view<IconvFns, R, N>::end() const {
    return std::default_sentinel;
}

// ---------------------------------------------------------------------------
// Out-of-line definitions: iconv_transcode_view::iterator
// ---------------------------------------------------------------------------

template <typename IconvFns, std::ranges::input_range R, size_t N>
    requires legacy_byte_range<R> && (N >= iconv_min_buffer_size)
iconv_transcode_view<IconvFns, R, N>::iterator::iterator(iconv_t   handle,
                                                         IconvFns  fns,
                                                         base_iter current,
                                                         base_sent end)
    : handle_(handle),
      fns_(std::move(fns)),
      output_pos_(buffer_.data()),
      output_end_(buffer_.data()),

      current_(std::move(current)),
      end_(std::move(end)),
      done_(handle == (iconv_t)-1) {
    if (!done_)
        load();
}

template <typename IconvFns, std::ranges::input_range R, size_t N>
    requires legacy_byte_range<R> && (N >= iconv_min_buffer_size)
void iconv_transcode_view<IconvFns, R, N>::iterator::load() {
    if (stop_after_output_) {
        done_ = true;
        return;
    }

    char*  out_ptr = buffer_.data();
    size_t outleft = buffer_.size();

    while (flush_state_ == detail::iconv_flush_state::not_started && outleft > 0) {
        if constexpr (std::contiguous_iterator<base_iter> && std::sized_sentinel_for<base_sent, base_iter>) {
            if (staging_len_ == 0 && current_ != end_) {
                const auto* raw_ptr   = reinterpret_cast<const char*>(std::to_address(current_));
                auto        remaining = static_cast<size_t>(end_ - current_);
                char*       in_ptr    = const_cast<char*>(raw_ptr);
                size_t      inleft    = remaining;
                size_t      rc        = fns_.convert(handle_, &in_ptr, &inleft, &out_ptr, &outleft);
                size_t      consumed  = remaining - inleft;
                current_ += static_cast<std::ptrdiff_t>(consumed);
                if (rc != iconv_error_rc) {
                    if (current_ == end_)
                        break;
                    continue;
                }
                if (errno == E2BIG) {
                    if (out_ptr == buffer_.data()) {
                        done_ = true;
                        return;
                    }
                    break;
                }
                if (errno == EINVAL) {
                    if (inleft > 0 && inleft <= sizeof(staging_)) {
                        std::copy_n(in_ptr, inleft, staging_);
                        staging_len_ = inleft;
                        current_ += static_cast<std::ptrdiff_t>(inleft);
                    }
                    break;
                }
                if (errno == EILSEQ) {
                    if (current_ != end_)
                        ++current_;
                    if (current_ == end_ && staging_len_ == 0)
                        break;
                    continue;
                }
                if (out_ptr != buffer_.data())
                    stop_after_output_ = true;
                else
                    done_ = true;
                break;
            }
        }

        if (done_)
            break;

        // Slow path: fill staging from non-contiguous input or drain residue.
        while (staging_len_ < sizeof(staging_) && current_ != end_) {
            staging_[staging_len_++] = static_cast<char>(*current_);
            ++current_;
        }
        if (staging_len_ == 0)
            break;

        char*  in_ptr   = staging_;
        size_t inleft   = staging_len_;
        size_t rc       = fns_.convert(handle_, &in_ptr, &inleft, &out_ptr, &outleft);
        size_t consumed = staging_len_ - inleft;
        if (consumed > 0 && inleft > 0)
            std::copy_n(in_ptr, inleft, staging_);
        staging_len_ = inleft;

        if (rc != iconv_error_rc) {
            if (staging_len_ == 0 && current_ == end_)
                break;
            continue;
        }
        if (errno == E2BIG) {
            if (out_ptr == buffer_.data()) {
                done_ = true;
                return;
            }
            break;
        }
        if (errno == EINVAL) {
            if (current_ == end_) {
                staging_len_ = 0;
                break;
            }
            continue;
        }
        if (errno == EILSEQ) {
            if (staging_len_ > 0) {
                std::copy_n(staging_ + 1, staging_len_ - 1, staging_);
                --staging_len_;
            }
            if (staging_len_ == 0 && current_ == end_)
                break;
            continue;
        }
        if (out_ptr != buffer_.data())
            stop_after_output_ = true;
        else
            done_ = true;
        break;
    }

    output_pos_ = buffer_.data();
    output_end_ = out_ptr;

    if (output_pos_ != output_end_ || done_)
        return;

    if (flush_state_ == detail::iconv_flush_state::done) {
        done_ = true;
        return;
    }

    flush_state_      = detail::iconv_flush_state::in_progress;
    char*  flush_out  = buffer_.data();
    size_t flush_left = buffer_.size();
    size_t rc         = fns_.convert(handle_, nullptr, nullptr, &flush_out, &flush_left);
    output_pos_       = buffer_.data();
    output_end_       = flush_out;

    if (rc != iconv_error_rc) {
        flush_state_ = detail::iconv_flush_state::done;
        if (output_pos_ == output_end_)
            done_ = true;
        return;
    }

    if (errno == E2BIG) {
        if (output_pos_ == output_end_) {
            flush_state_ = detail::iconv_flush_state::done;
            done_        = true;
        }
        return;
    }

    flush_state_ = detail::iconv_flush_state::done;
    if (output_pos_ != output_end_)
        stop_after_output_ = true;
    else
        done_ = true;
}

template <typename IconvFns, std::ranges::input_range R, size_t N>
    requires legacy_byte_range<R> && (N >= iconv_min_buffer_size)
//! \effects Takes over `other`'s conversion descriptor and leaves `other`
//! holding none.
//! \remarks The iterator is move-only.  A conversion descriptor is an
//! OS-owned handle that cannot be duplicated, so copying one would either
//! close it twice or leak it.
iconv_transcode_view<IconvFns, R, N>::iterator::iterator(iterator&& other) noexcept
    : handle_(other.handle_),
      fns_(std::move(other.fns_)),
      buffer_(other.buffer_),
      output_pos_(buffer_.data() + (other.output_pos_ - other.buffer_.data())),
      output_end_(buffer_.data() + (other.output_end_ - other.buffer_.data())),
      staging_len_(other.staging_len_),
      current_(std::move(other.current_)),
      end_(std::move(other.end_)),
      done_(other.done_),
      flush_state_(other.flush_state_),
      stop_after_output_(other.stop_after_output_) {
    for (size_t i = 0; i < other.staging_len_; ++i)
        staging_[i] = other.staging_[i];
    other.handle_      = (iconv_t)-1;
    other.done_        = true;
    other.staging_len_ = 0;
}

template <typename IconvFns, std::ranges::input_range R, size_t N>
    requires legacy_byte_range<R> && (N >= iconv_min_buffer_size)
//! \effects Closes the descriptor `*this` holds, if any, then takes over
//! `other`'s and leaves `other` holding none.
//! \returns `*this`.
auto iconv_transcode_view<IconvFns, R, N>::iterator::operator=(iterator&& other) noexcept -> iterator& {
    if (this != &other) {
        if (handle_ != (iconv_t)-1)
            fns_.close(handle_);
        handle_      = other.handle_;
        fns_         = std::move(other.fns_);
        buffer_      = other.buffer_;
        output_pos_  = buffer_.data() + (other.output_pos_ - other.buffer_.data());
        output_end_  = buffer_.data() + (other.output_end_ - other.buffer_.data());
        staging_len_ = other.staging_len_;
        for (size_t i = 0; i < other.staging_len_; ++i)
            staging_[i] = other.staging_[i];
        current_           = std::move(other.current_);
        end_               = std::move(other.end_);
        done_              = other.done_;
        flush_state_       = other.flush_state_;
        stop_after_output_ = other.stop_after_output_;
        other.handle_      = (iconv_t)-1;
        other.done_        = true;
        other.staging_len_ = 0;
    }
    return *this;
}

template <typename IconvFns, std::ranges::input_range R, size_t N>
    requires legacy_byte_range<R> && (N >= iconv_min_buffer_size)
//! \effects Closes the conversion descriptor, if `*this` holds one.
iconv_transcode_view<IconvFns, R, N>::iterator::~iterator() {
    if (handle_ != (iconv_t)-1)
        fns_.close(handle_);
}

template <typename IconvFns, std::ranges::input_range R, size_t N>
    requires legacy_byte_range<R> && (N >= iconv_min_buffer_size)
//! \returns The converted byte at the current position of the output buffer.
char iconv_transcode_view<IconvFns, R, N>::iterator::operator*() const {
    return *output_pos_;
}

template <typename IconvFns, std::ranges::input_range R, size_t N>
    requires legacy_byte_range<R> && (N >= iconv_min_buffer_size)
//! \effects Advances to the next converted byte, converting more input when
//! the buffer is exhausted; if no input and no unconverted bytes remain, makes
//! `*this` equal to `default_sentinel`.
//! \returns `*this`.
//! \remarks Input the conversion does not accept is skipped one byte at a
//! time -- what POSIX reports as `EILSEQ` -- so the range ends where the input
//! does rather than at the first byte a converter refuses.  A program that
//! needs to know *that* it happened uses `iconv_transcode_or_error`
//! \iref{transcode.iconv}.
auto iconv_transcode_view<IconvFns, R, N>::iterator::operator++() -> iterator& {
    ++output_pos_;
    if (output_pos_ == output_end_)
        load();
    return *this;
}

template <typename IconvFns, std::ranges::input_range R, size_t N>
    requires legacy_byte_range<R> && (N >= iconv_min_buffer_size)
//! \effects-equiv
void iconv_transcode_view<IconvFns, R, N>::iterator::operator++(int) {
    ++*this;
}

// iconv_transcode_closure<IconvFns> — pipe adapter for iconv_transcode_view.
//
// Stores the callable set and encoding pair so that operator| can construct
// the view lazily:
//   auto v = input | iconv_transcode_closure<iconv_functions>{fns, "UTF-8", "UTF-32LE"};
//! \omit
template <typename IconvFns, size_t N = iconv_default_buffer_size>
struct iconv_transcode_closure {
    IconvFns                                                    fns_;
    beman::transcoding::detail::iconv_name<iconv_max_name_size> from_;
    beman::transcoding::detail::iconv_name<iconv_max_name_size> to_;

    template <legacy_byte_range R>
    auto operator()(R&& r) const {
        return iconv_transcode_view<IconvFns, std::views::all_t<R>, N>(
            std::views::all(std::forward<R>(r)), fns_, from_.c_str(), to_.c_str());
    }

    template <legacy_byte_range R>
    friend auto operator|(R&& r, const iconv_transcode_closure& self) {
        return self(std::forward<R>(r));
    }
};

} // namespace beman::transcoding

#endif // INCLUDE_BEMAN_TRANSCODE_ICONV_TRANSCODE_VIEW_HPP
