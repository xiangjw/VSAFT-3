# Multi-issue work

Before implementation, list each issue and record its scope, planned fix, verification, and status. Keep explicit exclusions in the list until the user changes them. For a mixed checklist, track each outstanding item separately.

Update the list as work proceeds. Distinguish reproduced, fixed locally, verified, merged, obsolete, and blocked; name the evidence or reason for each. Report unresolved items and verification gaps alongside completed work.

For local tickets, record the integration branch, commit, latest check and result, and next unchecked item when implementation or verification reaches a milestone. On resume, compare that commit with the worktree before continuing from the checkpoint.

## Stacked pull requests

`pull_request_create` opens a PR only for the checked-out branch, so stacks use `gh`:

1. Open each PR against the branch below it: `gh pr create --base <lower-branch> --head <branch>`.
2. Merge bottom-up. After the lower PR merges, run `gh pr edit <N> --base main` on the next one before merging it. Merging a PR whose base is still a deleted or merged stack branch does not land its code on `main`.
3. Merge with `method: merge` one PR at a time. Stack merge is not available on this host.
4. In issue comments and PR bodies, cite PR numbers or pushed branch names, not commit hashes that exist only locally. Rebasing a stack changes the hashes.

Link fixes to their issues in the pull request. Treat a fix as merged only after the pull request merges; close a fixed issue after merge, unless the user explicitly directs otherwise. An obsolete feature may be closed as not planned when that decision is authorized.

After a pull request merges, update each local ticket to merged and record the pull request and merge commit in the progress record. Replace the next action with any remaining verification or cleanup.

Run checks against the actual commit proposed for merging. If the working tree contains unrelated edits, use a clean checkout or clearly report that the check included them.
