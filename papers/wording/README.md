# Generated wording fragments

**Every `.md` file in this directory is generated. Do not edit them.**

They are the Wording section of `papers/transcode-view.md`, rendered from the
marked-up headers in `include/beman/transcode/` by
[`beman.specgen`](https://github.com/steve-downey/specgen). The wording is not
maintained alongside the code; it is produced from it, which is the point. A
sentence about what `whatwg_decode_view::begin` returns lives in a `//!`
docblock beside the definition, and reaches the paper from there.

## Regenerating

```sh
make wording                # rewrite the fragments from the headers
make wording-check          # fail if the fragments are not what the headers generate
make wording-inputs-check   # fail if a header moved without a regeneration
make wording-pending-check  # fail if a regeneration is still deferred
```

Regenerating needs specgen, which is a Python dependency like any other tool
here: `pyproject.toml` pins the `beman-specgen` wheel, and `make venv` installs
it into `.venv`. The Make targets run that copy, so the version that generates
the committed fragments is the one named in `pyproject.toml`. The wheel carries
specgen's Clang front end and Clang's own builtin headers, so nothing is built.

It is published for Linux x86_64 only. Elsewhere, build specgen from
[its repository](https://github.com/steve-downey/specgen) at the pinned
version and pass it as `SPECGEN=<path>`; the same override runs a development
build of specgen against this paper.

Regenerating also needs the build tree's generated `config_generated.hpp`,
which the Make targets configure and locate for the selected `TOOLCHAIN`. When
running `generate.sh` directly, configure first, point
`BEMAN_TRANSCODE_BUILD_INCLUDE` at that build tree's include directory, and set
`SPECGEN`. The Make targets also derive `SPECGEN_GCC_TOOLCHAIN` for a `gcc-*`
toolchain so specgen's embedded Clang can find that GCC installation's standard
library.

## The drift gate

**`make wording-check` runs on every pull request**, as a step in the Makefile
workflow. It regenerates every fragment into a scratch directory and diffs it
against what is committed, so a pull request fails when a header changed
without `make wording`, and when the specgen pin moved and its output was not
committed. That is the correctness question, not only the staleness one.

`papers/wording/generate.sh --validate` (`make wording-validate`) answers the
other question, whether a clause describes an entity the reader cannot see. It
reports and is not a gate.

A specgen bump is its own Dependabot pull request, kept out of the group that
bumps the other tools: if the new specgen renders anything differently, that
pull request fails `wording-check` until `make wording` is run and committed on
it, and it should not hold up a ruff bump while it waits.

### Before the wheel

specgen links LLVM's Clang front end, and until it was published as a wheel the
only way to get one in CI was to check out its repository at a pinned ref and
build it. A workflow that did that was written, run, and removed. Two things
sank it, and the wheel answers both:

- **The parse failed** with `'stddef.h' file not found`: a specgen built
  against an unpacked LLVM tarball did not find Clang's builtin headers. The
  wheel ships them beside the binary.
- **CodeQL rejected the shape** as `actions/cache-poisoning/poisonable-step`:
  checking out a second repository at a ref read from a file, building it and
  running it, in a job that can write the Actions cache. A pinned package from
  PyPI is the same kind of dependency as ruff or cmake.

What CI ran in the meantime was `make wording-inputs-check`, which hashes the
headers the wording is generated from (the document extent: each document root
plus the headers `#include`d inside its gathered `.syn` region) and compares
them against `inputs.sha256`. It needs no specgen, and it can only say the
fragments were generated from these headers, not that they are right.

### Deferring a regeneration

`PENDING` names headers that are knowingly ahead of the fragments, one
repository-relative path per line, `#` for comments.
`make wording-inputs-check` reports a changed header that is listed and passes
it, fails a changed header that is not listed, and fails a listed header that
did not change, because an exemption nobody notices is how this stops working.
`make wording` empties the list, and `make wording-pending-check`, run nightly,
fails while anything is listed. `tools/tests/test_wording_inputs_check.py`
covers those cases.

The exemption existed because regenerating needed a specgen that was expensive
to get. `make wording-check` ignores `PENDING` entirely, and it is now the pull
request gate, so a deferral no longer gets a pull request merged; it only
quiets the local inputs check in the middle of a series.

## What is committed and why

The fragments are committed rather than built on demand so that the paper
builds without specgen, and so that a change to the wording shows up as a diff
in a pull request instead of only as a different PDF. `wording.mk` is generated
too: it lists the fragments in document order, which is the order
`papers/Makefile` hands them to pandoc, which is the order they appear in the
paper.

`inputs.sha256` is generated too. `README.md`, `inputs-check.sh` and
`PENDING` are not: `generate.sh --authored` is the one
list saying which is which, and both its own cleanup and `wording-check`'s diff
read it, so a further authored file breaks neither.

`generate.sh` renders with `--new-root` once per stable-name root this paper
owns, `transcode` and `null.term`. Those clauses are not in the working draft,
so rendering their names as mpark `.sref` spans warns once per clause at
paper-build time and links every cross-reference in the published text to a
`c++draft` page that does not exist. `--new-root` drops the class for a whole
subtree at any depth; a citation of a clause that *is* in the draft is under
neither root, keeps its `.sref`, and still resolves.

Both roots are passed because the documents cross-reference each other --
`[transcode.reqs]` cites `[null.term.adaptor]`. Adding a third proposed header
means adding its root to `paper_roots` beside its entry in `spec_headers`.

## Adding a clause

Mark up the header, add a `\rSec` marker to `transcode.hpp` (or
`null_term.hpp`) where the clause belongs in the tree, run `make wording`, and
commit what changes. `docs/wording-outline.md` is the map of which clause
specifies what; keep it in step.
