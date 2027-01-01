<!--
SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
-->

# WHATWG codec coverage from Web Platform Tests

Use this plan in steve-downey/transcode. Start with step 1. Each draft step
PR adds its own instructions below. The planning commits alone do not
complete a step. Implement and verify one step at a time in its existing
branch and matching worktree. Record progress and test evidence on the PR.

| Order | Branch and worktree | First test to write or enable | Done when |
|---|---|---|---|
| 1 | `wpt-01-import` | Generator tests for the pinned sources below | Reproducible C++ vectors compile, existing tests pass, codecs unchanged |
| 2 | `wpt-02-gb-ranges` | GB18030 and GBK pointers 39417 and 39420 | Only the invalid pointer reports an error |
| 3 | `wpt-03-ascii-recovery` | Shift_JIS and EUC-KR `81 3A`, EUC-JP `B0 31` | Complete text survives recovery, including existing Big5 controls |
| 4 | `wpt-04-japanese-mappings` | Shift_JIS `80`, both encoders U+2212, EUC-JP U+02D8 | Correct mappings and rejection of JIS0212-only output |
| 5 | `wpt-05-iso-2022-jp` | ISO-2022-JP Katakana, minus sign and controls | Exact bytes, error events and final state verified, all selected groups active |

## Inputs and boundaries

