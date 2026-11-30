#!/bin/sh
# papers/wording/generate.sh                                          -*-sh-*-
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#
# Regenerate the paper's wording fragments from the marked-up headers.
#
# This is the only place beman.specgen is invoked from (see
# docs/plans/phase5-index.md, "Standing conventions").  Everything it writes
# into this directory is generated output: the mpark/wg21 fragments and the
# wording.mk that lists them in document order for papers/Makefile.  Do not
# edit those by hand; edit the markup in the headers and run this again.
#
# Usage:
#   papers/wording/generate.sh [--out DIR] [--backend mpark|org] [--validate]
#
#   --out DIR   write the fragments and wording.mk here instead of into
#               papers/wording (used by `make wording-check`, which
#               regenerates into a scratch directory and diffs).  Required
#               with --backend org, whose single output must live elsewhere.
#   --backend   render mpark/wg21 Markdown (the default) or one complete
#               wg21org Org fragment
#   --validate  additionally run specgen's wording validators over each
#               header and report the findings.  Findings are printed, not
#               applied: this exits non-zero when any of them is an error, so
#               it is a reporting target and not part of `make wording`.
#
# Environment:
#   SPECGEN                       the specgen executable (default: `specgen`
#                                 on PATH).  The Make targets set it to the
#                                 venv's copy, the version pinned in
#                                 pyproject.toml.
#   BEMAN_TRANSCODE_BUILD_INCLUDE the build tree's include directory, which is
#                                 where CMake writes config_generated.hpp.
#                                 Added to the parse only when it exists; the
#                                 umbrella header needs it, the others do not.
#   SPECGEN_GCC_TOOLCHAIN         a GCC installation prefix to parse against.
#                                 Unset by default: Clang selects the newest
#                                 installed GCC on its own, which is GCC 16 on
#                                 a machine set up to build this project.

set -eu

usage() {
    sed -n '3,32p' "$0" | sed 's/^# \{0,1\}//'
}

out_dir=
backend=mpark
validate=0
authored_only=0
while [ $# -gt 0 ]; do
    case $1 in
    --out)
        [ $# -ge 2 ] || {
            echo "generate.sh: --out needs a directory" >&2
            exit 2
        }
        out_dir=$2
        shift
        ;;
    --backend)
        [ $# -ge 2 ] || {
            echo "generate.sh: --backend needs mpark or org" >&2
            exit 2
        }
        backend=$2
        shift
        ;;
    --validate) validate=1 ;;
    --authored) authored_only=1 ;;
    -h | --help)
        usage
        exit 0
        ;;
    *)
        echo "generate.sh: unknown argument '$1'" >&2
        exit 2
        ;;
    esac
    shift
done

case $backend in
mpark | org) ;;
*)
    echo "generate.sh: unknown backend '$backend' (expected mpark or org)" >&2
    exit 2
    ;;
esac

# The files in this directory that are *not* output.  Two things need to know:
# the cleanup below, which would otherwise delete them, and `make
# wording-check`, which diffs this directory against a scratch directory that
# only ever holds output and would otherwise report them missing.  One list, so
# a third authored file breaks neither.  `--authored` is how the Makefile reads
# it.
authored_files() {
    cat <<'FILES'
generate.sh
README.md
FILES
}

if [ "$authored_only" -eq 1 ]; then
    authored_files
    exit 0
fi

if [ "$backend" = org ] && [ -z "$out_dir" ]; then
    echo "generate.sh: --backend org requires --out DIR" >&2
    exit 2
fi

script_dir=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
repo_root=$(CDPATH='' cd -- "$script_dir/../.." && pwd)
[ -n "$out_dir" ] || out_dir=$script_dir
mkdir -p "$out_dir"
out_dir=$(CDPATH='' cd -- "$out_dir" && pwd)
out_parent=$(dirname -- "$out_dir")
out_name=$(basename -- "$out_dir")

# The spec-facing headers, one specgen document each, in the order their
# clauses appear in the paper.  Each line is
#
#     <header path relative to the repository root>|<root fragment name>
#
# where the root fragment holds whatever is outside every \rSec section --
# the header synopsis.  Adding a clause means adding markup to a header, and
# adding a header means adding a line here.
# The paper's own stable-name roots.  Every clause under one of them is a clause
# this paper *adds*, so its name is not in the srefs database mpark's `.sref`
# looks up: rendering it as an sref warns once per clause at paper-build time
# and links every cross-reference in the published text to a c++draft page that
# does not exist.  `--new-root` drops the class for a whole subtree at any
# depth, and is given once per root because a document cross-references the
# other header's clauses -- `[transcode.reqs]` cites `[null.term.adaptor]`.
#
# A citation of a clause that *is* in the draft is under neither root, keeps
# its `.sref`, and still resolves.  That is the whole reason this is a list of
# roots rather than a blanket strip.
paper_roots() {
    cat <<'ROOTS'
transcode
null.term
ROOTS
}

