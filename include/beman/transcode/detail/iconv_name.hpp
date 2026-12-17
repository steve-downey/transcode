// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
// An encoding name an iconv view keeps by value.  Implementation detail of
// iconv_transcode_view.hpp and iconv_transcode_or_error_view.hpp.

#ifndef INCLUDE_BEMAN_TRANSCODE_DETAIL_ICONV_NAME_HPP
#define INCLUDE_BEMAN_TRANSCODE_DETAIL_ICONV_NAME_HPP

#include <beman/transcode/config.hpp>

#include <iconv.h>

#if !BEMAN_TRANSCODE_USE_MODULES()
    #include <algorithm>
    #include <array>
    #include <cstddef>

#endif
namespace beman::transcoding::detail {

// An encoding name copied out of the caller's string, so that an adaptor
// or view does not keep a pointer past the call that gave it.  A name that
// is null or longer than Max bytes does not fit, and is never
// opened.
//! \expos
template <std::size_t Max>
class iconv_name {
    std::array<char, Max + 1> chars_{};
    bool                      fits_{false};

  public:
    iconv_name(const char* name) noexcept { // NOLINT(google-explicit-constructor)
        if (name == nullptr)
            return;
        std::size_t n = 0;
        while (n <= Max && name[n] != '\0')
            ++n;
        if (n > Max)
            return;
        std::copy_n(name, n, chars_.data());
        fits_ = true;
    }

    // The name, or null if it did not fit.
    const char* c_str() const noexcept { return fits_ ? chars_.data() : nullptr; }
};

// Opens a conversion descriptor for the two names, or reports failure as
// iconv_open does when either did not fit.
//! \omit
template <typename IconvFns, std::size_t Max>
iconv_t iconv_open_names(const IconvFns& fns, const iconv_name<Max>& to, const iconv_name<Max>& from) {
    if (to.c_str() == nullptr || from.c_str() == nullptr)
        return (iconv_t)-1;
    return fns.open(to.c_str(), from.c_str());
}

} // namespace beman::transcoding::detail

#endif // INCLUDE_BEMAN_TRANSCODE_DETAIL_ICONV_NAME_HPP
