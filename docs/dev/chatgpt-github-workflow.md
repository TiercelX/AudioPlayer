# ChatGPT GitHub workflow

Use ChatGPT/GitHub for read-only review of committed material when it is
convenient. Keep related edits and validation together in the active Codex
workspace.

## Use ChatGPT/GitHub for

- Reading committed code and documentation.
- Explaining architecture and control flow.
- Finding candidate files/functions for a change.
- Drafting implementation plans, review checklists, issue notes, PR summaries,
  and documentation edits.
- Reviewing diffs or proposed patches from GitHub context.

## Do not use ChatGPT/GitHub to claim

- A local build passed.
- A PowerShell script or smoke test passed.
- A generated log/report exists on the local machine.
- Actual speaker/headphone output is pop-free.
- A local branch, commit, push, or release exists.

Those claims require Codex/local workspace evidence or user-provided artifacts.

## Use Codex/local for

- Editing files in the workspace.
- Running `scripts/build-app.ps1`.
- Running `scripts/run-playback-smoke.ps1` or
  `scripts/run-playback-regression.ps1`.
- Inspecting generated text logs, JSONL diagnostics, reports, raw captures, and
  local untracked files.
- Creating commits, pushes, tags, or release artifacts.

## Checkpoint before switching sessions

- Carry a branch and commit into the review so the reader can verify the
  revision. For uncommitted work, review in the active workspace or share the
  relevant diff.
- Push completed changes according to the
  [release workflow](release-workflow.md).
- Use the [Codex workflow](codex-workflow.md) for the evidence and next steps
  needed to resume implementation.

## Good ChatGPT/GitHub prompts

- "Summarize the current WASAPI active output-switch transaction structure."
- "Find all code paths that write `report.result`."
- "Review this harness contract against `docs/dev/harness.md`."
- "Propose the smallest patch scope. Do not claim local test results."
- "Draft a Codex task with files to inspect and scripts to run."

## Handoff to Codex/local

When moving from ChatGPT/GitHub to Codex/local, include:

- target branch or commit if relevant;
- files/functions to inspect;
- intended behavior change;
- exact scripts to run;
- expected report/log fields;
- which conclusions require manual listening or loopback capture.

If ChatGPT/GitHub only produced a hypothesis, label it as a hypothesis until
Codex/local validation or user-provided evidence confirms it.
