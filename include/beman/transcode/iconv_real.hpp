// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#ifndef INCLUDE_BEMAN_TRANSCODE_ICONV_REAL_HPP
#define INCLUDE_BEMAN_TRANSCODE_ICONV_REAL_HPP

#include <beman/transcode/config.hpp>

#include <beman/transcode/iconv_transcode_or_error_view.hpp>
#include <beman/transcode/iconv_transcode_view.hpp>

#include <iconv.h>
#if !BEMAN_TRANSCODE_USE_MODULES()

#endif
namespace beman::transcoding {

//! \returns An `iconv_functions` whose members are the `iconv_open`, `iconv`
//! and `iconv_close` functions supplied by the available POSIX-conforming
//! `iconv` interface.
inline iconv_functions make_real_iconv_fns() noexcept { return {::iconv_open, ::iconv, ::iconv_close}; }

//! \seebelow
//! \returns A range adaptor object.  Given a subexpression `E` that models
//! `legacy_byte_range`, `iconv_transcode<N>(from, to)(E)` and
//! `E | iconv_transcode<N>(from, to)` are each expression-equivalent to an
//! `iconv_transcode_view<iconv_functions, views::all_t<decltype((E))>, N>`
//! \iref{transcode.iconv} over `E`, `make_real_iconv_fns()`, `from` and `to`.
template <size_t N = iconv_default_buffer_size>
    requires(N >= iconv_min_buffer_size)
inline auto iconv_transcode(const char* from, const char* to) {
    return iconv_transcode_closure<iconv_functions, N>{make_real_iconv_fns(), from, to};
}

//! \seebelow
//! \returns `iconv_transcode<N>(from, to)` with the errors reported rather
//! than skipped: the view it adapts to has value type
//! `expected<char, iconv_error>`.
//! \remarks Unlike `iconv_transcode`, this adaptor accepts any `N`.  If
//! `iconv` reports `E2BIG` without producing output, the adapted view reports
//! `iconv_error::output_full`.
template <size_t N = iconv_default_buffer_size>
inline auto iconv_transcode_or_error(const char* from, const char* to) {
    return iconv_transcode_or_error_closure<iconv_functions, N>{make_real_iconv_fns(), from, to};
}

} // namespace beman::transcoding

#endif // INCLUDE_BEMAN_TRANSCODE_ICONV_REAL_HPP
