# Codex development workflow

Use the cloud or local workspace for implementation and validation. Save work
by keeping the task narrow, reusing verified evidence, and handing off only the
context needed to resume.

## Default execution path

1. Check the current branch, commit, and worktree. Read `AGENTS.md` and open
   the relevant tracker and source files. Resume from an existing checkpoint
   when it still matches the task and checkout.
2. Handle ordinary edits, targeted searches, builds, and tests in one session.
   Start with the smallest validation that covers the change. Follow the
   repository's required checks before committing.
3. Reuse a build directory, the pinned self-built FFmpeg audio core, and relevant
   reports when their inputs and configuration still match. Rebuild or rerun
   the affected checks when the code, dependency pins, configuration, or
   acceptance criteria change.
4. Read the relevant report fields and log window first. Expand to the full log
   when the summary leaves the cause or outcome unclear. Use Windows or a real
   output device when the claim depends on WASAPI, ASIO, or physical playback.
5. Record meaningful new results in the tracker. Commit and push a completed,
   validated change on the collaboration branch. Follow the
   [release workflow](release-workflow.md).

## Delegation

When the session permits delegation, consider a subagent for a self-contained task with a clear output, such as reviewing a
risky diff or investigating an independent failure. Give each writer an
exclusive set of files or an isolated worktree. Match reasoning depth to the
task and use the [execution handoff](handoff-templates.md#codex-execution-handoff)
when context needs to transfer.

The primary session owns scope, review, validation, status, and delivery.
Accept delegated results after checking the diff and relevant command output
or artifacts. GitHub-only review and external advisory tools can provide
hypotheses and second opinions. The recorded command output and artifacts
establish which checks passed.

## Resume a task

For a session change or context reset, keep one short checkpoint with:

- Branch and commit, plus any uncommitted paths that belong to the task.
- Goal and acceptance criteria, with the next unresolved step.
- Checks already run, their results, and the paths to useful reports or logs.
- Evidence still needed, such as device playback or a Windows CI run.

Update the existing tracker or use the handoff message when the information
only matters to the next session. The amount of work delegated and the
number of tool calls do not measure account quota savings. The
[earlier Sol/Luna workflow](../bug/archive/codex-sol-luna-workflow.md) is
available as historical context.
