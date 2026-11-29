# Harness and report status

This file tracks smoke/regression/loopback harness reports, evidence bundles,
report schema, result contracts, and automation reliability. Keep durable
workflow rules in `AGENTS.md` and `docs/dev/*.md`. See the
[validation history](archive/harness-report-history.md) for earlier CI runs, package baselines,
and dated diagnostic records.

## Windows output inventory

- `--output-devices-json <file>` exports WASAPI endpoints and registered ASIO
  drivers as JSON and returns before the player window is created. The report
  exposes the same zero-based indices as the existing output selection options.
- Windows Debug CI checks the schema, default index bounds, available device
  entries, a destination with spaces, and a write failure. Empty inventories
  are valid. ASIO format values are estimates. Physical device playback
  requires separate validation.

## Status refresh: 2026-11-29 (Linux playback smoke)

- Linux Debug CI runs
  `python3 scripts/test-linux-playback.py build-ci/AudioPlayer build-linux/ffmpeg-audio-core build-ci/linux-playback-smoke`
  and uploads its app reports, diagnostic logs, and stderr.
- PASS in Codex Cloud with the strict Debug player. The smoke checks complete
  PCM and natural completion for 50 ms 16-bit WAV and 24-bit WAV. An
  unavailable default PCM and corrupt WAV both surface backend errors and
  report `FAIL`. The app report recognizes the coded automation error format.
  Local evidence: `/workspace/scratch/audio-linux-smoke/run-lsncolxj/`.