Pin [WPT encoding](https://github.com/web-platform-tests/wpt/tree/b9f139053e1c7d62c34eebadc7e465ff931937cf/encoding)
at `b9f139053e1c7d62c34eebadc7e465ff931937cf`. Use only that directory for
WPT inputs. Preserve upstream bytes, provenance and licensing. Keep normal
builds and tests offline. Limit this stack to the WPT cases identified here.
The review also found three cases without direct WPT fixtures, namely Big5
NUL recovery, consecutive multibyte characters after GB replay, and Shift_JIS
private-use decoding. Track those separately as local regressions. The
platform iconv backend is outside this stack.

## Branches, review and CI

Keep `whatwg-wpt-coverage` open against `main` throughout. Leave the
`main` worktree on `main`. Each step initially targets the preceding branch,
with step 1 targeting `whatwg-wpt-coverage`. The bottom PR lands first.
For every step after the first, wait for the preceding merge and a green
integration PR. Retarget just the next PR to `whatwg-wpt-coverage` and
bring that tip into the next worktree. Verify that only its step remains
in the PR diff. Do not merge a child into its predecessor.

```sh
# Set step to the branch name in the table. Run in its matching worktree.
test "$(git branch --show-current)" = "$step" && git status --short --branch
git fetch origin
gh pr view "$step" --json url,baseRefName,headRefName,isDraft
# After its predecessor lands, if the base still names the predecessor
gh pr edit "$step" --base whatwg-wpt-coverage
git merge --no-ff origin/whatwg-wpt-coverage
git diff --stat origin/whatwg-wpt-coverage...HEAD
```

Stop if the checkout is wrong or has someone else's edits. Keep all
implementation commits in the step worktree. Avoid rebasing, force pushes,
squashes and direct updates to either shared branch. If the integration base
moves, merge it into the step and rerun the checks before landing.

## Red, green, refactor

1. Establish a passing baseline with `make test`. Read the step instructions.
   Write the smallest new test or connect one generated group to Catch2.
   Register new binaries in `tests/beman/transcode/CMakeLists.txt` using
   the existing WPT targets and `catch_discover_tests` as examples.
2. Run the focused test locally. Check that it actually ran and failed on
   the intended value or error. Capture the command, input, expected and
   observed output in the PR. Commit the test locally before the fix.
   For a case that already passes, retain the assertion and report it as
   existing behavior. Never manufacture a failure.
3. Make the smallest change that passes. Run the same test again, then
   adjacent tests. Repeat per behavior. Keep the red commits local until
   the branch tip is green. Refactor only while tests pass. Preserve existing
   coverage when correcting contradictory assertions. No disabled tests,
   expected failures, relaxed checks or changes to upstream expectations.
4. Run `make test`, `make lint` and `git diff --check`. Inspect formatter
   changes and rerun affected tests. For focused reruns after building use
   `uv run ctest --test-dir .build/build-system -C Asan -R 'WPT' --no-tests=error --output-on-failure`.
   Include WPT in new test names. Report the actual test count.
5. Push the green tip with `git push origin HEAD`. Update the draft PR with
   red and green evidence and mark it ready. Check the base, approvals,
   current head SHA and `gh pr checks "$step" --watch`. Wait for every
   applicable check on the current revision. If a check fails, repair it
   on this branch. Do not bypass protections or enable automatic merging.
6. When authorized and approved, use GitHub **Create a merge commit**
   (`gh pr merge "$step" --merge --match-head-commit "$(git rev-parse HEAD)"`).
   Verify the merge has two parents. Wait for the integration PR checks on
   the new SHA before advancing. If the integration PR fails, pause the
   stack and repair through a separate PR to the integration branch.
   Leave the integration PR open for final review and a non-fast-forward
   merge to main by the maintainer.

## Completion

Compare the selected fixture inventory with the groups actually exercised
by CTest. Every imported case must have an owner and a running assertion.
Verify a clean regeneration and publish the counts, remaining limitations
and final CI links in the integration PR. Keep its description current as
steps land.

## Step 1. Import and convert the fixtures

Work on `wpt-01-import`. No codec changes. Use the pin above for every path
below, relative to WPT's `encoding/`. The units of import are the named
cases and ranges, even when a source file contains additional tests.

| Group | WPT sources and selection | Owner |
|---|---|---|
| GB ranges | `textdecoder-mistakes.any.js` version and ranges for both labels, including the invalid flag, and valid pointer controls from `legacy-mb-schinese/gbk/gbk-decoder.any.js` | 2 |
| ASCII | Replacement and sticky-state byte/text pairs for Shift_JIS, EUC-KR and Big5, plus EUC-JP JIS0212 whole-input vectors in `textdecoder-mistakes.any.js` | 3 |
| HTML errors | `legacy-mb-japanese/euc-jp/eucjp`, `legacy-mb-korean/euc-kr/euckr` and `legacy-mb-tchinese/big5/big5` with both suffixes `-decode-errors.html` and `_errors.html` | 3 |
| Japanese | Under `legacy-mb-japanese/`, use `shift_jis/sjis-decode.html` and `sjis_chars.html` for 80, `sjis-encode-href.html` for U+0080 and U+2212, `euc-jp/eucjp-encode-href.html` for U+2212 and `eucjp-encode-href-errors-misc.html` for U+02D8 | 4 |
| Stateful encoding | `iso-2022-jp-encoder.html` including mixed text, control and error cases, plus `legacy-mb-japanese/iso-2022-jp/iso2022jp-encode-href.html` for U+2212 and U+FF61 through U+FF9F | 5 |

1. Start in `tools/tests/test_generate_wpt.py`. Write failing tests that
   distinguish valid U+FFFD from an error, preserve a literal byte and a
   recovered ASCII suffix, and distinguish a mapping from an encoder error.
   Include a malformed input to prove that extraction fails loudly.
2. Save pristine inputs in `docs/wpt/`. Update `SOURCE.md` with the revision,
   URL, license and full SHA-256 of each file. Keep the original path layout
   for new sources. Include referenced WPT helpers and indexes used to
   compute expectations, including `resources/ranges.js`. For large fixtures,
   use a reproducible, checksummed extraction of the selected rows and
   document the command. Preserve existing UTF-8 extraction on refresh.
3. Extend `tools/generate_wpt_vectors.py`. Parse HTML fixture spans as bytes
   before interpreting the separate UTF-8 assertions. Pair them by ordinal.
   Use the WPT reference functions and indexes for computed cases. Never
   derive expected results from the library. Preserve literal URL characters
   such as plus signs, decode percent escapes once, and represent numeric
   character reference fallbacks as encoder errors. Keep raw WPT expectations
   available for audit. Separate browser-specific formatting from codec output.
4. Emit deterministic `tests/beman/transcode/wpt_*_vectors.hpp` groups with
   source IDs, labels, input, exact output and explicit error expectations
   where WPT supplies them. Keep unknown error status distinct from success.
   Record source counts and generated counts per group. Assert counts and
   representative values independently in pytest. Reject duplicate IDs,
   missing sections and mismatched input/output counts.
5. Add an always-running Catch2 inventory test that includes the headers
   and verifies group sizes and selected fields. This step tests conversion
   fidelity only. Subsequent PRs add codec assertions. Preserve every existing
   test. List the cases deferred to later steps in the PR description.
6. Run `make pytest`, `make mypy`, and `uv run tools/generate_wpt_vectors.py`.
   Stage intended outputs, regenerate and require no unstaged differences
   in generated files. Confirm the new headers participate in formatting.
   Run the shared checks above and report the inventory before review.

## Step 2. GB18030 and GBK ranges

Work on `wpt-02-gb-ranges`. Extend `wpt_gb18030.test.cpp`. Keep the
existing replacement checks and run the new range vectors through both
`whatwg::decode` and `whatwg::decode_or_error` for both labels. Include
the source ID, label and bytes in Catch2 diagnostics.

1. Start with `84 31 A4 37` (39417). Require exactly one successful value
   equal to U+FFFD. The current implementation reports an error. Contrast
   `84 31 A5 30` (39420), which produces U+FFFD in replacement mode and an
   error in reporting mode. Assert success before reading a value.
2. Fix the distinction in `detail/gb18030.hpp`. Represent a missing range
   result separately from every valid scalar. Check all callers and direct
   helper tests. Preserve the special pointer 7457 and the range gaps.
3. Activate the rest of the imported version and range cases, including
   four-byte boundaries and the invalid fourth byte in `FE 39 FE 40`.
   Expect U+FFFD, U+0039, U+FA0C there. For each WPT fatal failure require
   an error somewhere in the reporting view. For every WPT fatal success
   require all values and exact text. A fatal browser decoder stops at the
   first error, whereas the view can continue.
4. Run the GBK pointer controls for GBK using the generated expected code
   points. Record the number of cases per label. Keep independent expected
   results even when both decoders use the same helper.

## Step 3. Recover ASCII in multibyte decoders

Work on `wpt-03-ascii-recovery`. Add a shared Catch2 runner for the ASCII
and HTML error groups. Compare every scalar and the final length. For
reporting mode, check the positions of errors and surviving characters.
Use the following order, making each row green before moving on.

| Codec | Input in hex | Expected sequence in reporting mode |
|---|---|---|
| Shift_JIS | 81 3A 81 | invalid byte, U+003A, truncated sequence |
| EUC-KR | 41 C7 41 | U+0041, invalid byte, U+0041 |
| EUC-KR | 81 5B | invalid byte, U+005B |
| EUC-KR and EUC-JP | B0 31 | invalid byte, U+0031 |
| EUC-JP | 8F A2 20 A1 A1 | invalid byte, U+0020, U+3000 |
| Big5 | AB 31 | invalid byte, U+0031 |

Run replacement mode against the WPT text, including `81 3A` for
Shift_JIS and EUC-KR. Exercise one single-pass byte range in addition to a
vector. Use whole inputs for stateful cases. A fresh view has no Web API
streaming session. Document omitted browser reset and chunk assertions.

Check `detail/shift_jis.hpp`, `detail/euc_kr.hpp` and `detail/euc_jp.hpp`.
Leave an ASCII trail available after a failed mapping, including a valid
trail with a null index entry. Consume non-ASCII errors as specified by the
fixtures. Never rewind an input iterator. Keep Big5 as a passing control.

Update conflicting size-one assertions in the corresponding decode tests,
including Shift_JIS 81 3F and 81 7F. Preserve their original first-error
checks. Run the full selected groups and report counts by encoding.

## Step 4. Shift_JIS and EUC-JP mappings

Work on `wpt-04-japanese-mappings`. Use the Japanese group from step 1.
Check raw bytes with unsigned comparisons and compare complete sequences.
Run one red/green cycle per item. Follow existing public view tests under
`tests/beman/transcode/` and use both replacement and reporting modes.

1. Confirm that the Shift_JIS fixture byte 80 produces a successful U+0080
   and that the href mapping produces 80 for U+0080. Fix the separate
   paths in `detail/shift_jis.hpp`. Correct the tests that say 80 is an
   invalid lead. Keep an actual invalid lead such as A0 under test.
2. Require U+2212 to encode to 81 7C in Shift_JIS and A1 DD in EUC-JP.
   Apply the U+FF0D mapping before the respective reverse lookups. Keep
   each codec's own choice of duplicate pointers. Decode these bytes to
   U+FF0D. Round-tripping to U+2212 would be an incorrect assertion.
3. Require EUC-JP to report `unmapped_codepoint` for U+02D8 and to emit
   one question mark in replacement mode. The HTML numeric fallback
   denotes a failure to encode. Keep 8F A2 AF decoding to U+02D8.
   Remove the encoder's JIS0212 fallback in `detail/euc_jp.hpp` and fix
   stale comments. Preserve the JIS0212 decoder and its table.
4. Review `euc_jp_encode.test.cpp`, including its exhaustive reverse-index
   checks. Replace the JIS0212-only success expectation with rejection
   for entries without a legal mapping, respecting special mappings.
   Run the reverse-index and roundtrip suites as well as the new WPT cases.

## Step 5. ISO-2022-JP encoder and final audit

Work on `wpt-05-iso-2022-jp`. Use the stateful encoding group. Run one
cycle per item against `detail/iso2022jp.hpp`. Keep the existing decoder
suite running. Use independent expected bytes, including the final flush.

1. Start with U+FF61 giving 1B 24 42 21 23 1B 28 42. Exercise all 63
   Katakana mappings with the WPT index. Require U+2212 to give
   1B 24 42 21 5D 1B 28 42. Include the Greek control case U+0393.
2. Run the mixed WPT basics string. In Roman state ordinary ASCII such
   as s stays Roman. Backslash and tilde require returning to ASCII.
   Check the exact placement and number of escape sequences.
3. Enable the SO, SI and ESC cases (U+000E, U+000F and U+001B), first
   from ASCII, then with the Roman, Katakana and JIS0208 prefixes. Each
   prohibited input must produce an error. Verify recovery on the final x.
   Test literal U+FFFD separately under the same prefixes.
4. Use `encode_or_error` for the ordered error events. In replacement mode
   assert the library's question mark policy and its return to ASCII on
   error. Do not compare a browser character reference directly with a
   question mark. Account for the library's earlier return from Roman
   when testing the suffix. Verify flush emits a single reset if needed
   and a second flush emits nothing.
5. Count active cases per group against the step 1 inventory. Fail the
   audit on missing or multiply assigned source IDs. Check the actual
   assertions run through CTest, including cases that previously passed.
   Run a clean generation, `make test`, `make check`, `make lint` and
   `make wording-check`. Inspect the cumulative diff against origin/main.
   Update #200 with results, browser-specific limitations and outstanding
   local-only regressions. Wait for fresh checks after this step merges.