spec_headers() {
    cat <<'HEADERS'
include/beman/transcode/transcode.hpp|transcode.syn
include/beman/transcode/null_term.hpp|null.term.syn
HEADERS
}

specgen=${SPECGEN:-specgen}
command -v "$specgen" >/dev/null 2>&1 || {
    echo "generate.sh: '$specgen' not found." >&2
    echo "  'make venv' installs the beman-specgen pinned in pyproject.toml;" >&2
    echo "  run through the Make targets, or set SPECGEN=<path>." >&2
    exit 1
}

# The parse tail, in one place.  --no-compile-commands keeps generation
# independent of whatever build database happens to be lying around: the
# wording must not change because someone reconfigured their build tree.
clang_args="-std=c++2c -I $repo_root/include"
build_include=${BEMAN_TRANSCODE_BUILD_INCLUDE:-$repo_root/.build/build-system/include}
[ -d "$build_include" ] && clang_args="$clang_args -I $build_include"
[ -z "${SPECGEN_GCC_TOOLCHAIN:-}" ] || clang_args="$clang_args --gcc-toolchain=$SPECGEN_GCC_TOOLCHAIN"


new_root_args=""
for paper_root in $(paper_roots); do
    new_root_args="$new_root_args --new-root $paper_root"
done

# Generate away from the destination.  In particular, do not remove the last
# good wording before Clang has successfully parsed every document.  Rendering
# below uses the destination's basename so the manifest still contains the
# paths that papers/Makefile expects after the staged files are installed.
stage_parent=$(mktemp -d "$out_parent/.wording-generate.XXXXXX")
stage_dir=$stage_parent/$out_name
ir_dir=$stage_parent/ir
mkdir -p "$stage_dir" "$ir_dir"
trap 'rm -rf "$stage_parent"' EXIT INT TERM

manifest=$ir_dir/manifest
: >"$manifest"
findings=0

if [ "$backend" = org ]; then
    header_args=
    while IFS='|' read -r header root; do
        [ -n "$header" ] || continue
        header_args="$header_args $repo_root/$header"
    done <<HEADERS
$(spec_headers)
HEADERS

    validate_arg=
    [ "$validate" -eq 0 ] || validate_arg=--validate
    # shellcheck disable=SC2086 # header_args and clang_args are deliberate argument lists
    "$specgen" generate $header_args --backend org --base-heading-level 2 \
        $new_root_args $validate_arg --no-compile-commands -o "$stage_dir/wording.org" -- $clang_args
else
    while IFS='|' read -r header root; do
        [ -n "$header" ] || continue
        ir=$ir_dir/$(echo "$root" | tr '.' '_').json
        # shellcheck disable=SC2086 # clang_args is a deliberate argument list
        "$specgen" generate --emit-ir "$repo_root/$header" --no-compile-commands \
            -o "$ir" -- $clang_args
        (
            cd "$stage_parent" || exit 1
            # shellcheck disable=SC2086 # new_root_args is a deliberate argument list
            "$specgen" render --from-ir "$ir" --backend mpark \
                --split "$out_name" --root "$root" $new_root_args
        ) >>"$manifest"
        if [ "$validate" -eq 1 ]; then
            echo "== $header" >&2
            "$specgen" render --from-ir "$ir" --backend mpark --validate \
                -o /dev/null || findings=1
        fi
    done <<HEADERS
$(spec_headers)
HEADERS
fi

# The manifest is document order, and document order is the order pandoc has
# to concatenate the fragments in, so it is what papers/Makefile consumes.
if [ "$backend" = mpark ]; then
    {
        echo "# Generated by papers/wording/generate.sh -- do not edit."
        echo "# The paper's wording fragments, in document order."
        echo "WORDING_MD := \\"
        sed -e 's/^/\t/' -e 's/$/ \\/' -e '$ s/ \\$//' "$manifest"
    } >"$stage_dir/wording.mk"
fi

if [ "$validate" -eq 1 ] && [ "$findings" -ne 0 ]; then
    echo "generate.sh: validation reported errors (see above)" >&2
    exit 1
fi

# Every fallible generation step has succeeded.  Remove generated fragments
# left by the previous run, then install the complete staged result.  Authored
# Markdown files are excluded explicitly because they share this directory.
# The script's own arguments are consumed by now, so `set --` is free.
set --
for authored in $(authored_files); do
    set -- "$@" ! -name "$authored"
done
find "$out_dir" -maxdepth 1 \( -name '*.md' -o -name '*.org' \) "$@" -delete
rm -f "$out_dir/wording.mk"
find "$stage_dir" -maxdepth 1 -type f -exec cp {} "$out_dir/" \;
