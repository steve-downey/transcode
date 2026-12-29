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