- [Debug CI](https://github.com/TiercelX/AudioPlayer/actions/runs/46228404196)
  passed Ubuntu and Windows at `b29528f`. Ubuntu passed all four playback
  smoke cases. Windows passed the PowerShell report schema check.
- [Release packaging](https://github.com/TiercelX/AudioPlayer/actions/runs/46228319772)
  passed on Ubuntu and Windows at `1af4237` with Qt 6.12.1 and FFmpeg 9.1.
  Both packages passed startup/shutdown and were uploaded.
  These packages precede the final report-verdict change.
- The temporary ALSA file PCM captures submitted data locally. Physical
  output remains INCONCLUSIVE.

## Status refresh: 2026-11-29 (Linux install and desktop launch)

- CMake installs the pinned `ffmpeg` and `ffprobe` under
  `bin/audioplayer-tools/` and installs the AudioPlayer desktop entry under
  `share/applications/`. Linux tools use the shared app-local resolver.
- PASS: Debian Debug build with self-built FFmpeg 9.1 and `AudioPlayerTests`.
  `cmake --install /workspace/scratch/audio-strict-build --prefix '/workspace/scratch/audio-linux-package/AudioPlayer install'`
  installed both tools, each reported 9.1, and `desktop-file-validate` accepted the entry.
- PASS: with both FFmpeg path overrides unset, `strace -f -e trace=execve`
  observed the installed player's private `ffprobe`. The virtual PCM
  matched the 50 ms input. A `gio launch` check passed a filename containing
  spaces through the desktop entry and played the full 24-bit fixture.
  See `/workspace/scratch/audio-linux-package/{install,execve,desktop-argv}.log`.
- The local Debian Qt SDK needed its existing plugin path for offscreen
  launch. The release archive built with the pinned Qt SDK and actual
  hardware playback remain unverified for this change.

## Status refresh: 2026-11-29 (Required development audio core)

- Development CMake configurations and both Debug CI jobs require the pinned
  self-built FFmpeg audio core and in-process libav. The PowerShell test script
  and WSL setup explicitly enable both requirements when reusing a CMake cache.
- Codex Cloud Debian 13 built FFmpeg 9.1 with
  `JOBS=2 bash scripts/build-ffmpeg-audio-core-linux.sh`.
  Both tools reported 9.1. Build log: `/workspace/scratch/ffmpeg-audio-core.log`.
- Strict Debug configuration and both targets passed with
  `cmake --build /workspace/scratch/audio-strict-build --parallel 3 --target AudioPlayer AudioPlayerTests`.
  Ninja defines `AUDIOPLAYER_LIBAV_DECODER=1` and the executable defines the
  statically linked `avformat_open_input` symbol. CTest passed with
  `QT_QPA_PLATFORM=offscreen ctest --test-dir /workspace/scratch/audio-strict-build --output-on-failure --no-tests=error -R '^AudioPlayerTests$'`.
- CMake rejected missing tools, missing libav, FFmpeg 7.1.5 tools,
  and an explicit `OFF` for either requirement. Negative configure logs
  are under `/workspace/scratch/audio-strict-*.log`.
- Offscreen startup and timed shutdown passed with both tool overrides
  pointing to the self-built binaries. `/workspace/scratch/audio-strict-build/startup.log`
  still records a PulseAudio connection failure. Device playback is
  inconclusive. Windows CI and the PowerShell harness were not run locally.

## Status refresh: 2026-11-29 (FFmpeg 9.1 and Qt 6.12.1 pins)

- Release packages use the FFmpeg and Qt versions in `versions/`.
  Windows installs Qt Base and Qt Multimedia from Qt's MSVC x64 index
  and verifies each SDK archive against its upstream SHA-256 checksum.
- [Passing cloud run](https://github.com/TiercelX/AudioPlayer/actions/runs/46202714737)
  built and uploaded Windows and Ubuntu x64 packages from `ce33fce`.
  Both passed `AudioPlayerTests` and the packaged startup/shutdown check.
  The application uses its FFmpeg 9.1 audio core. The Ubuntu SDK's optional
  Qt Multimedia backend reports its separately bundled FFmpeg 9.0.2.
  Physical audio output remains unverified.
- [Check stable build dependencies](../../.github/workflows/dependency-updates.yml)
  checks stable upstream tags weekly and proposes changes to the version
  files in a pull request. The workflow runs from the default branch and
  requires the repository to allow GitHub Actions to create pull requests.
  It dispatches the two-platform Release check on any new proposal commit.

## Status refresh: 2026-11-29 (Release test packages)

- [Release test packages](../../.github/workflows/release-packages.yml) builds a
  committed revision with the pinned FFmpeg audio core and in-process libav.
  Pushes that change the workflow trigger it for validation. The Actions tab
  supports manual runs once the workflow is on the default branch.
- Download the Windows x64 ZIP or Ubuntu x64 tarball from the workflow run's
  artifacts. The archive name and `BUILD-COMMIT.txt` identify the source SHA.
  Launch `AudioPlayer.exe` on Windows or `bin/AudioPlayer` on Ubuntu after
  extraction. The Ubuntu runner is 24.04 and uses Qt's CMake deployment script.
- The package jobs run the Release unit tests and check the packaged app and
  FFmpeg tools for startup. Actual WASAPI and ALSA playback require a separate
  device test.
## Durable guidance

- Bug/status tracking index: `docs/bug/README.md`
- Workflow and change scope: `docs/dev/agent-workflow.md`
- Harness and smoke-test policy: `docs/dev/harness.md`
- Diagnostics and evidence layers: `docs/dev/diagnostics.md`
- Handoff prompt templates: `docs/dev/handoff-templates.md`
- Git and release workflow: `docs/dev/release-workflow.md`

## Current focus

- Keep single-case smoke, regression aggregate, loopback wrapper, analyzer, and
  evidence-bundle reports machine-readable and aligned with `docs/dev/harness.md`.
- Preserve report paths, log paths, process cleanup summaries, evidence layer,
  backend evidence, endpoint verification status, warnings, and inconclusive
  reasons.
- Prefer structured JSON/report parsing over fragile text-only assertions.

## Current priority order

1. Maintain `scripts/test-harness-reports.ps1 -SelfTest` as the fast schema and
   contract check.
2. Use latest-smoke and latest-regression validation when changing report-writing
   behavior.
3. Keep archive-retention lookup working so documented report/log paths remain
   reviewable after active retention moves old runs.
4. Keep evidence-only cases separate from gate cases in regression summaries.
5. Use evidence bundles for DeepSeek, MiMo, Claude Code, or human review without
   upgrading the underlying evidence layer.

## Current validation baseline

- For report-contract changes, run:

```powershell
scripts/test-harness-reports.ps1 -SelfTest
```

- When a smoke report exists or the task changes smoke report writing, also run:

```powershell
scripts/test-harness-reports.ps1 -LatestSmoke
```

- When changing regression aggregation, run a narrow regression case and then:

```powershell
scripts/test-harness-reports.ps1 -LatestRegression
```

## Current acceptance bar

- Reports use only `PASS`, `FAIL`, or `INCONCLUSIVE` as top-level results.
- Warning context is preserved without becoming a top-level result.
- Backend evidence records what was actually verified without upgrading lower
  evidence layers.
- Evidence-layer limitations are explicit in the report and in any final claim.
- Generated artifacts stay out of git unless explicitly requested.
