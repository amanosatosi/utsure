# PLANS.md

This file is the living execution plan for the repository. Update it when a milestone starts, changes shape, or completes.

## Current status

- [ ] M60 Restore live Mangetsu branch builds on master, preserve static Qt packaging, invalidate FFmpeg cache and build stamp by resolved Mangetsu SHA, record the renderer revision in the portable bundle, and run the existing external ASS style pixel checks for both filters. Source integration complete; Windows CI pending.

- [ ] M59 Cache the validated static Qt build and support Enter-to-next-job in the custom output text editor. Cache only the install prefix, source archives and build configuration records with an exact toolchain key; regenerate per-commit source artifacts. Enter advances one row, keeps focus and selects the next job's text; no wrap and no encoding action. Existing intentional multi-edit behavior stays unchanged. Selected completed jobs also use a row-wide purple/green/purple gradient, with normal selection styling for other states; verify after completion, deselection, multi-selection, resizing and horizontal scrolling. Windows CI and interactive verification pending.

- [ ] M58 Static Qt startup experiment: build Qt Widgets, Multimedia and SVG into the Windows executable, retain the existing shared media stack, verify native/offscreen launches and compare against the unmodified master on the same runner. Preserve corresponding Qt/application source and rebuild instructions. Windows CI run 46964119465 passed all 132 tests, portable validation and paired startup profiling (warm readiness 132.80 ms shared / 99.04 ms static). Client cold startup and interactive audio validation pending. First CI attempt built Qt Base and SVG but failed configuring Multimedia because ShaderTools was missing; build and source artifact now include Qt Shader Tools before Multimedia.

- [x] M57 Optimize startup and first import and publish the paired Windows benchmark. Client cold and ETW measurements remain open.

### M57 Desktop startup and first import

Status: Implemented on master and verified in Windows CI run 45491979048. All 132 tests passed. Warm startup fell from 201.4 to 194.7 ms, single-video import from 18.2 to 9.5 ms, and twelve-job import from 29.8 to 13.6 ms. The CI artifact contains both portable builds and the timestamped benchmark launcher. See [the startup report](docs/dev/windows-startup.md).

* Keep the Main tab visible at launch. Construct log editors on first visit and leave background work off the GUI thread.
* Prepare imports and probe the first source off-thread. Apply the completed queue update on the GUI thread and keep edits to existing jobs responsive.
* Record timing, CPU, memory, event-loop timer lateness, and populated-queue import on Windows. Include the two portable builds and the benchmark launcher in a GitHub Actions artifact.

- [x] M0 Repository inspection completed.
- [x] M1 Repo scaffolding docs completed.
- [x] M2 Project skeleton completed.
- [x] M3 Core-only build foundation completed.
- [x] M4 Dependency strategy and adapter seams completed.
- [x] M5 Core job and configuration contracts completed.
- [x] M6 Media input inspection completed.
- [x] M7 Decode and normalized processing flow completed.
- [x] M9 Software encoding backends completed.
- [x] M10 Subtitle renderer abstraction completed.
- [x] M14 libassmod subtitle burn-in completed.
- [x] M8 Intro/outro timeline composition completed.
- [x] M12 First usable desktop GUI completed.
- [x] M13 Windows portable packaging slice completed.
- [x] M13 Usability and safety slice completed.
- [x] M15 Hardening and handoff completed.
- [x] M16 Streaming transcoding pipeline completed.
- [x] M17 Desktop GUI quality and usability completed.
  * Remaining FFMS2 preview-backend follow-up and CI validation are deferred and no longer block M17 completion.
  * M18 Automatic output naming completed.
  * M19 Automatic subtitle selection completed.
  * M20 FontCollector-based subtitle font recovery completed.
  * M21 Global parallel batch encoding with bounded job counts and pre-reserved output naming completed.
  * M22 FFMS2 preview latency investigation and responsiveness hardening completed.
- [x] M23 Encode-throughput investigation and subtitle-free fast path completed.
- [ ] M24 Subtitle-enabled encode-throughput investigation and optimization awaiting external validation.
- [ ] M25 Thumbnail pre-roll implemented; awaiting CI validation.
- [x] M27 JSON settings and reliable output naming implemented; awaiting GitHub Actions revalidation after CI follow-up fixes.
- [x] M28 Toshi mode and duplicate encode entries implemented; awaiting GitHub Actions validation.
- [x] M29 libassmod `\img` asset registration implemented; awaiting GitHub Actions validation.
- [x] M30 Bundled Pyidaungsu UI font fallback and configurable app UI font implemented; awaiting GitHub Actions validation.
- [x] M31 Encoding profiles, resize presets, and audio track selection implemented; awaiting GitHub Actions validation.
- [x] M32 Urgent subtitle/video sync correctness fix implemented; awaiting GitHub Actions validation.
- [x] M33 Segment-local subtitle timing diagnostics and recombine investigation implemented; awaiting GitHub Actions validation.
- [x] M38 Resize subtitle canvas crash/cutoff fix implemented; awaiting GitHub Actions validation.
- [x] M39 Folder-based automatic output naming implemented; awaiting GitHub Actions validation.
- [x] M40 Vertical-resolution output naming token implemented; awaiting GitHub Actions validation.
- [x] M41 Crash dump writer reliability follow-up implemented; awaiting GitHub Actions validation.
- [x] M42 First-job subtitle burn-in crash hardening implemented; awaiting GitHub Actions validation.
- [x] M43 Preview transport yellow icon consistency implemented; awaiting GitHub Actions validation.
- [x] M44 libassmod mangetsu branch switch implemented; awaiting GitHub Actions validation.
- [x] M45 Subtitle renderer timestamp epsilon audit implemented; awaiting GitHub Actions validation.
- [x] M46 Busy indicator yellow circle color implemented; awaiting GitHub Actions validation.
- [x] M47 Uncaught C++ encode crash diagnostics implemented; awaiting GitHub Actions validation.
- [x] M48 FFmpeg/libassmod hardsub filter backend implemented; awaiting GitHub Actions validation.
- [x] M49 Trim-aware subtitle source timeline correction implemented; awaiting GitHub Actions validation.
- [x] M50 Encode ring geometry and live output size refresh implemented; awaiting GitHub Actions validation.
- [x] M51 Portable dependency closure and startup verification implemented; awaiting GitHub Actions validation.
- [x] M52 Accurate, legible toolbar progress ring implemented; awaiting GitHub Actions visual/build verification.
- [x] M53 Animated yellow progress arc correction implemented; awaiting GitHub Actions validation.
- [x] M54 Set the displayed application version to Utsure v3.0 on master; awaiting GitHub Actions validation.
- [x] M55 Profile Windows portable startup and establish a baseline before changing runtime behavior.
- [ ] M56 Windows CI and the same-runner warm comparison passed. Cold desktop measurements and interactive audio/preview verification remain open.

### M56 Optimize Windows portable startup

Status: Implemented on master. Windows CI run 43616220926 passed 123 tests, both smoke checks, 22 native launches and closes, and portable diagnostic dump generation. Warm median fell from 204.8 ms to 183.3 ms. Reboot-controlled startup and interactive audio/preview are pending. See [the startup report](docs/dev/windows-startup.md).

* Defer notification audio, worker threads, the drag overlay, and the Encode and Special editors to their first use.
* Share the validated settings snapshot, reduce font and icon lookup work, and retain early crash handling.
* Compare the optimized package with the M55 baseline on the same Windows runner. Reboot-controlled measurements remain a separate desktop verification step.

### M55 Profile Windows portable startup

Status: Warm baseline recorded in Windows CI run 43612049502. All 123 tests and both portable launch checks passed. Warm median was 248.5 ms across ten launches.

* Trace process creation to main on Windows, startup stages through the first paint, and the subsequent event-loop turn.
* Run repeated native launches of the extracted portable build in Windows CI and retain timings and host details.
* Treat hosted-runner measurements as warm-launch evidence. Use reboot-controlled launches and WPR for cold-start and loader attribution.

### M54 Display Utsure v3.0

Status: Implemented; awaiting GitHub Actions validation.

Scope:
  * Change the user-facing version on master to Utsure v3.0 without modifying the settings-file schema or dependency versions.

Implementation:
  * Set CMake's authoritative project version to 3.0, inherited by Qt application metadata and build/crash diagnostics.
  * Use "Utsure v3.0" for the title bar and Info dialog, with the version coming from BuildInfo instead of a separate UI hardcoded value.
  * Align the fallback and descriptive BuildInfo strings with v3.0.
  * Leave AppSettings::kCurrentVersion unchanged at 1 because it is the JSON settings schema, not the application release.

Validation:
  * Static validation of version flow and changed strings; compile and smoke tests are performed by GitHub Actions per AGENTS.md.

### M53 Restore spinning progress and disabled-icon gold

Status: Implemented; awaiting GitHub Actions validation.

Scope:
  * Restore motion of the progress arc during active encoding as well as preparation.
  * Ensure the Start button retains its gold icon while deliberately disabled during encoding.
  * Preserve the 20 px outer ring diameter, 22 px icon slot, the 3.4 px stroke and exact progress sweep.

Implementation:
  * Rotate the foreground arc by the existing animation phase every 90 ms, keeping the gray-gold track stationary and preserving the exact progress fraction as the arc sweep.
  * Preserve flat caps and no minimum sweep, so the visible yellow extent never exceeds the actual percentage.
  * Reuse fixed_color_icon_from_pixmap() to supply the same gold pixmap for Normal, Disabled, Active and Selected Qt icon states. Finish QPainter before producing the icon.
  * Keep unknown-progress preparation activity animation separate from measured encoding progress and do not change progress accounting or layout.

Validation:
  * Source invariants checked for rotation independent of the measured sweep, explicit disabled-mode icon pixmaps, and the existing timer's phase update.
  * GitHub Actions Windows build and packaged startup tests provide compilation/runtime validation. No local compilation per AGENTS.md.

### M52 Accurate, legible toolbar progress ring

Status: Implemented; awaiting GitHub Actions validation.

Scope:
  * Make the existing toolbar encoding ring visually large enough for a 30px button without modifying the surrounding layout.
  * Keep progress percentage truthful: do not introduce round caps, a minimum visible arc, or any non-linear scaling.
  * Preserve a spinning activity indicator only for the unknown-progress preparation state.

Implementation:
  * Render a 20px outer-diameter ring in a 22px logical icon at 2x resolution for crisp anti-aliasing, and request a 22px busy icon rather than shrinking it into the default 16px icon slot.
  * Increase the background track visibility while preserving the gold progress color and 3.4px stroke.
  * Render determinate progress as a stationary clockwise sweep from 12 o'clock with exact 360° * fraction and flat ends; zero has no gold arc and 100% is the complete ring.
  * Rotate a distinct activity arc only while the queue is preparing and has no measurable encoding fraction.
  * Preserve the current timer for selected-job output-size refreshes and restore the normal play icon's 16px size on idle.

Validation:
  * Inspect geometric invariants and representative progress sweeps (0, 6.2, 25, 50, 75, 100%); no local compilation per AGENTS.md.
  * GitHub Actions Windows CI must build and smoke-test the updated application.

### M51 Portable dependency closure and startup verification

Status: Implemented; awaiting GitHub Actions validation.

Scope:
  * Repair missing Windows portable runtime DLLs: libaom.dll, libcairo-2.dll, libdav1d-7.dll, and libgobject-2.0-0.dll.
  * Stage transitive dependencies of the actual shipped Utsure EXE, FFmpeg tools, Qt plugins, and helper executables.
  * Preserve pinned FFmpeg 9.0/Mangetsu, FFMS2 and Qt versions.

Implementation:
  * Add the four reported dependencies to the required MSYS2 runtime staging set.
  * Recursively scan each shipped PE binary's import table via objdump, resolve non-Windows DLLs from the app bundle or pinned dependency prefixes, and copy missing imports into the portable root.
  * Fail packaging for unresolved imports instead of succeeding because PATH supplies a build-machine-only DLL.
  * Treat Windows OS DLLs and API-set forwarders as external system-provided libraries.
  * Check the actual exit code of the isolated extracted portable executable smoke test.

Validation:
  * GitHub Actions on Windows must validate the complete package and startup. No local compilation, per AGENTS.md.

### M50 Encode ring geometry and live output size refresh

Status: Implemented; awaiting GitHub Actions validation

Scope:
  * Make the thick toolbar encode arc's visible sweep match its canonical timeline progress fraction.
  * Refresh the actual output file size during encoding, including intervals between progress callbacks.

Implementation approach:
  * Use flat caps for the determinate arc and inset the shared track/arc centerline by half the existing stroke width.
  * Keep the core timestamp-based progress calculation and read the live output file size from disk on the existing busy timer.
  * Validate geometry and file handling statically; local compilation is prohibited by repository instructions.

Implemented:
  * Kept the 3.4 px stroke, used flat caps, and rendered the supplied progress fraction as a floating-point arc sweep on the same inset path as the background track.
  * Reused the busy timer to refresh the selected job's on-disk output size between encode progress callbacks; missing or non-file paths display `--`.
  * Confirmed the existing core progress fraction prioritizes encoded output end timestamps divided by planned output duration, including trims, intro/outro, and thumbnail preroll.

Validation:
  * Statically checked 0, 1, 10, 25, 50, 75, 99, and 100 percent sweeps, track alignment, 6 px outer radius within the 18 px pixmap, and the full-circle completion path.
  * `git diff --check` passed. Local compile/CTest execution was not run because repository instructions reserve that for GitHub Actions.

### M49 Trim-aware subtitle source timeline correction

Status: Implemented; awaiting GitHub Actions validation

Scope:
  * Correct subtitle rendering for start-trimmed encodes without rewriting ASS event timestamps or applying an arbitrary delay.
  * Define one source-media-time/output-relative-time boundary and preserve subtitle events that overlap the retained encode range.
  * Keep FFmpeg stream start PTS, seek landing timestamps, requested trim bounds, subtitle render time, and encoded output PTS in explicit timeline domains.
  * Cover no-trim, ordinary/fractional trim, trim-boundary and long-running overlap cases, trim end, VFR-derived output timing, and non-zero stream origins with focused regression checks.

Implementation approach:
  * Convert the main segment's zero-based output-relative frame time to original source/media time exactly once at the subtitle-render handoff by adding the requested trim start.
  * Keep the complete original ASS script loaded in Mangetsu/libassmod so interval overlap behavior is decided by the renderer on its original event timeline.
  * Express streaming seek and trim comparisons relative to the selected FFmpeg stream's start PTS instead of mixing raw stream PTS with media-relative trim values.
  * In the FFmpeg-filter backend, evaluate the ASS filter before rebasing retained video PTS to zero.
  * Add unit-level timeline boundary coverage and strengthen the existing trimmed burn-in diagnostics to assert the source/media timestamp actually passed to the renderer.

Implemented:
  * Added SourceTimelineMapping as the shared boundary among raw FFmpeg stream PTS, source/media time, requested trim bounds, and output-relative time.
  * Changed the internal streaming subtitle handoff to pass output_relative_time + trim_start to Mangetsu/libassmod while leaving encoded output PTS zero-based.
  * Kept the complete original ASS track loaded without event filtering or timestamp rewriting, preserving events whose half-open intervals overlap the retained range.
  * Made streaming seek, decoded-frame trimming, packet trim-end checks, and audio sample trimming account for the common non-zero source origin while retaining deliberate audio/video stream offsets.
  * Changed the FFmpeg-filter backend to establish PTS-STARTPTS+trim_start/TB before the ASS filter and apply final output PTS rebasing only after subtitle composition.
  * Renamed subtitle composition diagnostics to report subtitle_source_time_us explicitly.
  * Added source/output mapping coverage for no trim, ordinary and fractional trims, exact boundaries, fully pre-trim and post-trim events, long-running overlap, trim end, VFR-derived frame times, keyframe preroll classification, and non-zero PTS origins.
  * Strengthened the existing trimmed hardsub media regression so a 0-450 ms ASS event trimmed at 250 ms must render on output frame zero, remain active for five frames, and stop according to its original source end time.

Validation:
  * Local compile/CTest execution was not run because repository instructions reserve compiling/testing for GitHub Actions.
  * Static validation confirmed branch new-version, no modified ASS files, the complete ass_read_file track-loading path, required timeline conversion markers, and a clean git diff --check result apart from expected CRLF normalization notices.

### M48 FFmpeg/libassmod hardsub filter backend

Status: Implemented; awaiting GitHub Actions validation

Scope:
  * Add an opt-in `UTSURE_HARDSUB_BACKEND=ffmpeg_filter` backend for production hardsub encodes using the patched FFmpeg `ass`/`subtitles` filters.
  * Preserve the existing internal subtitle compositor for debugging and default behavior.
  * Add CI/build-script support for the `amanosatosi/FFmpeg` `7.1` commit `6282c1941e3611ce43a4dcbe83a679c0323b8b13` without removing the upstream FFmpeg mode.
  * Package `ffmpeg.exe`, `ffprobe.exe`, and their runtime DLLs with the Windows portable bundle.

Implementation approach:
  * Resolve the hardsub backend from environment/config at the encode-job boundary so GUI code stays thin.
  * When the FFmpeg filter backend is selected, bypass creation of the internal subtitle renderer and run a single external FFmpeg command that owns decode, scale/filter, subtitle composition, encode, audio handling, and mux.
  * Use only existing FFmpeg filter names, `ass` for sidecar or extracted ASS paths and `subtitles` only for embedded stream input.
  * Add robust FFmpeg filter-value escaping tests for Windows paths with spaces, apostrophes, commas, colons, backslashes, brackets, and Unicode.
  * First-pass limitation: thumbnail pre-roll remains tied to the internal renderer and is rejected clearly when `ffmpeg_filter` is forced.

Implemented:
  * Created branch `codex/ffmpeg-mangetsu-hardsub-backend` from `main`.
  * Added `UTSURE_HARDSUB_BACKEND=ffmpeg_filter` handling at the encode-job boundary.
  * Added a private FFmpeg filter hardsub backend that resolves `ffmpeg.exe`, verifies the Mangetsu `ass` filter options, builds a normal FFmpeg filtergraph with `ass=filename=...:mangetsu_rgba=auto:mangetsu_actor_colorcoding=auto`, runs FFmpeg externally, cleans failed partial output, and preserves cancellation by terminating the child process.
  * Kept the internal subtitle compositor as the default path and avoided creating the internal subtitle renderer when the FFmpeg filter backend handles subtitle burn-in.
  * Added robust FFmpeg filter-value path escaping and focused command-generation tests for Windows paths with spaces, apostrophes, commas, colons, backslashes, brackets, and Unicode.
  * Added `UTSURE_FFMPEG_SOURCE=mangetsu` support to the Windows FFmpeg build script for `amanosatosi/FFmpeg` branch `7.1` commit `6282c1941e3611ce43a4dcbe83a679c0323b8b13`, while preserving upstream mode.
  * Updated Windows CI to build libassmod before the Mangetsu FFmpeg build and to enable `--enable-libass`.
  * Updated portable packaging to include `ffmpeg.exe`, `ffprobe.exe`, and their runtime DLL dependency closure.
  * Added dependency-audit checks for the `ass` and `subtitles` filters and the Mangetsu `ass` filter options.
  * Updated CMake dependency validation to accept Mangetsu FFmpeg commit-version strings, while preserving upstream release-series validation.
  * Fixed CI follow-up failures by ensuring uncaught C++ exception crash sidecars use terminate-path C++ metadata and by building/registering the FFmpeg filter hardsub test executable with target-file CTest commands.
  * Added documentation for enabling, testing, and operating the FFmpeg filter hardsub backend.

Validation:
  * Local compile/CTest execution was not run because repository instructions reserve compiling/testing for GitHub Actions.
  * Static validation included Git Bash `bash -n` for edited CI shell scripts, a CMake parse check for `cmake/UtsureDependencies.cmake`, targeted source searches, and `git diff --check`.
  * `git diff --check` reported only line-ending normalization warnings for touched files.


### M47 Uncaught C++ encode crash diagnostics

Status: Implemented; awaiting GitHub Actions validation

Scope:
  * Analyze the provided Windows crash artifacts from `C:\anime\hyakkano 3\crash`.
  * Fix the diagnostic gap where repeated `0xE06D7363` C++ exception dumps show only `current_stage=starting`, `active_job_count=0`, and no thrown exception detail.
  * Keep changes limited to crash/exception context and encode-launch failure handling unless the dump analysis identifies a narrower encoding-path defect.

Implementation approach:
  * Parse the minidump and sidecars without local compilation; repository validation remains GitHub Actions based.
  * Capture active C++ exception type/message in the terminate crash sidecar before writing a dump.
  * Add focused regression coverage for terminate-exception metadata and encode-runner crash context preservation.
  * Run only static validation locally.

Implemented:
  * Parsed the provided crash artifacts and confirmed the repeated dumps are `0xE06D7363` Microsoft C++ exception records raised from `KERNELBASE.dll`, with empty encode context and no active runner state.
  * Changed the vectored exception handler so first-chance software exceptions are ignored and only hard-fault SEH codes, such as access violations and stack overflows, trigger the backup dump path.
  * Added C++ terminate metadata fields to crash markers and JSON sidecars: `cxx_exception_active`, `cxx_exception_type`, and `cxx_exception_message`.
  * Extended crash writer tests with a handled C++ exception child process that must not write crash artifacts and an uncaught C++ exception child process that must write the new terminate metadata.
  * Updated crash dump docs to describe the hard-fault-only vectored handler and C++ terminate metadata.

Validation:
  * Local compile/CTest execution was not run because repository instructions reserve compiling/testing for GitHub Actions.
  * Static validation included `git diff --check` and targeted searches for the new C++ exception metadata and vectored handler behavior.

### M46 Busy indicator yellow circle color

Status: Implemented; awaiting GitHub Actions validation

Scope:
  * Change only the top-right start/encode busy indicator circle color to the app's established gold accent.
  * Do not change layout, icon size, animation timing, progress semantics, or encode behavior.

Implemented:
  * Changed the busy indicator track from the previous purple accent to `#ffce2e` with the existing transparency, matching the rest of the app's yellow treatment.

Validation:
  * Local compile/run was not performed because repository instructions reserve build and test validation for GitHub Actions.
  * Static validation included `git diff --check`.

### M45 Subtitle renderer timestamp epsilon audit

Status: Implemented; awaiting GitHub Actions validation

Scope:
  * Audit the streaming subtitle burn-in timestamp path from decoded/output PTS through subtitle render requests and the libassmod/Mangetsu render call.
  * Keep integer PTS/microsecond/millisecond paths integer.
  * Add epsilon protection only for explicit double-seconds to renderer-milliseconds conversion support.

Implementation approach:
  * Preserve the existing main-segment subtitle clock and integer microsecond render request contract.
  * Add narrow subtitle timestamp conversion helpers: integer microseconds-to-renderer-milliseconds by integer division, and double seconds-to-renderer-milliseconds with Aegisub-style underflow epsilon.
  * Route the libassmod/Mangetsu render call through the integer helper and add focused conversion tests without running local compile/CTest, per repository instructions.

Implemented:
  * Audited the streaming subtitle handoff path: decoded/output PTS values are rescaled as integer PTS/microseconds, main subtitles use a segment-relative integer microsecond clock, and libassmod/Mangetsu rendering receives integer milliseconds.
  * Added subtitle timestamp conversion helpers, keeping integer microseconds-to-milliseconds as integer division and applying the `1e-6` epsilon only to explicit double-seconds conversion.
  * Routed the libassmod/Mangetsu `ass_render_frame_auto()` call through the integer helper so copied RGBA, direct RGBA, and legacy bitmap paths share the same renderer timestamp source.
  * Extended existing low-rate subtitle handoff/lifecycle diagnostics with the final `renderer_pts_ms` value passed to the renderer.
  * Added subtitle renderer timestamp conversion tests for the 518810 ms double-underflow case, exact boundaries, integer-path truncation, non-finite input, and int64 overflow clamping.

Validation:
  * Local compile/CTest execution was not run because repository instructions reserve compiling/testing for GitHub Actions.
  * Static validation included targeted searches for subtitle double-seconds-to-milliseconds conversions and `git diff --check`.

### M44 libassmod mangetsu branch switch

Status: Implemented; awaiting GitHub Actions validation

Scope:
  * Change the CI/default libassmod source ref from the previous mainline commit pin to the `mangetsu` branch.
  * Keep the change limited to dependency acquisition, diagnostic ref propagation, and setup/dependency documentation.

Implementation approach:
  * Set the workflow and local CI script defaults to `UTSURE_LIBASSMOD_REF=mangetsu`.
  * Resolve branch refs through `origin/<branch>` after fetch so reused dependency checkouts do not silently build a stale local branch.
  * Update Windows setup and dependency docs to describe the `mangetsu` branch source.

### M43 Preview transport yellow icon consistency

Status: Implemented; awaiting GitHub Actions validation

Scope:
  * Restore the toolbar and preview transport controls to one yellow icon treatment so add, remove, settings, info, play, stop, frame-step, trim, and jump controls do not mix yellow and white/gray states.
  * Keep the change limited to existing Qt icon rendering and preview button styling.

Implementation approach:
  * Preserve loaded SVG pixmaps across normal, active, selected, and disabled `QIcon` modes so Qt does not auto-desaturate the transport icons.
  * Recolor the remaining frame-step preview SVGs and timeline fallback text to the same gold accent.

### M42 First-job subtitle burn-in crash hardening

Status: Implemented; awaiting GitHub Actions validation

Scope:
  * Treat the reported crash as an intra-job race/lifetime problem rather than stale state from a previous job.
  * Audit direct libassmod bitmap use, streaming frame ownership, and subtitle worker ordering around subtitle burn-in.
  * Prefer safe copied subtitle bitmap ownership by default unless a direct mode is explicitly requested.
  * Add narrow env/debug isolation switches for worker count, synchronous subtitle behavior, copied bitmap mode, direct-bitmap disablement, and global libassmod serialization.
  * Keep encode behavior, GUI workflow, and unrelated performance work unchanged.

Implementation approach:
  * First, make app-owned copied subtitle bitmaps the default so no `ASS_ImageRGBA` pointer needs to survive beyond the current render/composite loop.
  * Second, wire isolation env flags into the existing runtime option and worker-count resolver instead of introducing new scheduling infrastructure.
  * Third, add low-rate lifecycle/handoff logs through the existing runtime/crash-context callback path.
  * Fourth, update focused tests/docs and rely on GitHub Actions for compile/CTest validation per repository rules.

Implemented:
  * Changed subtitle bitmap transfer to app-owned copied mode by default; direct bitmap use remains available only through explicit `UTSURE_SUBTITLE_BITMAP_MODE=direct` unless a force-copy/disable flag is set.
  * Added isolation flags: `UTSURE_VIDEO_WORKERS=<1-4>`, `UTSURE_SUBTITLE_SYNC=1`, `UTSURE_SUBTITLE_BITMAP_COPY=1`, `UTSURE_DISABLE_DIRECT_SUBTITLE_BITMAPS=1`, and `UTSURE_LIBASS_GLOBAL_LOCK=1`.
  * Routed `UTSURE_SUBTITLE_SYNC=1` through copied bitmap transfer, serialized subtitle composition, and global libassmod serialization.
  * Extended libassmod lifecycle diagnostics with bitmap/composition modes and global-lock state.
  * Added low-rate streaming handoff logs for subtitle composite start/end and encoder submission, including frame id, RGBA buffer pointer/size/stride, native frame pointer, worker/thread id, subtitle modes, and transfer path.
  * Removed a moved-from frame log read in the encoder submission path by capturing the source codec name before `push_frame(std::move(...))`.
  * Added runtime resolver assertions for copied default, direct opt-in, force-copy flags, sync mode, and video worker override.
  * Extended stress/reproducer CTest registration with the reported timestamp repeat and explicit `UTSURE_VIDEO_WORKERS=2` copied/direct serialized stress runs.
  * Updated architecture docs to describe copied ownership as the normal subtitle tile path and list crash-isolation env flags.

Validation:
  * Local compile/CTest execution was not run because repository instructions reserve compiling/testing for GitHub Actions.
  * Static validation included `git diff --check` and targeted searches for stale direct-mode expectations, ASS image pointer handling, new env flags, and handoff diagnostics.

### M41 Crash dump writer reliability follow-up

Status: Implemented; awaiting GitHub Actions validation

Scope:
  * Make app-side crash dump artifact creation diagnosable when no fresh `.dmp` appears after a crash.
  * Keep the fix in the existing app crash writer and startup path; do not change encode behavior.
  * Add a manual diagnostic dump command and focused crash-writer regression coverage.

Implemented:
  * Startup now logs crash dump writer enablement, resolved directory, existence/writability, installed handler state, pid, build version, git commit, and previous unhandled-exception filter pointer.
  * Crash stems now include millisecond precision, process id, thread id, and a sequence number; path selection avoids silently overwriting any existing dump, sidecar, log, handler marker, or failure marker.
  * Crash handling writes `<stem>.handler-entered.txt` before attempting `MiniDumpWriteDump`.
  * Minidumps are opened with no-overwrite creation, and failures produce `<stem>.dump-failed.txt` plus JSON sidecar metadata including dump success, error code, attempted path, exception code, and exception address when available.
  * Added a vectored exception handler backup and a one-shot exception dump guard so the vectored handler and top-level filter do not produce duplicate dumps for the same exception.
  * Added `--write-diagnostic-dump` for manual dump-path verification without waiting for a crash.
  * Updated crash dump docs with partial-artifact interpretation and optional Windows Error Reporting LocalDumps fallback guidance.
  * CI follow-up: renamed the sidecar metadata member away from Windows' `exception_code` macro while preserving the JSON/marker key, and guarded the streaming pipeline `NOMINMAX` define.

Validation:
  * Local compile/CTest execution was not run because repository instructions reserve compiling/testing for GitHub Actions.
  * Static validation included `git diff --check` and targeted searches for stale crash filename patterns and crash writer helper call sites.

## Active assumptions

- The project uses CMake.
- The architecture stays split between a reusable `encoder-core` and a thin Qt 6 Widgets desktop shell.
- Subtitle burn-in is hidden behind an adapter boundary so `libassmod` is not coupled directly to the rest of the core.
- Intro and outro clips are modeled as timeline segments, not one-off pipeline branches.
- Output frame rate always follows the main source video.
- Correctness comes before performance work.
- Windows build validation is currently anchored in GitHub Actions because the local machine does not expose a Qt-capable compiler toolchain.
- `libassmod` is currently treated as a source dependency built into an isolated prefix, currently pointed at the upstream `mangetsu` branch, because it installs as a `libass`-compatible package name rather than a uniquely named `libassmod` package.
- Media inspection was intentionally pulled ahead of broader project/timeline contracts because those contracts need real stream metadata and explicit cadence fields instead of placeholder assumptions.
- The decode and normalized processing milestone is also being pulled ahead of the broader project/timeline contracts by explicit user request, but it remains limited to the main source path only.
- The software encoding backend milestone is also being pulled ahead of the broader project/timeline and session-orchestration milestones by explicit user request, and it remains limited to the main-source decoded video path with minimal codec configuration.
- The muxed-output job/config milestone is also being pulled ahead of broader timeline and session modeling by explicit user request, and it remains limited to main-source video-only output settings.
- The subtitle renderer abstraction milestone is also being pulled ahead of timeline assembly and subtitle burn-in integration by explicit user request, and it remains limited to a technology-agnostic renderer boundary plus timestamped RGBA-oriented render contracts.
- The libassmod subtitle burn-in milestone is also being pulled ahead of intro/outro and broader timeline work by explicit user request, and it remains limited to main-source ASS subtitle burn-in before final encode.
- The timeline composition milestone now includes ordered intro/main/outro segment assembly, decoded-stream stitching with aligned normalized audio, and encode-job integration while the output backend remains video-only.
- The hardening and handoff milestone is limited to validation coverage for the current pipeline, practical build/setup notes, packaging and release guidance, and a clearer roadmap split between near-term and later work.
- The current milestone is limited to replacing the full-clip decoded buffering path with a bounded-memory streaming pipeline while preserving cadence rules, subtitle burn-in behavior, intro/outro sequencing, and streamed A/V output.
- The current milestone is also limited to centering the active transcoder on FFmpeg 7.1's `libavformat`/`libavcodec`/`libswscale`/`libswresample` APIs while keeping subtitle burn-in inside the app and out of `libavfilter`.
- The current milestone now also includes pinning FFmpeg 7.1.x as an isolated source-built dependency in CI and the documented MSYS2 workflow so the build does not silently resolve a newer system FFmpeg.
- The current M17 preview slice pins FFMS2 to upstream commit `25cef14386fcaaa58ee547065deee8f6e82c56a2` instead of the `5.0` tag because that is the FFMS2 revision already used in the related Aegisub toolchain.
- The current M16 slice is limited to migrating the libassmod subtitle adapter from the legacy `ASS_Image` path to the fork's RGBA-capable render path where required, while preserving the existing renderer abstraction, timestamp rules, and streaming subtitle burn-in flow.
- The current subtitle-rendering behavior mirrors Aegisub's libassmod provider: render through `ass_render_frame_auto()`, consume `ASS_ImageRGBA` only when libassmod marks the frame as requiring RGBA output, and otherwise consume the legacy `ASS_Image` list so upstream libassmod behavior remains unchanged.
- The current M16 hardening slice also includes fixing cadence validation for real-world CFR sources whose container stream time base is too coarse to represent the authoritative frame rate exactly.
- The current M16 timing hardening slice also includes replacing exact-step decoded video timestamp validation in the streaming path with monotonic timestamp-driven frame timing, while keeping nominal frame rate as encoder/report metadata instead of a per-frame gate.
- The current M16 hardening slice also includes replacing compressed-audio byte-guard failures with timestamp-based audio throttling, bounded decoded-audio queues, and a startup preroll rule so normal H.264 decode delay does not abort streaming jobs.
- The current M16 audio slice also includes fixing the normalized/output audio timeline to use sample-based time units instead of inheriting arbitrary source stream time bases, and adding centralized audio output mode resolution for Auto / Copy / AAC / Disable across core and GUI surfaces.
- The current M16 audio slice now routes the active streamer through one resolved output-audio plan so AAC encode, single-segment stream copy, and disabled-audio jobs all use the same core compatibility rules and preview/report summaries.
- The current M16 UX slice also includes replacing coarse encode-stage step progress with throttled frame-driven streaming progress that reports percent, encoded frames, encoded media time, and live EFPS through the existing observer and Qt worker/controller pipeline.
- The current M16 throughput slice also includes backend-managed multi-core video encoder threading, one explicit 70-frame bounded video handoff queue with backpressure in the streaming path, and a safe GUI process-priority control that stays outside encoder-core platform policy.
- The current M16 throughput slice now also includes explicit decoder/encoder thread selection, Auto / Conservative / Aggressive CPU usage modes, bounded parallel video normalization/subtitle preparation ahead of ordered encode, and lightweight per-stage runtime instrumentation.
- The current M17 slice is limited to reshaping the Qt Widgets desktop shell around a queue-based batch encode workflow that matches the provided HTML reference as closely as practical without replacing the existing app framework.
- The current M17 slice also includes native Qt placeholders for unfinished backend-backed features, especially the thumbnail subtitle-title integration surface and richer preview playback behavior, so the intended workflow is obvious without pretending the full implementation exists.
- The current M17 slice excludes automatic output naming, automatic subtitle selection, and new encode-core media policy beyond the minimum UI/controller wiring needed to expose the current pipeline cleanly.
- The current M17 slice now also includes shipping the new SVG-backed desktop icon dependency through the Windows MSYS2 workflow and documented local setup so the refreshed app shell configures reproducibly in CI.
- The current M17 slice now also includes a targeted regression pass from commit `882e2d24c6e665f2f742a8045f2e3874df251a2e` for SVG-backed action icons, branding consistency, queue-table rendering, Preview-vs-Task-Log semantics, native Windows caption behavior, and overly constrained desktop-shell sizing/density in the refreshed window.
- The current M17 preview slice now also includes replacing the temporary full-clip preview decode with a bounded frame-at-time decode path so Preview remains opt-in, usable on long sources, and shares subtitle composition without buffering an entire video into memory.
- The current M17 preview slice now also includes upgrading the right-side Preview tab from still-frame inspection to an opt-in transport-controlled preview player with a larger default 16:9 surface, hover-only playback controls, and icon-first trim navigation.
- The current M17 preview playback slice now also includes fixing request-generation handling so continuous visual playback can present intermediate frames while paused/offline state changes still invalidate delayed in-flight renders correctly.
- The current M17 preview playback slice now also includes replacing per-frame reopen/seek preview decode with a small cached frame-window path so initial seek/index work can be reused across nearby playback frames.
- The current M17 preview playback slice now also includes preview-resolution frame normalization so the cache window can span several seconds instead of only about one second of full-resolution RGBA frames.
- The current M17 preview playback slice now also includes a persistent core preview decode session so playback can keep reading forward across cache boundaries instead of stalling on repeated reopen/seek window refills.
- The current M17 preview slice now also includes restoring opt-in main-source preview audio so Preview can play synchronized source audio alongside the existing subtitle-rendered video preview without turning the preview path into a full media-player rewrite.
- The current M17 preview-audio hardening slice now also includes correcting the preview audio master-clock path so buffered `QAudioSink` progress is not mistaken for already-audible playback time.
- The current M17 preview-audio hardening slice now also includes rebuilding the Qt audio output path on each preview run so pause/seek/preview-off transitions cannot reuse stale sink or pull-device state.
- The current M17 preview-backend slice now also includes replacing the custom FFmpeg preview session path with an FFMS2-indexed preview-only backend for selected-job main-source video, audio, and seek behavior while leaving the main encode/transcode pipeline on the existing FFmpeg/core path.
- The current M17 preview-backend slice now also includes isolated FFMS2 dependency/build wiring and preview-index file reuse rules, but excludes any FFMS2 adoption in final encode behavior.
- The current M17 preview-pane usability slice is limited to keeping preview usable in smaller non-maximized windows by moving trim/time controls into the preview surface as hover overlays, while preserving the existing trim/timeline behavior and Preview-vs-Task-Log tab split.
- The current M17 preview-pane usability slice now also includes a smaller seek bar, a compact bottom control row with transport buttons on the left, non-playing timeline seek clicks, and left/right arrow frame stepping when the preview surface has focus.
- The current M17 preview-pane usability slice now prefers a compact dedicated preview footer beneath the surface, instead of a floating overlay, because that tracks the reference workflow more closely and preserves more usable picture area.
- The current M17 preview-pane usability slice now also hides that dedicated preview footer unless the pointer is over the preview region, so the default state gives more height back to the video surface.
- The current M18 slice is limited to predictable default output-path generation plus GUI wiring for custom text and manual override preservation; it does not add a separate output-container selector.
- The current M18 slice assumes the generated default should reuse the current output-path extension when one is already present and otherwise fall back to `.mp4` until a dedicated container-selection surface exists.
- The current M19 slice is limited to same-folder subtitle discovery with strict exact-stem and exact `.fx`-qualified matches; it intentionally avoids recursive search and loose partial-name guessing.
- The current M20 slice is limited to explicit FontCollector-based recovery for ASS/SSA subtitle session preparation, staged into a job-scoped temporary font directory and applied through the existing subtitle renderer abstraction when available.
- The current M21 slice is limited to global batch-level parallel scheduling, bounded per-job thread/buffer planning, and pre-reserved auto output naming; it does not add new per-queue tabs or broader encode-policy changes beyond those execution-planning surfaces.
- The current M22 slice is limited to FFMS2-based preview responsiveness: timing instrumentation, lower-latency interactive seek behavior, request coalescing hardening, and safer prefetch/session reuse without changing unrelated encode or GUI layout behavior.
- The current M23 slice is limited to identifying streaming encode bottlenecks, surfacing stage timing/runtime diagnostics, removing subtitle-free RGBA normalization overhead where possible, and reusing video conversion buffers without changing output quality defaults or subtitle-enabled behavior.
- The current M24 slice is limited to the subtitle-enabled streaming path: removing subtitle bitmap-copy overhead, moving subtitle render/composition off the ordered encode lane where practical, then hardening that path with diagnostics, isolation switches, and safer defaults when crash risk appears, all while preserving existing burn-in/timestamp/mux behavior without changing codec quality defaults.
- The current M24 crash-hardening pass is also limited to subtitle-path diagnostics, runtime isolation toggles for direct-vs-copied bitmap handling and worker-vs-serialized composition, defensive lifetime/stride assertions, subtitle stress coverage, and CI sanitizer support; it does not add unrelated GUI features or broader encode-policy changes.
- The current M24 slice also permits one narrow user-requested desktop-shell branding follow-up, limited to wiring the provided `logo.svg` and `icon.svg` into the existing Qt app resources without changing encode/core behavior.
- The current M24 slice also permits one narrow user-requested Windows shell-icon follow-up, limited to generating and embedding an executable icon resource from the provided `icon.svg` so Explorer and taskbar surfaces match the in-app branding without changing encode/core behavior.
- The current M24 slice also permits one narrow user-requested multi-audio follow-up, limited to enumerating source audio streams, deterministically selecting one core-owned active audio stream with Japanese preference, and keeping the current single-selected-stream GUI/pipeline behavior without adding a manual picker yet.
- The current M24 slice also permits one narrow user-requested desktop-shell drag-and-drop follow-up, limited to whole-window source-video intake with one centralized main-window import path, a non-recursive folder expansion helper, and no new queue-reordering or subpanel-specific drop behaviors.
- The current M24 slice also permits one narrow user-requested intro/outro compatibility follow-up, limited to keeping the main source authoritative while normalizing common intro/outro cadence, raster, sample-aspect-ratio, and audio sample-rate/channel-count mismatches in-core and in the streaming path, while keeping missing main-audio targets and invalid decoded timing/layout cases fatal.
- The current M24 slice also permits one narrow user-requested main-source trim follow-up, limited to threading explicit main-source trim ranges through the core job/timeline/streaming encode path so encoded output, progress totals, and subtitle timing respect the kept range without turning trim into a GUI-only seek hack.
- The current M24 slice also permits one narrow user-requested preview trim follow-up, limited to making the FFMS2/Qt preview path honor the selected main-source trim window exactly by clipping preview-side decoded frame/audio windows, rebasing preview playback state on trim edits, and keeping export behavior unchanged.
- The current M24 slice also permits one narrow user-requested preview-navigation follow-up, limited to decoupling manual preview browsing from the selected trim markers so users can keep refining `IN/OUT` after setting them, while preserving trim jump buttons and export trim behavior.
- The current M24 slice also permits one narrow user-requested preview-control follow-up, limited to reducing preview seek/play startup latency with smaller synchronous preview windows and lighter audio preroll, plus a timestamp-badge jump dialog for timecode and frame entry, without changing encode behavior or broader layout structure.
- The current M24 slice also permits one narrow user-requested preview-stability follow-up, limited to hardening repeated FFMS2 preview seeks against session-state churn and tightening preview playback A/V start alignment without changing encode behavior or broader desktop layout structure.
- The current M24 slice now also includes a long-run encode crash-hardening pass, limited to streaming subtitle-path diagnostics, bounded default memory/thread behavior, Qt encode-worker shutdown safety, and cheap sequential stability coverage; 1.5x repro coverage uses a generated time-compressed source because the current core job model does not expose a user-facing speed setting.
- The CMake AddressSanitizer option remains available for future manual or scheduled CLANG64 validation, but the separate subtitle sanitizer CI job has been removed to keep normal CI simpler.
- The current M24 CI slice now also includes bumping the Windows GitHub Actions JavaScript actions to Node 24-compatible releases, with a temporary `FORCE_JAVASCRIPT_ACTIONS_TO_NODE24` override during validation.
- The current M24 CI slice also permits one narrow user-requested cache follow-up, limited to temporarily disabling the FFmpeg GitHub Actions cache in the Windows workflow and leaving an explicit reminder to re-enable it on or after May 1, 2026, without changing unrelated build/test behavior.
- The current M24 slice also permits one narrow user-requested desktop-shell scrollbar follow-up, limited to existing Qt stylesheet accent-color tuning so scrollbars stay visible against the dark shell without changing layout or encode behavior.
- The current M24 slice also permits one narrow user-requested desktop-shell encode-progress follow-up, limited to surfacing the existing frame-driven encode percentage in the Status text and existing rotating start-button indicator without changing broader layout, queue behavior, or core encode policy.
- The current M24 slice also permits one narrow user-requested desktop-shell/defaults follow-up, limited to thickening that existing busy-ring stroke, swapping only its foreground progress arc to the app's established gold accent while keeping the current track color, and aligning the default video CRF/preset values to `22` / `fast` without changing broader layout or encode policy.
- The current M24 slice also permits one narrow user-requested encoder-policy follow-up, limited to shifting recoverable audio-output-mode mismatches from fatal errors to warned best-effort fallback behavior without weakening existing memory-safety or container-validity guards.
- The current M24 slice also permits one narrow user-requested runtime-anomaly follow-up, limited to standardizing continue-vs-log-vs-fail handling across inspected media/timeline/subtitle hotspots with one small internal classification scheme and clearer user-facing messages, without rewriting unrelated pipeline architecture.
- The current M24 slice also permits one narrow user-requested subtitle reliability follow-up, limited to making app-side direct RGBA composition less brittle around clipped/off-frame libassmod tiles while still trusting positive-size libassmod render nodes and preserving hard failures for unsafe app-side memory access.
- The current M24 slice also permits one narrow user-reported desktop responsiveness follow-up, limited to keeping FontCollector as the primary ASS render font-preparation path while preventing GUI-thread queue-start stalls and avoiding repeated FontCollector runs for unchanged subtitles within the same app session.
- The current M24 slice also permits one narrow user-reported main-segment SAR follow-up, limited to accepting harmless decoded-frame sample-aspect-ratio metadata disagreements from the main source while preserving the inspected main output SAR for subtitle setup and encoded frame metadata.
- Runtime anomaly policy note: harmless no-op cases are skipped, recoverable normalization and reduced-fidelity fallbacks continue with diagnostics, clearly unsupported setups fail in preflight when they can be detected early, and only unsafe/corrupt runtime states remain encode-stopping failures.
- The earlier M24 subtitle render scheduling hardening pass added per-frame render diagnostics and worker coverage; M32 now supersedes the output-timeline timestamp policy for main subtitles with a main-video-relative subtitle clock.
- The current M25 slice is limited to thumbnail pre-roll: auto-discovering a `thumbnail.*` image beside the selected subtitle, loading the matching same-stem `.ass` overlay such as `thumbnail.ass`, exposing the `utsure_data` actor line text for per-job editing without modifying the original ASS file, normalizing the thumbnail image to final output dimensions, rendering the edited overlay through libassmod onto the normalized thumbnail image, and prepending the resulting still as the first two video frames before any intro/main/outro content.
- The M25 implementation assumes `thumbnail.*` matching is case-insensitive on the file stem and supports common FFmpeg-readable still formats (`.png`, `.jpg`, `.jpeg`, `.webp`, `.bmp`, `.tif`, `.tiff`); manually chosen thumbnail images may differ from final output dimensions when they match the output aspect ratio within encoder-safe resize rounding tolerance and can be normalized safely. Thumbnail upscaling is not enabled, so smaller manual images are rejected with an explicit diagnostic instead of being silently enlarged.
- The current M32 slice is limited to main-subtitle timing correctness in the streaming burn-in path: main subtitles render only on main-segment frames, subtitle render timestamps are main-video-relative, thumbnail/intro/outro frames do not receive main subtitles, and the obsolete full-output subtitle timing mode is rejected instead of silently changing user intent.
- The current M33 slice investigated strict segmented intermediate recombine and intentionally deferred it. Implemented now: segment-local clocks inside the existing streaming pipeline, plus diagnostics for segment name, output timestamp, segment-relative timestamp, and subtitle timestamp. Not implemented now: strict intermediate render/recombine. Future intermediate recombine work must preserve output geometry/cadence/audio shape, silence generation, selected main audio, non-ASCII paths, deterministic temporary cleanup, and CI coverage before replacing the current muxer.
- The current test-suite cleanup slice introduces CTest labels: `unit`, `integration`, `media`, `slow`, `stress`, `smoke`, and `regression`. Normal Windows CI now runs `ctest -LE slow`, preserving unit/light integration/media smoke coverage while skipping execution of explicitly labeled slow media regressions. This first slice does not reduce CI build time yet because the Windows build script still builds the registered test binaries before CTest filtering.
- The current M39 slice is limited to automatic output naming: default output names now use `[custom text] source-parent-folder - NN.ext`, sequence discovery scans existing matching outputs numerically, and source file stems are not used for the folder-name token.
- The current M40 slice is limited to output naming token rendering: custom templates that include the optional resolution token now render final output height labels such as `1080p` instead of raw dimensions such as `1920x1080`.

## Architecture direction

- `encoder-core`
  - Owns project state, media probing, timeline assembly, subtitle composition requests, encode orchestration, and validation rules.
- `desktop-app`
  - Owns Qt Widgets windows, user actions, progress display, and error presentation.
- `media adapter`
  - Wraps FFmpeg access for probing, decode, filter, and encode operations.
- `subtitle renderer adapter`
  - Wraps `libassmod` so subtitle rendering details stay isolated.
- `timeline model`
  - Represents ordered segments: intro, main source, outro, and subtitle overlays.

## Highest-risk design choices

- Dependency strategy on Windows: how Qt 6, FFmpeg, `libassmod`, `libx264`, and `libx265` are acquired, versioned, and reproduced later on CI and other platforms.
- Timeline and timebase rules: keeping the main source frame rate authoritative while still accepting intro/outro clips with mismatched properties.
- Burn-in placement: deciding whether subtitle rendering is inserted through FFmpeg filtergraph composition, custom frame processing, or a hybrid approach.
- FFmpeg pipeline ownership: choosing how much logic lives in filtergraphs versus explicit C++ orchestration.
- Packaging and codec availability: binary distribution constraints for H.264/H.265-capable builds.

## Milestones

### M2 Bootstrap repository layout and root build entry

Status: Completed

Scope:
- Create the top-level repository layout needed for source, tests, docs, scripts, and CMake support.
- Add the root `CMakeLists.txt` and only the minimum non-product scaffolding needed to configure the project.
- Add a `.gitignore` and a short root `README.md`.

Likely files/modules:
- `CMakeLists.txt`
- `.gitignore`
- `README.md`
- `cmake/`
- `docs/architecture/`
- `src/core/`
- `src/app/`
- `tests/`
- `scripts/`

Risks:
- Locking in a folder layout that fights the future split between core and GUI.
- Adding too much build logic before the dependency strategy is settled.

Validation:
- Repository tree exists in the expected shape.
- `cmake -S . -B build` succeeds with placeholder targets or an intentionally minimal root configuration.

Done criteria:
- The repository has the initial top-level layout.
- The root CMake entry point configures successfully.
- No product features are implemented yet.

### M3 Establish core-only build and test foundation

Status: Completed

Scope:
- Create an empty `encoder-core` target and a minimal test target.
- Set compiler defaults, warning policy, and a small test harness.
- Keep the build usable before Qt or FFmpeg are fully wired.

Likely files/modules:
- `src/core/CMakeLists.txt`
- `tests/core/CMakeLists.txt`
- `tests/core/`
- `cmake/modules/`

Risks:
- Overcommitting to compiler flags or C++ standard settings too early.
- Letting test infrastructure pull GUI or media dependencies into the core build.

Validation:
- Configure and build the empty core target.
- Run the minimal test target successfully.

Done criteria:
- `encoder-core` builds.
- At least one minimal test target builds and runs.
- The core remains free of Qt Widgets dependencies.

### M4 Define dependency strategy and adapter seams

Status: Completed

Scope:
- Decide how the project locates and versions Qt 6, FFmpeg, `libassmod`, `libx264`, and `libx265`.
- Add the initial CMake integration points for third-party dependencies.
- Define the adapter boundaries that keep third-party APIs out of the core domain model.

Likely files/modules:
- `docs/architecture/dependencies.md`
- `docs/architecture/adapters.md`
- `cmake/modules/Find*.cmake` or equivalent config glue
- `src/core/include/`

Risks:
- Choosing a setup that works only on one Windows machine.
- Leaking FFmpeg or `libassmod` types into domain headers.
- Underestimating codec licensing and redistribution constraints.

Validation:
- Documented dependency path exists for local development.
- CMake can locate or intentionally gate the external dependencies with clear errors.

Done criteria:
- One reproducible dependency approach is selected.
- Adapter boundaries are documented.
- The build does not hard-wire GUI and core together.

### M5 Add core job configuration and muxed encode entry point

Status: Completed

Scope:
- Introduce the first stable core job/config types for source selection and output settings.
- Keep the fields limited to the current usable encode path: output path, codec, preset, and CRF.
- Keep the structure ready for later subtitle and timeline expansion without adding those fields yet.

Likely files/modules:
- `src/core/include/utsure/core/job/`
- `src/core/src/`
- `tests/core/`

Risks:
- Letting UI-oriented concerns leak into the core job/config model.
- Hard-coding today's encode path so tightly that subtitle or timeline fields become awkward later.

Validation:
- Core tests cover job construction and job-driven end-to-end muxed encode for one H.264 and one H.265 sample.
- Job/config contracts compile without Qt runtime dependencies.

Done criteria:
- Core public headers define the initial job/config contracts.
- The pipeline can produce muxed output through the job model.
- Output settings are explicit and remain separate from any UI layer.

### M6 Implement FFmpeg-based media probing and normalization rules

Status: Completed

Scope:
- Add a media probe service that reads stream properties from candidate inputs.
- Define the normalization rules the rest of the pipeline will rely on.
- Surface mismatch cases clearly for later GUI and validation use.

Likely files/modules:
- `src/core/media/`
- `src/core/adapters/ffmpeg/`
- `tests/integration/media/`

Risks:
- Ambiguity around VFR sources, time bases, and stream selection.
- Defining normalization rules too loosely and pushing errors downstream.

Validation:
- Probe known sample files and capture width, height, pixel format, frame rate, duration, and stream presence.
- Tests cover obvious mismatch scenarios for intro/outro inputs.

Done criteria:
- Media probe service returns structured metadata.
- The project can determine whether assets are compatible or require normalization.
- Output frame-rate derivation from the main source is enforced in the probe-to-project path.

### M7 Implement source decode and normalized processing flow

Status: Completed

Scope:
- Add a source decode service that reads the primary video and audio streams selected by the probe layer.
- Normalize decoded video frames and audio samples into explicit internal buffer types suitable for later composition and encode work.
- Keep timestamp handling, cadence preservation, and debug visibility explicit for the main-source-only path.

Likely files/modules:
- `src/core/include/utsure/core/media/`
- `src/core/src/media/`
- `tests/core/`
- `scripts/ci/`

Risks:
- Hiding cadence mistakes inside timestamp conversion or decode flush handling.
- Picking internal pixel/sample formats that are hard to reason about later.
- Letting decode details leak FFmpeg types into public core headers.

Validation:
- Decode generated sample media into internal video frame and audio sample objects.
- Verify representative frame/sample timestamps and normalization metadata.
- Verify the decode report is understandable enough to debug the flow from source packet timing to internal objects.

Done criteria:
- Source video frames decode into internal frame objects.
- Source audio samples decode into internal sample objects.
- Pixel/sample normalization rules are explicit in code and observable in tests.
- Timestamp handling is consistent and understandable for the main source path.

### M8 Assemble timeline segments for intro, main, and outro

Status: Completed

Scope:
- Build the timeline assembler that converts probed assets into an ordered output plan.
- Normalize or reject unsupported segment combinations according to the rules from M6.
- Keep intro/outro handling generic rather than branching around the main source path.
- Stitch decoded segment video and normalized audio into one composed timeline before subtitle burn-in and final encode.
- Keep subtitle timing explicit so the default behavior targets only the main segment, with an opt-in mode for full-output timeline timing later.

Likely files/modules:
- `src/core/timeline/`
- `src/core/project/`
- `tests/core/timeline/`

Risks:
- Hidden assumptions about resolution, audio layout, or segment boundaries.
- Accidentally creating special-case logic that makes later features harder.

Validation:
- Unit tests cover main-only, intro+main, main+outro, and intro+main+outro cases.
- Tests verify that output frame rate remains tied to the main source.
- Tests verify that the default subtitle scope stays confined to the main segment when intro/outro clips are present.
- GitHub Actions remains the authoritative compile-and-run validation environment for this milestone because the local machine does not expose a usable C++ compiler toolchain.

Done criteria:
- Timeline assembly works for the supported segment combinations.
- Unsupported combinations fail with explicit diagnostics.
- The encode-job path can emit intro+main+outro output video while keeping the stitched normalized-audio timeline aligned in-core for the later audio-output milestone.

### M9 Implement software encoding backends

Status: Completed

Scope:
- Add minimal software encoding backends for `libx264` and `libx265`.
- Encode the existing decoded main-source video frame stream into structurally valid outputs.
- Keep configuration minimal for v1: codec, preset, and CRF.

Likely files/modules:
- `src/core/include/utsure/core/media/`
- `src/core/src/media/`
- `tests/core/`
- `scripts/ci/`

Risks:
- Poor timestamp normalization between decoded frames and encoded packets.
- Overcoupling the backend implementation to one codec while claiming both.
- Shipping a path that produces technically writable files but structurally weak outputs.

Validation:
- End-to-end encode tests for one H.264 and one H.265 sample from the decoded main-source path.
- Verify that the output files can be inspected and decoded again with coherent video timestamps.
- Verify that output frame cadence remains tied to the main source.

Done criteria:
- A decoded frame stream can be encoded to H.264.
- The same path can encode to H.265.
- Output timestamps remain coherent.
- Resulting files are structurally valid.

### M10 Add subtitle renderer abstraction and libassmod adapter seam

Status: Completed

Scope:
- Introduce the subtitle renderer abstraction and session lifecycle in `encoder-core`.
- Define how the pipeline requests subtitle output at a given timestamp and receives RGBA-oriented overlay data.
- Keep `libassmod`-specific parsing and rendering behavior outside the abstraction and defer actual burn-in integration.

Likely files/modules:
- `src/core/include/utsure/core/subtitles/`
- `src/core/src/subtitles/`
- `src/core/adapters/libassmod/`
- `tests/core/`

Risks:
- Overfitting the abstraction to `libassmod` instead of a reusable renderer contract.
- Choosing a subtitle surface shape that makes later RGBA composition awkward.
- Pulling subtitle-specific policy into unrelated pipeline code before the timeline exists.

Validation:
- Core tests exercise subtitle session creation and timestamped render requests through the abstraction using a fake implementation.
- Public headers compile without exposing `libassmod` types or linking subtitle technology into unrelated core code.

Done criteria:
- There is a subtitle-renderer abstraction in `encoder-core`.
- The boundary is clean enough to support multiple implementations later.
- The rest of the pipeline depends on the abstraction, not directly on `libassmod`.

### M14 Integrate libassmod subtitle burn-in

Status: Completed

Scope:
- Implement the `libassmod`-backed subtitle renderer behind the core subtitle abstraction.
- Render ASS subtitle output at decoded frame timestamps and composite it onto RGBA video frames before final encode.
- Keep timestamp handling exact and defer intro/outro logic and broader timeline integration.

Likely files/modules:
- `src/core/include/utsure/core/subtitles/`
- `src/core/src/adapters/libassmod/`
- `src/core/src/subtitles/`
- `src/core/src/job/`
- `tests/core/`

Risks:
- Misinterpreting `libassmod` bitmap alpha/color semantics and producing weak burn-in output.
- Letting libass-specific choices leak out of the abstraction and into job or media headers.
- Counting subtitle timing correctly at frame boundaries while preserving the main-source cadence.

Validation:
- Core tests verify `libassmod` rendering visibility at representative timestamps for a sample ASS script.
- H.264 and H.265 burn-in job tests verify valid encoded outputs, preserved cadence, and visible subtitle changes in the encoded video.

Done criteria:
- The pipeline can load an ASS subtitle file.
- Subtitles render at the correct timestamps.
- Subtitle bitmaps composite onto output video frames before encode.
- The pipeline produces a valid encoded output with burned-in subtitles.

### M11 Extend encode support to H.265

Status: Merged into M9 software encoding backends

Scope:
- This scope was merged into M9 so the first backend milestone covers both H.264 and H.265.

Likely files/modules:
- `src/core/include/utsure/core/media/`
- `src/core/src/media/`
- `tests/core/`

Risks:
- Capability drift between H.264 and H.265 settings remains a risk inside M9.

Validation:
- Covered by M9 validation.

Done criteria:
- Covered by M9 done criteria.

### M12 Add thin Qt 6 Widgets desktop shell

Status: Completed

Scope:
- Replace the placeholder window with the first usable desktop encode workflow.
- Keep state management, validation, timeline assembly, and encode logic out of the GUI layer.
- Show asset selection, settings entry, stage-level progress, logs, and understandable error reporting.
- Support the current core scope only: main source, optional subtitle burn-in, optional intro/outro, H.264/H.265, preset, CRF, and output path.

Likely files/modules:
- `src/app/`
- `src/app/ui/`
- `src/app/presenters/` or equivalent thin coordination layer
- `tests/integration/app/`

Risks:
- Letting the GUI accumulate business rules.
- Weak cancellation and progress plumbing between GUI and core.

Validation:
- Application builds and launches on Windows.
- A basic encode flow can be started from the GUI and delegated to the core.
- GitHub Actions remains the authoritative compile-and-launch validation environment for this milestone because the local machine does not expose a Qt-capable compiler toolchain.

Done criteria:
- Qt Widgets shell launches and drives the core successfully.
- GUI remains thin and does not own timeline or encode policy.
- The first usable window exposes the minimum controls needed to build and run the supported encode job.

### M13 Harden correctness, packaging, and portability

Status: Completed

Current slice:
- Add GitHub Actions packaging for one portable Windows app bundle.
- Keep this slice limited to deployable runtime bundling and artifact publication.
- Defer the broader correctness, cancellation, recoverability, and cross-platform portability work until after the packaging path is in place.
- Packaging slice status: completed.
- Usability and safety slice status: completed.
- Usability and safety slice scope: preflight validation, safer defaults, clearer logs/errors, overwrite confirmation, and lightweight preview feedback for the existing GUI flow.

Scope:
- Expand test coverage around probe, timeline, subtitle, and encode correctness.
- Improve diagnostics, cancellation, and recoverability.
- Add Windows packaging and document the portability work needed for Linux/macOS.

Scope change:
- M13 closes with the Windows portable packaging path, GUI safety/preflight improvements, and the existing core correctness baseline.
- Deeper cancellation, recoverability, and cross-platform portability work is deferred into the roadmap instead of blocking the handoff milestone.

Likely files/modules:
- `tests/`
- `docs/architecture/`
- `scripts/packaging/`

Risks:
- Packaging complexity for FFmpeg and codec-enabled builds.
- Platform assumptions hidden in path handling, process setup, or toolchain logic.

Validation:
- Run the milestone test matrix.
- Produce a Windows build artifact with documented runtime dependencies.

Done criteria:
- The repository has a usable Windows packaging path.
- Major correctness risks are covered by tests.
- The remaining Linux/macOS gaps are documented explicitly.

### M15 Hardening and handoff

Status: Completed

Scope:
- Add a small number of high-signal validations around the most failure-prone current pipeline paths.
- Turn the Windows-first setup/build path into a practical developer handoff note.
- Document portable packaging and release considerations for the current Windows artifact.
- Separate the roadmap into near-term follow-up work versus later/deferred work.

Likely files/modules:
- `tests/core/`
- `tests/core/CMakeLists.txt`
- `README.md`
- `docs/setup/`
- `docs/release/`
- `docs/roadmap.md`

Risks:
- Spending effort on broad test expansion instead of the few code paths that remain materially under-validated.
- Leaving packaging/release expectations implicit and forcing later contributors to reverse-engineer CI behavior.
- Mixing next-step engineering work with longer-horizon portability and architecture ideas.

Validation:
- GitHub Actions builds the app, runs the focused core pipeline tests, smoke-tests the GUI, and validates the portable bundle.
- Repository docs describe the supported developer setup, packaging path, and staged roadmap clearly enough for a new contributor to follow them without tribal knowledge.

Completion notes:
- Added focused validation for preflight output-path conflicts that would overwrite the main input.
- Added end-to-end validation for `full_output_timeline` subtitle burn-in across intro/main/outro composition.
- Added explicit developer setup, Windows portable release, and staged roadmap documents for handoff.

Done criteria:
- Key pipeline components have at least basic validation coverage for their remaining high-risk paths.
- There is a practical developer setup/build note for the Windows-first workflow.
- Packaging and release considerations are documented for the current portable bundle.
- The roadmap separates near-term follow-up tasks from later/deferred work.

### M16 Refactor encode orchestration to a streaming transcoding pipeline

Status: In progress

Scope:
- Replace the current whole-clip decode, subtitle burn-in, and timeline composition path with a bounded-memory streaming pipeline.
- Keep the stage split explicit: demux, decode, subtitle/composite, encode, and mux.
- Process intro, main, and outro segments sequentially instead of decoding all segments into memory together.
- Preserve current output behavior, including main-source cadence ownership, subtitle timing modes, and muxed output with synchronized audio when the timeline defines one.
- Replace duration-scaled working-set estimation with queue-depth-scaled budgeting and document explicit frame/packet lifetime rules.

Scope change:
- M16 originally landed with a working streaming video path but regressed the older audible-output expectation by dropping audio after decode/resample.
- M16 now explicitly includes restoring incremental audio encode and mux support, plus clear failures when an audio-bearing timeline cannot be emitted correctly.
- The current M16 slice also includes upgrading the libassmod-backed subtitle adapter so RGBA-only features such as gradient color/alpha tags render through the correct RGBA API path without leaking libassmod-specific behavior into unrelated pipeline code.
- Scope update: the adapter now uses libassmod's automatic render-result API so gradient-capable frames use `ASS_ImageRGBA` while normal frames, including plain BorderStyle=4 boxes, can follow the upstream legacy `ASS_Image` path.
- Scope update: output video time-base selection now favors the exact inverse main-source frame rate over coarse container stream time bases so CFR validation does not reject normal 24000/1001 material.
- Scope update: the active transcode path is being tightened around FFmpeg 7.1 core-library APIs only, with `libavfilter` removed from the required dependency surface and the host-side streaming loop simplified where queueing was only buffering packets between synchronous stages.

Current slice status:
- Completed: libassmod RGBA subtitle rendering migration for gradient-capable scripts and shared premultiplied-RGBA subtitle composition.
- Completed: output video time-base selection now keeps the finer of the main stream timestamp base and inverse nominal frame step so streaming encode preserves decoded timestamp precision without using nominal fps as a per-frame gate.
- Completed: monotonic decoded-timestamp-driven main-segment video timing in the streaming path, replacing the exact-step cadence guard that rejected valid MP4 timestamp patterns.
- Completed: FFmpeg 7.1 core-library dependency gating plus removal of `libavfilter` from the active dependency surface.
- Completed: pinned FFmpeg 7.1.2 source-build workflow plus explicit prefix validation so CI no longer picks up MSYS2's newer FFmpeg package line.
- Completed: FFmpeg-only GitHub Actions dependency cache keyed to the pinned 7.1 recipe so later workflow runs can skip rebuilding FFmpeg without caching the app build tree.
- Completed: simplified the host-side streaming loop so redundant packet and mux staging queues were removed while bounded audio backpressure queues remained in place ahead of the later explicit 70-frame video handoff queue.
- Completed: fine-grained streaming encode progress for the desktop app, carried from the frame-driven transcoder back through the core observer and Qt worker/controller layers without changing the thread model.
- Completed: throughput and scheduling controls for the active encode path, using backend-managed encoder auto-threading, one explicit 70-frame bounded video queue with backpressure, a safe Windows process-priority selector in the GUI, and preview/log/report visibility for the resolved runtime behavior.
- Completed: explicit FFmpeg decoder/encoder thread selection, user-selectable Auto / Conservative / Aggressive CPU usage modes, bounded parallel video normalization ahead of ordered encode, and stage-level runtime timing visibility for CPU-bound software transcodes.
- Validation note: local build/test execution for this slice remains blocked by the missing C++ toolchain on the current machine, so the implementation still needs CI or a toolchain-equipped workstation to satisfy the milestone validation step fully.
- Deferred: host-side `\img` resource registration remains outside this slice, and `\img` scripts now fail explicitly until that registration path exists.

Likely files/modules:
- `src/core/include/utsure/core/job/`
- `src/core/include/utsure/core/media/`
- `src/core/src/job/`
- `src/core/src/media/`
- `src/core/src/subtitles/`
- `tests/core/`
- `docs/architecture/`

Risks:
- Breaking cadence preservation while moving timestamp ownership from full-timeline composition to streaming state.
- Regressing subtitle timing when switching from whole-clip burn-in to per-frame render/composite at encode time.
- Leaving frame ownership ambiguous between decode, composite, and encode stages.
- Accidentally preserving old full-buffer behavior behind the new API surface and keeping the memory pressure problem hidden.
- Regressing A/V sync while rebasing decoded audio blocks onto the output timeline and interleaving audio/video packets in one muxer.

Validation:
- Build and run the focused core encode/preflight tests that exercise main-only, intro/main/outro, and subtitle cases.
- Verify that memory-heavy 1080p jobs are no longer rejected by duration-scaled decoded-memory estimates.
- Verify that audio-bearing inputs produce muxed outputs with an expected audio stream and coherent durations.
- Verify one 24000/1001 sample whose input stream time base is forced to `1/1000`, and confirm the timeline keeps `1/1000` for streamed timestamp precision while still reporting `24000/1001` as the output frame rate.
- Verify that encode-job progress reaches a final completed update and carries throttled fine-grained encode metrics during the streaming encode stage without flooding the observer path.
- Verify that the active streamer reports backend-managed encoder threading, a 70-frame video queue, and the selected priority in preview/log/report surfaces without reintroducing whole-clip buffering or unbounded producer runahead.
- Document the new stage flow, queue limits, where decoded/composited frame memory is released, and where audio frames/packets are released.
- Verify the subtitle adapter against one normal ASS sample plus one RGBA-only subtitle sample that depends on libassmod gradient rendering, and include `\img` coverage if the host-side image registration path is wired in this slice.

Done criteria:
- Encode orchestration no longer scales decoded-memory usage with full clip duration.
- Queue ownership, queue limits, and frame lifetime rules are explicit in code and docs.
- Subtitle burn-in happens per frame during streaming encode, not by cloning whole decoded clips.
- Intro and outro segments are processed sequentially through the same streaming stages.
- Audio-bearing timelines emit synchronized audio instead of silently dropping it.
- Unsupported audio-output cases fail clearly instead of silently producing video-only output.
- The old full-clip buffering path is removed or isolated away from the active encode path.


### M17 Improve desktop GUI quality and usability

Status: Completed

Scope:
  * Improve the Qt 6 Widgets desktop shell so the main encode workflow feels cleaner, more understandable, and more efficient to use.
  * Keep encode policy, subtitle rules, and pipeline orchestration in `encoder-core` rather than moving them into the GUI layer.
  * Focus this milestone on visual polish, clearer control grouping, safer defaults, and more useful workflow feedback instead of adding unrelated encode features.
  * Reshape the window around a queue table, selected-job editor, selected-job summary, session log, and preview/task-log side panel modeled after the provided HTML reference.
  * Add obvious placeholder controls and notes for thumbnail pre-roll title/image behavior until the dedicated subtitle-file integration milestone exists.

Current slice status:
  * Completed: verified the shipped SVG toolbar/timeline assets are well-formed UTF-8 XML with no BOM, UTF-16 encoding, NUL bytes, or stray binary junk.
  * Completed: restored action-icon loading to Qt's resource-path icon pipeline with SVG renderer fallback after the post-`882e2d24c6e665f2f742a8045f2e3874df251a2e` raw-byte loader regression.
  * Completed: narrowed the icon loader so runtime fallback now reads the qrc SVG bytes directly before rasterizing, instead of depending only on filename-based SVG handling.
  * Completed: normalized queue-table display text so file, type, status, EFPS, speed, and output cells render explicit values instead of leaking empty strings from partially populated jobs.
  * Completed: kept the Preview tab reserved for video preview only, with the surface forced back offline when no queue row is selected.
  * Completed: fixed the remaining text-button regression by giving `app_resources.qrc` a deterministic AUTORCC resource name and explicitly initializing `app_resources` at startup so `:/icons/*.svg` resolves before toolbar/button setup.
  * Completed: hardened the Windows portable bundle to carry and validate Qt's SVG icon engine plugin explicitly so deployed toolbar icons do not regress to text fallback.
  * Completed: replaced the queue table's native blue selection paint with an explicit muted selection palette so selected rows stay readable without bright blue artifacting.
  * Completed: reduced desktop-shell height pressure by lowering the default/minimum window height, shrinking the preview surface minimum, and relaxing the initial splitter allocations.
  * Completed: fixed the second-source queue crash by blocking queue-table rebuild signals, avoiding row selection against stale pre-refresh row counts, and removing the redundant post-add full refresh that re-entered the editor/selection path.
  * Completed: removed the extra trim-note text from the Preview tab and replaced the placeholder label stack with a dedicated preview surface widget.
  * Completed: added an opt-in preview renderer worker/controller that decodes only the main-source video path on demand, keeps Preview fully idle while disabled, and renders the current playhead frame without coupling to the encode pipeline.
  * Completed: shared subtitle preview composition with the existing libassmod-backed burn-in path by adding a one-frame subtitle composition helper in core and reusing the same subtitle renderer/session plus RGBA bitmap compositor for Preview overlays.
  * Completed: replaced the old per-frame reopen/seek preview path with a bounded cached frame-window decoder so Preview can reuse nearby decoded frames instead of reopening the source for every visual step.
  * Completed: changed preview playback to advance from delivered frame timestamps and frame durations, instead of wall-clock drift, so delayed decode responses no longer make the picture stall and then jump backward.
  * Completed: added preview-resolution video normalization so Preview can cache a longer frame window without holding full-resolution RGBA frames for every buffered playback step.
  * Completed: added a persistent preview decode session in core so sequential playback can decode the next preview window from the already-open source instead of reopening and reseeking every few seconds.
  * Completed: fixed the persistent preview decode session so normal sequential window refills no longer send the decoder into drain/EOF mode before the input stream actually reaches EOF, and added focused core regression coverage for seek-plus-sequential preview windows across the first 96-frame cache boundary.
  * Completed: fixed the remaining preview playback freeze at the first 96-frame boundary inside the app-side request/cache/playback handoff by correcting the cache-end boundary semantics and adding targeted logging around request state, cache coverage, refill selection, and frame delivery.
  * Completed: smoothed preview playback across repeated 96-frame window boundaries by starting one-window-ahead background video prefetch during playback, appending prefetched frames into the existing cache before the current buffered range is exhausted, and ignoring stale prefetch results after seeks or cache resets.
  * Completed: restored opt-in Preview audio for the selected job's main source through a separate Qt-audio-backed preview path that reuses encoder-core FFmpeg decode/resample helpers, follows seek/pause/preview-off/selection resets, and keeps the existing subtitle-rendered video preview flow intact.
  * Completed: tightened preview-audio timing so the audio device remains the effective master clock by subtracting queued `QAudioSink` buffer latency from Qt's processed-output time and letting preview video follow that corrected audio clock directly during playback.
  * Completed: hardened preview-audio lifecycle resets so each preview run recreates a fresh `QAudioSink` pull path, discards any queued sink buffers with `reset()`, and refuses to reuse stale stopped-state clocks between pause/seek/selection changes.
  * Completed: removed the standalone branding/header row and always-on-top toggle, then reshaped the top bar into left controls, a centered brand mark, and right-side queue controls while rebalancing the queue/editor/preview spacing so the preview surface gets a larger default footprint closer to the Konayuki-inspired reference.
  * Completed: removed the output-strip helper note beneath `Same as input` so the queue/output stack gives a little more height back to the editor and preview area.
  * Completed: restyled the Qt shell toward the `shin.html` dark-mode reference while keeping the current widget structure, shifting the chrome, fields, tabs, preview, and icons to a black / gold / violet palette.
  * Completed: refined that dark-mode pass by restoring a gold native top bar, moving the preview controls back to a hover-only overlay inside the preview surface so they do not resize the video, unifying the preview/queue stop button treatment, darkening the timeline track, and adding explicit combo-box and spin-box arrow affordances.
  * Completed: moved the preview timer badge out of the video overlay and into the Preview/Task Log header corner, with the badge shown only while the Preview tab is active.
  * Deferred: remaining FFMS2 preview-backend follow-up and CI validation no longer block M17 completion.

Likely files/modules:
  * `src/app/`
  * `src/app/widgets/`
  * `src/app/viewmodels/`
  * `tests/app/`

Risks:
  * Letting presentation-layer cleanup turn into hidden encode-policy decisions in the GUI.
  * Adding visual complexity that makes the existing workflow less predictable instead of more useful.
  * Reworking layouts in ways that regress the Windows-first portable app flow.

Validation:
  * Launch the desktop app and verify that the supported encode flow remains understandable from asset selection through start, progress, and completion.
  * Verify that the revised window layout still works at practical desktop sizes without hiding required controls.
  * Verify that the GUI continues to delegate job construction and execution to the existing core boundaries.

Done criteria:
  * The desktop shell looks materially cleaner and more coherent than the first usable GUI.
  * The current workflow is easier to understand and use without expanding the core feature surface unnecessarily.
  * GUI polish remains separated from encode-core policy and pipeline logic.

### M18 Add automatic output naming

Status: Completed

Scope:
  * Add automatic output naming so the app can generate a predictable default filename from the current job context.
  * Use a structured naming pattern based on:
    * user-changeable text
    * source folder name
    * next available numeric suffix based on existing output filenames
    * selected video codec tag
    * selected audio codec tag
    * output container extension
  * Default the numeric suffix to `1` when no existing matching filenames are present.
  * Preserve manual output-path editing so automatic naming remains a default behavior rather than a forced one.

Current slice status:
  * Completed: added a dedicated core output-naming helper that builds `[custom text] [source folder] - [number] [video codec] [audio codec].[ext]` names, renders the numeric suffix as two digits such as `01` and `03`, normalizes tags/extensions, and scans the target directory for the next available matching number.
  * Completed: wired the desktop app to keep the generated output path in the front output strip while moving the custom-text editor into the Encode settings tab, and preserve manual output-path edits until the user explicitly restores automatic naming with the new `Auto` action.
  * Completed: added focused core tests for default naming, exact-pattern numbering, source-copy codec tags, silent-source `NoAudio` tagging, and extension normalization.
  * Completed: added the new output-naming test target to the Windows MSYS2 CI build script so CTest does not reference an executable that the scripted target list failed to build.
  * Validation note: local C++ build/test execution was intentionally not run because this repository's current policy keeps compile/test validation in GitHub Actions; the local validation step for this slice was limited to patch review and `git diff --check`.

Naming shape:
  * `[custom text] [folder name] - [next available number] [video codec] [audio codec].[ext]`
  * Example: `[Testing] Za Folder - 03 [x265] [AAC].mp4`

Likely files/modules:
  * `src/core/include/utsure/core/job/`
  * `src/core/src/job/`
  * `src/core/src/io/`
  * `src/app/`
  * `tests/core/`
  * `tests/app/`

Risks:
  * Producing filenames that are inconsistent when users partially edit the custom text.
  * Misdetecting the next available number when older outputs use slightly different naming variants.
  * Mixing display-oriented naming rules into unrelated encode-policy code.

Validation:
  * Verify that the default output name includes the custom text, folder name, numeric suffix, codec tags, and container extension in the expected order.
  * Verify that the rendered numeric suffix is zero-padded to two digits, such as `01` and `03`.
  * Verify that numbering starts at `1` when no matching outputs exist.
  * Verify that numbering increments to the next available value when matching filenames already exist.
  * Verify that codec and extension tags reflect the actual selected encode/output settings.
  * Verify that manual output naming still cleanly overrides the generated default.

Done criteria:
  * The app generates a predictable default output filename using the defined naming pattern.
  * Existing matching filenames are checked to choose the next available number.
  * Numbering defaults to `1` when no prior matching outputs are found.
  * Manual output naming remains supported without fighting the automatic default.

### M19 Add automatic subtitle selection with explicit priority rules

Status: Completed

Scope:
  * Add automatic subtitle discovery and selection for the current source workflow.
  * Define explicit priority rules when multiple candidate subtitle files exist beside the source media.
  * Prefer subtitle files whose names include `.fx` before `.ass` when both otherwise match the same source, while keeping the broader selection rules understandable and testable.

Likely files/modules:
  * `src/core/include/utsure/core/subtitles/`
  * `src/core/src/subtitles/`
  * `src/core/src/job/`
  * `src/app/`
  * `tests/core/`

Risks:
  * Choosing subtitle candidates with matching rules that are too loose and accidentally bind the wrong file.
  * Hiding file-pick behavior so users cannot understand why one subtitle was chosen over another.
  * Baking filename-specific heuristics too deeply into unrelated subtitle-rendering code.

Validation:
  * Verify subtitle auto-selection for one source with no matching subtitle, one matching `.ass` subtitle, and multiple matching subtitle candidates.
  * Verify that a candidate containing `.fx` before `.ass` is preferred over an otherwise matching plain `.ass` candidate.
  * Verify that manual subtitle selection can still override the automatic result.
  * Local validation for this slice is limited to patch-level checks because compile/test validation is reserved for GitHub Actions in this repository.

Done criteria:
  * The app can auto-select a subtitle file when a clear matching candidate exists.
  * Priority rules are explicit enough to test and explain.
  * `.fx`-qualified ASS subtitles win over lower-priority ASS candidates when both match the same source.
  * Implemented with a dedicated core selector, UI auto/manual override wiring, focused subtitle-selection tests, and CI target coverage for the new test executable.

### M20 Add FontCollector-based subtitle font recovery

Status: Completed

Scope:
  * Add a font-recovery path using `FontCollector` to improve subtitle font correctness when the normal Windows/system-font path fails in real-world encode runs.
  * Use `FontCollector` against ASS subtitle inputs to recover the fonts actually required by the subtitle script instead of depending only on local font resolution.
  * Treat this as a subtitle-font reliability layer, not as a replacement for the existing subtitle renderer abstraction.
  * Support feeding recovered fonts into the subtitle-rendering/burn-in path, and where the output/container flow allows it, support mux-oriented font attachment behavior as a separate integration step.

Likely files/modules:
  * `src/core/include/utsure/core/subtitles/`
  * `src/core/src/subtitles/`
  * `src/core/src/process/`
  * `src/core/src/job/`
  * `src/app/`
  * `tests/core/`
  * `tests/app/`

Risks:
  * Adding an external-tool dependency in a way that is brittle on Windows packaging or portable-app setups.
  * Mixing font-discovery fallback policy into unrelated subtitle rendering or encode orchestration code.
  * Relying on tool-specific behavior that differs between plain ASS font recovery and MKV mux-oriented flows.

Validation:
  * Verify that ASS subtitle jobs can trigger a `FontCollector`-based recovery step when enabled.
  * Verify that subtitle rendering can use recovered fonts when the normal system-font path would otherwise produce incorrect styling.
  * Verify that jobs still behave predictably when the recovery step finds no additional fonts or when the tool is unavailable.
  * Verify that the integration remains bounded and explicit, with clear logs/reporting about whether recovered fonts were used.
  * Local validation for this slice is limited to patch-level checks because compile/test validation is reserved for GitHub Actions in this repository.

Done criteria:
  * The app can use `FontCollector` as an explicit ASS subtitle font recovery path.
  * Recovered fonts can be made available to the subtitle pipeline so bad-font cases are reduced in practical Windows encode runs.
  * The integration preserves the existing `encoder-core` vs desktop-shell separation and does not bury tool-specific policy across unrelated modules.
  * Implemented with a dedicated subtitle session-preparation helper, a small core external-tool runner, explicit encode-path logs for recovered/no-font/tool-unavailable cases, and focused stub-driven core tests plus CI target coverage.

### M21 Add global parallel batch encoding with bounded job counts and pre-reserved output naming

Status: Completed

Scope:
  * Add parallel batch encoding as a global run-level feature rather than a per-queue setting.
  * Keep parallel encoding turned off by default so the existing single-job behavior remains the normal startup path.
  * Detect total usable system threads and allow only parallel job counts that divide that total exactly.
  * Keep parallel controls out of the per-queue `Main | Encode | Special | Logs` area and place them in the top execution toolbar near process priority and start/stop controls.
  * Use a compact global `Parallel` control with hover summary behavior and a click-open settings window so the main layout and preview space stay unchanged.
  * Pre-reserve automatic output names for the full batch before execution begins so parallel workers cannot race and choose the same number.

UI behavior:
  * Add a global `Parallel` control near the priority selector.
  * Parallel encoding is off by default on startup.
  * Hovering `Parallel` shows a short summary of current parallel state.
  * Clicking `Parallel` opens a small settings window for configuring the feature.
  * Do not place parallel controls inside per-queue tabs.

Scheduling rules:
  * Let `T` be the detected total usable thread count.
  * A parallel job count `N` is valid only when `T % N == 0`.
  * Per-job thread count is `T / N`.
  * When parallel encoding is off, retain the current single-job execution behavior.
  * Pre-reserve auto-generated output names for the checked batch before starting any worker so parallel jobs cannot race on the same numeric suffix.

Current slice status:
  * Completed: added a dedicated core `BatchParallelism` helper that detects usable threads, exposes only exact-divisor job counts, applies the tiered per-job buffer policy, and can inject planned thread/buffer overrides into encode jobs when global parallel mode is enabled.
  * Completed: extended output naming with batch reservation so the checked run can pre-allocate unique auto-name sequence numbers before any worker starts, keeping numbered outputs collision-safe even when multiple workers launch together.
  * Completed: rewired the desktop app queue runner from one active controller into global planned batch dispatch with multiple runner slots, stop-all cancellation, per-slot progress routing, and duplicate output-path rejection inside the batch plan so one failed job does not stop unrelated jobs.
  * Completed: added a top-toolbar `Parallel` control beside priority, with default-off behavior, hover summary tooltip, and a compact modal dialog for enabling/disabling the feature and choosing one of the valid job counts.
  * Completed: added focused core tests for divisor/job-count selection, thread allocation, buffer tiers, execution-setting injection, and batch output-name reservation, plus CMake/CI target wiring for the new parallel-planning test executable.

Validation:
  * Verify that parallel mode stays off on startup and the existing single-job path remains the default until the user explicitly enables parallel batch encoding.
  * Verify that the toolbar `Parallel` button opens the dialog, reports `On/Off`, `Jobs`, `Threads/job`, and `Buffer/job` through its tooltip summary, and leaves the preview/editor layout unchanged.
  * Verify that only exact divisors of the detected usable thread count are offered and that the resulting threads/job and buffer/job values follow the documented tiers.
  * Verify that the batch planner reserves auto-managed output paths before worker startup and rejects duplicate final output paths within the run.
  * Local validation for this slice is limited to patch-level checks because compile/test validation is reserved for GitHub Actions in this repository.

### M22 Improve FFMS2 preview responsiveness and latency visibility

Status: Completed

Scope:
  * Investigate the FFMS2-backed video preview path and add lightweight timing instrumentation so preview latency costs are visible.
  * Prioritize low-latency interactive seek/scrub requests over large cache-window refills while keeping playback/prefetch behavior intact.
  * Reuse preview setup more effectively, especially around prefetch, without violating FFMS2 per-source thread-safety rules.
  * Keep subtitle-enabled preview correctness, existing error handling, and the current preview UI layout intact.

Current slice status:
  * Completed: instrumented the preview controller, worker, and FFMS2 backend so preview logs now report queue wait, session-creation timing, index load/build reuse, video-source setup, frame-timing-table construction, decode-window cost, subtitle composition, final image-copy cost, and total request latency.
  * Completed: split preview refill behavior so interactive scrubs decode a single frame by default, while playback keeps the existing larger sequential window behavior for smoother forward motion and prefetch.
  * Completed: hardened newest-request-wins behavior by tagging each dispatched preview request with a controller-side generation and letting the worker skip superseded work before subtitle composition and QImage conversion when newer scrub requests arrive.
  * Completed: replaced per-prefetch session recreation with a reusable secondary preview session for the active source so background playback prefetch can reuse FFMS2 setup without touching the same source context concurrently.
  * Completed: reduced unnecessary frame copying by avoiding a full decoded-frame copy on subtitle-free preview requests, and added focused core regression coverage for one-frame interactive seek plus reusable sequential preview-session playback.
  * Validation note: local runtime measurements and local C++ build/test execution were intentionally not run because this repository keeps compile/test validation in GitHub Actions; the local validation step for this slice was limited to code-path inspection, targeted regression-test updates, and `git diff --check`.

### M23 Investigate encode throughput and add a subtitle-free fast path

Status: Completed

Scope:
  * Surface end-of-encode timing breakdowns so total elapsed time, average output FPS, and decode/process/subtitle/encode stage costs are visible in logs and reports.
  * Preserve the existing libassmod RGBA subtitle path for subtitle-enabled jobs.
  * Add a subtitle-free fast path that keeps frames in decoder-native `AVFrame` form until the encoder-preparation step, instead of forcing a normalize-to-RGBA and convert-back-to-YUV round trip.
  * Reduce avoidable per-frame allocations and copies by reusing swscale contexts, encoder input frames, and other working surfaces where practical.
  * Keep intro/main/outro sequencing, timestamps, CFR behavior, mux behavior, and current x264/x265 preset+CRF defaults unchanged unless diagnostics prove encode settings are the dominant bottleneck.

Current slice status:
  * Completed: traced the streaming decode -> process -> subtitle -> encode path and confirmed that subtitle-free jobs were still paying for a native-frame clone, RGBA normalization into owned bytes, and a second conversion into encoder input.
  * Completed: introduced an internal streaming frame representation so subtitle-disabled segments can stay in native `AVFrame` form until encoder handoff, while subtitle-enabled segments still materialize RGBA frames for libassmod composition.
  * Completed: removed one extra subtitle-path copy by scaling directly into owned RGBA plane storage instead of allocating a temporary RGBA `AVFrame` and then copying it row by row.
  * Completed: reused encoder input `AVFrame` storage and kept swscale contexts cached inside the output session so converted frames no longer allocate a fresh encoder surface every frame.
  * Completed: added a direct native-frame handoff when the decoder already delivers the encoder pixel format, so subtitle-free jobs can skip both RGBA normalization and the final conversion step entirely.
  * Completed: extended runtime logs and encode-job reports with total stage costs, percentages of wall-clock time, average output FPS, and effective decoder/encoder/worker/queue settings.
  * Completed: updated focused core tests so subtitle-free jobs assert zero subtitle-compose time while subtitle-enabled jobs assert non-zero subtitle-compose time and observe the expected fast-path / RGBA-path runtime logs.
  * Validation note: local C++ build/test execution and local before/after runtime measurements were intentionally not run because this repository reserves compile/test validation for GitHub Actions; the local validation step for this slice was limited to targeted test updates, code-path inspection, and `git diff --check`.

Validation:
  * Compare timing logs for one subtitle-free source and one ASS subtitle burn-in source before and after the patch.
  * Verify that subtitle-disabled jobs no longer report meaningful subtitle-stage cost and avoid the RGBA-only processing path.
  * Verify that subtitle-enabled jobs still preserve burn-in output correctness.
  * Verify that intro/main/outro sequencing, audio mux behavior, output timestamps, and CFR cadence remain unchanged.
  * Local validation for this slice remains limited to patch-level checks such as targeted test updates and `git diff --check`, because compile/test execution is reserved for GitHub Actions in this repository.

### M24 Investigate subtitle-enabled encode throughput

Status: In progress

Scope:
  * Focus on the real comparison workload: subtitle-enabled streaming encodes that keep libassmod burn-in active with the existing codec/CRF/preset defaults.
  * Reduce subtitle composition cost by avoiding per-bitmap subtitle copies where the renderer can blend directly into the RGBA frame.
  * Reduce pipeline serialization by moving subtitle render/composition work off the ordered encode lane and into the bounded video-worker stage while keeping output ordering unchanged.
  * Preserve subtitle appearance, frame timing, intro/main/outro sequencing, audio mux behavior, and existing end-of-encode timing breakdown logs.

Current slice status:
  * Completed: traced the remaining subtitle-enabled bottleneck to two app-side costs that stayed on the ordered encode thread: libassmod RGBA tile copying into `SubtitleBitmap.bytes` and serial subtitle render/blend immediately before encoder handoff.
  * Completed: extended the subtitle-session contract with a direct frame-composition hook so the default path still supports `render()` while renderer-specific fast paths can compose without materializing copied bitmap vectors.
  * Completed: taught the libassmod adapter to blend premultiplied RGBA subtitle tiles directly into the target frame, removing the extra per-bitmap heap allocation/copy from the hot subtitle-enabled burn-in path.
  * Completed: moved subtitle render/composition into worker-local subtitle sessions inside the existing bounded video processor so subtitle-enabled jobs no longer serialize render/blend on the main ordered encode handoff.
  * Completed: kept `video_process` and `subtitle_compose` timing buckets separate after the worker move so logs and reports still show whether normalization or subtitle render/blend dominates a real subtitle-enabled encode.
  * Completed: updated focused subtitle burn-in regression checks so runtime logs confirm the worker-local subtitle-session path is active.
  * Completed: aligned the clipped direct-RGBA compositor regression with the same premultiplied source-over math used by the copied-bitmap path, so CI keeps one contract for subtitle blend behavior while the newer libassmod pin is in use.
  * Completed: added explicit subtitle isolation/runtime-debug controls so CI can compare direct bitmap bytes vs copied bitmap bytes and worker-local sessions vs serialized subtitle composition without code edits; the safe default now stays on copied bitmap transfer plus serialized subtitle composition until the optimized modes are revalidated.
  * Completed: hardened the optimized subtitle path so invalid bitmap/session/frame state fails loudly with actionable diagnostics instead of risking silent late-session memory corruption.
  * Completed: extended subtitle-enabled validation with a longer stress encode, isolation-mode test coverage, compositor hardening checks, and a dedicated AddressSanitizer-oriented CI job to surface crash-prone combinations automatically.
  * Completed: wired the user-provided desktop branding assets so the toolbar brand mark now uses `logo.svg` and the Qt application/window icon now uses `icon.svg`, without changing encode behavior.
  * Completed: added a narrow Windows shell-icon follow-up that generates a multi-size `.ico` from the same `icon.svg` during the app build and embeds it into `utsure.exe`, so Explorer and taskbar surfaces can use the branded executable icon instead of the generic default.
  * Completed: fixed the follow-up Qt desktop-shell regression from the branding patch by updating the busy Start-button refresh path to the renamed generic widget-style helper, restoring MSYS2 CI app-target compilation.
  * Completed: added a narrow core-owned multi-audio slice that enumerates audio streams, captures language/title/disposition metadata, prefers explicitly Japanese streams over defaults, falls back deterministically by stream index, and threads that selected stream through inspection, decode, and main encode-path usage without adding a manual picker.
  * Completed: fixed the Windows subtitle AddressSanitizer CI setup by moving that dedicated job to MSYS2 `CLANG64`, parameterizing the CI scripts around the active MSYS2 prefix, and adding an early configure-time guard so unsupported MinGW GCC ASan requests fail with a clear message instead of a late `-lasan` link error.
  * Completed: promoted `FontCollector` from optional ASS-font fallback to the primary subtitle font-preparation path across preview, preflight, legacy burn-in, and streaming encode; missing or failed `FontCollector` now blocks ASS subtitle rendering with an actionable setup hint instead of silently continuing through the normal provider.
  * Completed: added app-local `FontCollector` discovery beside `utsure.exe` and under `tools/fontcollector`, while preserving explicit `UTSURE_FONTCOLLECTOR_PATH` and PATH-based discovery.
  * Completed: wired the Windows portable release job to freeze the pinned `FontCollector` package into a standalone `fontcollector.exe`, package it under `tools/fontcollector`, and smoke-test that executable from the extracted zip before uploading the artifact.
  * Completed: fixed the follow-up `CLANG64` FFmpeg configure failure in that subtitle AddressSanitizer job by forwarding the explicit clang/LLVM tool env (`CC`, `CXX`, `AR`, `NM`, `RANLIB`, `STRIP`, `WINDRES`) into `ffmpeg/configure`, so it stops falling back to the default `gcc` probe on Windows.
  * Completed: removed the separate subtitle-asan GitHub Actions job to keep CI simpler while leaving `UTSURE_ENABLE_ADDRESS_SANITIZER` and the subtitle compositor/burn-in test targets available for future manual or scheduled sanitizer runs.
  * Completed: added a narrow desktop-shell drag-and-drop source-import follow-up that keeps intake centralized in `MainWindow`, expands dropped folders one level only through a non-UI helper, filters to supported video extensions, and shows one whole-window overlay instead of per-panel drop targets.
  * Completed: fixed the follow-up Windows MSYS2 CI regression from that drag-and-drop slice by adding the new `utsure_core_source_import_paths_tests` target to the shared `windows-msys2-build.sh` target list before `ctest`, so the registered test executable is present when the April 5, 2026 workflow runs its smoke/test step.
  * Completed: polished the drag-and-drop overlay presentation after user review by widening the import card, switching to a stronger icon-plus-copy layout, and tightening the typography/backdrop styling without changing the underlying drag/drop intake path.
  * Completed: tuned the desktop-shell Qt scrollbar styling so the thumb/handle now uses the existing gold accent instead of the black fallback, while keeping the track and surrounding shell styling unchanged.
  * Completed: relaxed intro/outro inspection-time frame-rate matching, normalized mismatched intro/outro decoded video cadence onto the main segment's authoritative output cadence in both timeline composition and streaming encode paths, kept resolution/SAR/audio-layout compatibility strict, and updated focused timeline/preflight coverage for a `30 fps` intro against a `24000/1001` main source.
  * Completed: fixed the follow-up Windows CI regression from that cadence patch by restoring the missing `format_rational()` helper in `encode_job_preflight_tests.cpp` and cleaning two newly surfaced warning sites in subtitle bitmap composition and preview audio decode helpers without changing runtime behavior.
  * Completed: promoted main-source trim from UI-only state into the core encode/timeline contracts, validated invalid trim ranges during timeline assembly/preflight, clipped the main segment in timeline composition and the streaming encode path, blocked unsafe trimmed audio stream-copy fallback, and added focused trim coverage for main-only, intro/trimmed-main/outro, subtitle burn-in, and invalid-trim preflight cases while leaving existing no-trim behavior unchanged.
  * Completed: updated the trim follow-up validation so trimmed audio correctness is checked by kept duration, boundary timestamps, sample-count/runtime sync, and tolerance against extra post-trim audio instead of exact normalized block counts, and documented that split trim boundaries can legitimately increase audio block counts.
  * Completed: fixed the trimmed streaming follow-up where `av_seek_frame(..., AVSEEK_FLAG_BACKWARD)` could resume main-segment decode with per-frame SAR metadata that disagreed with the inspected main stream, by keeping the normalized inspected main-stream SAR authoritative for output/subtitle setup, relaxing that self-mismatch only for trimmed main-segment runtime decode, and adding a focused trimmed encode regression source that deliberately disagrees between filtered frame SAR and container DAR metadata.
  * Completed: fixed the preview-only trim follow-up by threading trim bounds through the preview frame/audio requests, clipping FFMS2-decoded preview windows in a reusable core helper before frame selection/PCM queueing, hard-resetting preview decode/cache/audio state on trim edits, and adding focused preview trim regression coverage at the media-preview helper layer.
  * Completed: adjusted the desktop preview follow-up so manual seek, frame-step, playback, and stop/reset behavior use the full source duration again instead of clamping to `IN/OUT`, letting users move back before a chosen trim start or past a chosen trim end while keeping the trim markers, jump buttons, and encode/export trim behavior unchanged.
  * Completed: tuned the desktop preview follow-up for lower perceived seek/play latency by enlarging paused interactive cache windows, shrinking synchronous playback refill windows, allowing adjacent manual forward requests to reuse sequential preview decode, and reducing preview-audio preroll/buffer targets so the first visible/audible response lands sooner.
  * Completed: added a timestamp-badge preview jump dialog that opens on double-click or right-click, accepts direct timecode entry plus a separate 0-based frame index field, and reuses the existing selected-job preview navigation path instead of introducing a second preview state machine.
  * Completed: hardened the preview stability follow-up by keeping seek-spam refills on explicit FFMS2 seek/decode instead of paused sequential session advance, deferring preview audio output until the first playback frame is presented while still prebuffering audio, and adding focused preview-session seek-churn coverage.
  * Completed: temporarily removed the FFmpeg `actions/cache` restore/save flow from both Windows GitHub Actions jobs, so CI now rebuilds that pinned dependency every run, and left an explicit in-workflow reminder to consider re-adding the cache on or after May 1, 2026.
  * Completed: wired the existing frame-driven streaming encode percentage into the desktop shell so encoding Status text now shows a live one-decimal percent and the existing rotating toolbar busy ring reuses that same progress value for arc length, with no broader UI redesign.
  * Completed: refined that busy ring follow-up by keeping the existing purple track, switching the progress arc to the app's gold accent, thickening the stroke without changing toolbar button size, and aligning default video CRF/preset values to `22` / `fast` across core and desktop-shell entry points.
  * Completed: hardened the libassmod RGBA subtitle adapter so transient empty bitmaps are skipped as harmless no-op output with diagnostics-only logging in both render and compose paths, while positive-size stride/null-buffer/row-overflow faults remain fatal and covered by focused render+encode regressions.
  * Completed: fixed the Windows CI follow-up from that adapter hardening by adding the new libassmod adapter test executable to the explicit `windows-msys2-build.sh` target list, so CTest no longer registers tests for an unbuilt binary.
  * Completed: relaxed the libassmod adapter policy from strict validation to best-effort render unless unsafe, so empty/no-draw frames and unsupported-effect quirks continue with diagnostics while only positive-size null-buffer and impossible-stride faults remain fatal, with focused render+encode regressions covering the best-effort `\img` behavior.
  * Completed: fixed the follow-up adapter-test compile regression by linking the direct libassmod adapter test target against the pinned subtitle-renderer dependency interface, so it sees the same RGBA-capable libassmod headers as `utsure_encoder_core`.
  * Completed: relaxed the audio-mode policy so an explicit but unsafe `Copy` request now falls back to AAC with preflight warning plus runtime/report diagnostics instead of aborting the encode, while true codec/container/layout safety checks still remain fatal when no safe output path exists.
  * Completed: aligned the normalized-common regression expectations with FFmpeg `av_rescale_q` instead of hand-rolled rounding, added assertion diagnostics that print expected-vs-actual timeline/audio summary details on failure, and made offline timeline audio-block summaries use the same logical block-count rule as the streaming path when tiny silence tails are inserted after normalization.
  * Completed: fixed the streaming normalized intro/outro cadence follow-up so non-main segments no longer clip each emitted output frame to decoded source-frame interval ends; they now use source timing only to decide when visuals advance, while the final frame still clamps to the authoritative segment end, restoring the expected intro/outro durations, starts, and audio counts in the normalized-common encode path.
  * Completed: fixed the follow-up fine-grained streaming progress estimate for normalized intro/outro jobs by deriving per-segment total-frame estimates from planned output duration and authoritative output cadence for normalized non-main segments, while still using the untrimmed main source frame count when available so irregular-VFR main progress remains stable.
  * Completed: investigated the BorderStyle=4 direct-RGBA path without assuming RGBA output drops BS4, added a libassmod-only `ass_render_frame_rgba()` reproducer, logged raw `ASS_ImageRGBA` nodes before utsure validation, logged validation accept/reject decisions, accepted valid large clipped BS4 background tiles, and switched utsure's normal render path to upstream libassmod `ass_render_frame_auto()` behavior instead of carrying a downstream libassmod patch.
  * Completed: traced the real Kanteishi episode 06 failure to an always-active gradient watermark that keeps libassmod in RGBA output mode at the `0:20:04.76` BorderStyle=4 box, restored the CI/default libassmod pin to the Aegisub-tested `88a338192faf50505eb4cedfe7d1320265f1081f`, and moved the fix to utsure's trust boundary by accepting positive-size libassmod image nodes at collection time and defaulting burn-in composition to direct libassmod RGBA tile blending.
  * Completed: hardened the app-side direct RGBA compositor so fully off-frame subtitle tiles are clipped away before pointer/stride checks, and copied-mode RGBA isolation avoids undefined packed-stride arithmetic while keeping libassmod node collection trust-based.
  * Completed: fixed the FontCollector failure diagnostics follow-up by preserving failed tool logs under the OS temp diagnostics area, capturing stdout/stderr when the tool exits before creating its own log, and including a bounded excerpt in the blocking task-log hint so users can inspect exit-code failures after preflight cleanup without racing temporary files.
  * Completed: fixed the desktop queue-start responsiveness issue while keeping FontCollector as the primary ASS font provider: queue preflight now runs on the Qt thread pool instead of the main window thread, worker-side encode logs when FontCollector font preparation begins, and successful FontCollector preparation is cached by subtitle file state plus tool path to avoid duplicate collection during the same app session.
  * Completed: relaxed the streaming main-segment decoded SAR guard so real-world sources whose decoded frame SAR metadata disagrees with inspection can continue; the pipeline still requires the decoded main raster to match and still stamps output frames with the inspected main output SAR before subtitle composition/encoding.
  * Completed: added a narrow runtime-anomaly hardening pass: recoverable audio and intro/outro normalization now reach the job log as warnings, clipped/off-frame subtitle tiles warn once and continue safely, unsafe subtitle buffers still fail, failed/canceled streaming jobs remove any opened partial output deterministically, and the Qt worker converts unexpected core failures into structured job errors.
  * Pending: capture real before/after timing data for the requested subtitle-enabled comparison encode, because this repository does not allow local compile/run validation and the current workspace does not contain a prebuilt binary to execute.
  * Pending: confirm in CI whether worker-local composition can safely become default later; direct libassmod tile blending is now the default by trust-boundary decision while copied mode remains available as an isolation switch.
  * Validation note: local validation for this slice was limited to code-path inspection, focused test updates, and `git diff --check`; actual benchmark numbers, sanitizer findings, and end-to-end sustained encode verification still need CI or another approved prebuilt runtime environment.

### M25 Add thumbnail pre-roll

Status: Implemented; awaiting external validation

Scope:
  * Discover thumbnail pre-roll assets from the selected subtitle folder when the feature is enabled: `thumbnail.*` still image plus a same-stem ASS overlay such as `thumbnail.ass`.
  * Accept exact-size thumbnail images and thumbnail images whose aspect ratio matches the final output within encoder-safe resize rounding tolerance and can be normalized to the final output dimensions.
  * Parse the same-stem ASS overlay for the `utsure_data` actor/name event and expose that event text, including ASS override tags, as editable per-job data.
  * Render the editable title overlay through the existing libassmod subtitle renderer onto the final-size thumbnail frame without modifying the original ASS overlay.
  * Insert the rendered thumbnail still as exactly the first two output video frames, before intro/main/outro content, preserving main-source output cadence and existing codec quality defaults.

Current slice status:
  * Completed: added core thumbnail asset resolution for exact-size or resize-tolerant normalizable `thumbnail.*` images, matching same-stem ASS overlays, and `utsure_data` ASS text extraction/replacement while preserving override tags.
  * Completed: wired encode-job settings and preflight validation so thumbnail assets are checked before encode, source-audio copy falls back when pre-roll adds a generated segment, and encode reports preserve thumbnail state.
  * Completed: added streaming pre-roll preparation that decodes and normalizes the thumbnail still to final output dimensions, renders the editable same-stem ASS overlay through libassmod using a temporary edited ASS copy, and emits exactly two video frames before any intro/main/outro segment.
  * Completed: replaced the Special-tab placeholder with thin Qt controls for enabling thumbnail pre-roll, auto-selecting same-folder assets, manually selecting an image, and editing/resetting the `utsure_data` title text without saving back to the source overlay file.
  * Completed: added focused CI tests for ASS parsing/replacement, asset resolution including exact 320x180, 320x180 -> 160x90, 1920x1080 -> 960x540, and encoder-safe rounded 1920x1080 -> 854x480 resize normalization, preflight thumbnail validation, and encode-job output frame-count behavior.

Validation:
  * Added focused core tests for asset discovery, resize-tolerant thumbnail normalization including the 1920x1080 -> 960x540 and 1920x1080 -> 854x480 user cases, 4:3 mismatch rejection, `utsure_data` ASS text parsing/replacement, preflight validation, and pre-roll output frame-count behavior.
  * Local compile/test execution remains reserved for GitHub Actions; local validation for this slice was limited to focused code inspection, stale-symbol searches, and `git diff --check`.

### M27 JSON settings and reliable output naming

Status: Implemented; awaiting GitHub Actions revalidation after CI follow-up fixes

Scope:
  * Add a small versioned JSON settings file in the Qt app using the platform app-config location, with defaults for missing config and safe fallback for invalid JSON.
  * Remember small encode choices such as codec, preset, and CRF; do not remember source, subtitle, intro/outro, temporary paths, toolchain paths, or last-used output directory.
  * Replace hardcoded output base-name assembly with reusable token-based naming for selected text, source folder name, sequence number, codec, and resolution.
  * Persist sequence counters and reserve numbers from the max of stored counters and matching files in the target output folder, so deleted old outputs do not reset numbering.
  * Add a minimal settings dialog for naming token order, enable/disable controls, and reset-to-default behavior.

Out of scope:
  * Last-used output directory persistence is intentionally not implemented because the app already auto-derives the output directory; existing automatic directory behavior and manual output directory selection must remain unchanged.

Completed:
  * Added Qt-owned versioned JSON settings at the platform app-config location with default creation, invalid-JSON fallback, and invalid-file preservation.
  * Persisted and restored last-used codec, preset, CRF, and small audio encode choices without storing source paths, subtitle paths, toolchain paths, temporary paths, or last-used output directory.
  * Moved automatic base-name generation to reusable core token naming for selected text, source folder name, sequence number, codec, and resolution, with Windows filename sanitization.
  * Added persisted sequence counters that reserve from the max of stored counters and matching existing files, so deleted old outputs do not reset numbering and batch reservations do not reuse a counter value.
  * Added a small settings dialog for output naming token order, enable/disable, and reset-to-default behavior while keeping existing automatic output-directory behavior and manual output path selection.
  * Added focused core/app tests for settings JSON behavior, token naming, filename sanitization, stored counters, existing-file collision avoidance, and absence of last-output-directory persistence.
  * Fixed CI follow-ups by building the new app settings test target in the Windows workflow script, avoiding Windows-invalid test fixture directories, rejecting out-of-range numeric settings back to defaults, and aligning the trimmed subtitle burn-in assertion with output-PTS subtitle scheduling.

### M28 Toshi mode and duplicate encode entries

Status: Implemented; awaiting GitHub Actions validation

Scope:
  * Add opt-in personal Toshi mode in the existing JSON settings and Settings dialog.
  * When Toshi mode is enabled, use the selectedText naming value to re-detect matching `.ass` subtitles through reusable core subtitle auto-selection helpers while keeping normal subtitle detection unchanged when disabled.
  * Keep the previous/current auto-detected subtitle when no Toshi-mode match is found, and never clear manual subtitle selection unexpectedly.
  * Add a queue/job right-click Duplicate action so one source video can be encoded more than once with different per-entry settings.
  * Ensure duplicate entries copy the current choices but regenerate automatic output naming through the existing M27 naming/sequence logic so they do not collide with the original output path.

Completed:
  * Added `toshiMode.enabled` to the existing versioned JSON settings, defaulting off, with round-trip coverage in the app settings tests.
  * Added an opt-in Toshi mode checkbox to the existing Settings dialog without adding output-directory memory or a second settings system.
  * Added reusable core selectedText subtitle lookup that searches beside the source like the existing subtitle auto-selector, prefers `.ass`, supports current-subtitle-stem plus selectedText variants, tolerates one/two-space and invalid-character normalization, preserves `.fx` priority, and treats no-match as a no-op.
  * Wired Toshi mode so selectedText changes can replace an auto subtitle only when a matching `.ass` is found; no match keeps the previous/current detected subtitle, and manual subtitle selections remain untouched.
  * Added a right-click queue Duplicate action so one source video can be encoded more than once with copied per-entry settings that remain independently editable.
  * Duplicate entries now regenerate automatic output paths through the existing output naming/sequence reservation logic, persist the advanced counter, and include a fallback copy suffix if a no-sequence template would otherwise collide with the original path.
  * Completed a fix-only review pass after commit `a88bc66189f06b1eda01c47caf6481209ae0c931`: duplicate output reservation now reserves only the duplicate path, treats the original path as an exclusion, preserves manual output overrides with a safe copy filename, and persists counters only for newly reserved duplicate outputs.
  * Tightened manual subtitle safety with an explicit guard so Toshi mode remains auto-only, removed duplicated selectedText candidate generation, and changed selectedText source-directory diagnostics to use selected-text wording.
  * Added focused tests for selectedText subtitle matching, Toshi mode settings persistence, output naming exclusions, and duplicate copy/manual-output/manual-subtitle/counter behavior. Local validation remains limited to static checks; GitHub Actions is the compile/test source.
  * Completed a fix-only review pass after commit `7292a9acd2c4f3c87be73a0268652be91c83d6b9`: duplicate runtime reset now happens before applying the helper's full copied state, manual duplicate output generation no longer falls back to the original path, unverifiable duplicate paths are treated as unsafe, and no-sequence templates document and test Copy/Copy N collision avoidance without promising persisted no-reuse.
  * Fixed the selectedText filename rendering regression so the token again renders as bracketed sanitized text such as `[OP]`, while empty selectedText is omitted and raw selectedText remains unchanged for Toshi subtitle lookup and sequence-counter keys.
  * Fixed the Settings dialog output naming order UI so token rows are now drag-and-drop reorderable, while the existing up/down buttons, reset behavior, checkbox state, and JSON serialization continue to use the actual list order.
  * Fixed completed-job metrics so successful encodes finish with average EFPS and average speed computed from total frames/duration over actual encode elapsed time, plus a final summary log line with frames, elapsed time, average EFPS, and average speed when available.
  * Added an optional CRC32 output filename suffix setting beside the existing filename suffix controls; it is disabled by default, calculated only after successful encode, appended as `[XXXXXXXX]`, and intended for fansub-style corruption checking rather than security.
  * CRC32 fix-only polish: final logs/details now use shared UTF-8 path formatting for non-ASCII Windows paths, CRC calculation logs a single start message, collision handling uses a deterministic Copy fallback, and skipped CRC rename warnings remain visible in the completed job details.

### M29 libassmod `\img` asset registration

Status: Implemented; awaiting GitHub Actions validation

Scope:
  * Resolve, decode, and register libassmod `\img` image assets before subtitle rendering starts.
  * Keep libassmod responsible for parsing and rendering `\img`; Utsure only acts as the host-side asset provider.
  * Support PNG, JPEG, and WebP assets decoded through the existing FFmpeg media path into RGBA8 buffers.
  * Resolve relative asset names beside the `.ass` file and in simple `assets`, `images`, and `img` sidecar directories, without recursive project scans.
  * Fail missing, unsafe, unsupported, or invalid assets clearly during subtitle session setup/preflight when detectable.

Completed:
  * Added reusable core subtitle image asset scanning, resolution, decoding, validation, and diagnostics.
  * Registered decoded RGBA assets once per libassmod render session through the pinned `ass_set_tag_image_rgba()` API and kept `ass_clear_tag_images()` cleanup in the session lifetime path.
  * Rejected unsafe path traversal and unsupported formats, and kept normal ASS files without `\img` on the existing render path.
  * Updated libassmod render/burn-in regressions so valid `\img` assets proceed through libassmod, while missing assets are covered by focused resolver tests.
  * Utsure does not implement `\img` rendering itself; libassmod remains responsible for rendering registered assets.
  * Fix-only review after commit `acb398decfb10e049d7157f23e84f21e77b46e97`: removed the accidental temporary libassmod checkout, tightened scanning to rendered Dialogue text, cleaned Windows/Unicode path handling in the asset decode path, converted registration failures to structured session errors with cleanup, documented the libassmod asset-provider role, and added missing/comment/extensionless-collision coverage.
  * Tiny Unicode path follow-up: ASS `\img` asset references are now converted from UTF-8 into filesystem paths explicitly on Windows, with focused non-ASCII filename coverage.

### M30 Bundled Pyidaungsu UI font fallback and configurable app UI font

Status: Implemented; awaiting GitHub Actions validation

Scope:
  * Add Pyidaungsu as the Qt app UI Myanmar-capable base font path, without changing subtitle burn-in, ASS style handling, libassmod, or encoder output.
  * Resolve the UI font by checking system Pyidaungsu first, then loading bundled Pyidaungsu Regular/Bold through Qt resources, and falling back safely to the system UI font if loading fails.
  * Add small JSON-backed UI font settings for family, point size, and bundled Myanmar fallback enablement, without storing absolute font paths.
  * Add a minimal Settings dialog UI for font family, size, and reset-to-Pyidaungsu behavior.
  * Include bundled Pyidaungsu font files and the SIL Open Font License/Pyidaungsu notice in Windows portable artifacts.

Completed:
  * Added bundled Pyidaungsu Regular/Bold app resources and package artifact copies, with the Pyidaungsu OFL license notice included under third-party licenses.
  * Added Qt-owned UI font resolution/application that uses system Pyidaungsu when available, otherwise loads bundled Pyidaungsu, applies the resolved font through `QApplication::setFont`, and logs the selected source.
  * Removed app stylesheet font-family/font-size overrides, including the previous Segoe UI path, so the central resolver/settings font is the source of truth for app-wide UI text.
  * Added JSON UI font settings with safe defaults, invalid value fallback, and Settings dialog controls for family, size, and reset while preserving the existing app theme.
  * Added focused app tests for settings round-trip/fallback and a headless UI font smoke path that assigns the Myanmar sample text to basic Qt widgets using the resolved font path.
  * Subtitle rendering fonts remain out of scope for this task.

### M31 Encoding profiles, resize presets, and audio track selection

Status: Implemented; awaiting GitHub Actions validation

Scope:
  * Add JSON-backed encoding profiles for video, audio encode, and resize settings without storing source paths, output paths, selectedText, sequence counters, or source-specific audio stream indexes.
  * Add common aspect-ratio-preserving target-height presets: Source, 1080p, 720p, 540p, and 480p, with no upscaling by default and encoder-safe even dimensions.
  * Reuse existing core multi-audio inspection and Japanese-first audio policy, while exposing a per-job manual audio override in the Qt UI.
  * Keep profile and resize policy reusable/testable in core/app settings, with Qt widgets limited to applying user choices.

Completed:
  * Added default and user-saved encoding profiles persisted in the existing JSON settings file, plus UI actions to apply, save, update, rename, and delete profiles.
  * Profiles now save codec, preset, CRF, audio encode mode/bitrate, and resize settings, and explicitly do not persist source-specific audio stream indexes.
  * Added reusable core resize calculation for Source and target-height presets, preserving source display aspect ratio and avoiding upscale unless explicitly allowed.
  * Threaded selected audio stream indexes and resize settings into encode jobs so the pipeline uses the chosen source audio track and final output dimensions.
  * Updated the audio track UI to list inspected source tracks, default to Japanese when detected, preserve manual choices until the source changes, and keep profile application from replacing manual source-track selection.
  * Added focused settings/profile and resize regression tests; GitHub Actions remains the compile/test validation source.
  * Fix-only follow-up after commit `476b08fa6c35e8bb34e19851c804612f77db9cbf`: CTest now points resize/audio-selection tests at explicit target files, this milestone is numbered M31 to keep Pyidaungsu as M30, Japanese audio metadata matching accepts common language/title variants, duplicate entries preserve manual audio selection state, Source resize preserves dimensions/SAR, and target-height resize documents the intentional output-metadata handoff used by the streaming/subtitle canvas path.
  * Tiny follow-up after commit `c38526caa5b62968a070f3a1e26b2bd684da1621`: Source/no-resize keeps exact source dimensions and SAR, while target-height resize uses a separate encoded-output validation path that guarantees even dimensions; audio auto-selection remains decodable-track-first, with safe undecodable Copy source tracks available only through explicit manual selection.
  * Resize policy cleanup: 540p remains exact half-height 1080p output (`960x540` for 16:9), and odd custom target heights now round down to the nearest even encoder-safe height instead of exceeding the requested maximum.

### M32 Urgent subtitle/video sync correctness fix

Status: Implemented; awaiting GitHub Actions validation

Scope:
  * Replace output-timeline-derived subtitle render timestamps in the streaming burn-in path with a segment-aware main-video-relative subtitle clock.
  * Keep main subtitles disabled for thumbnail pre-roll, intro, and outro frames.
  * Preserve main-only behavior and resize/subtitle canvas behavior at final output dimensions.
  * Reject explicit full-output subtitle timing requests because they conflict with the current invariant and must not be silently treated as main-only.

Validation:
  * Added focused tests for main-only scheduling, intro/pre-roll offset handling, thumbnail+10s intro combined offsets, outro exclusion, full-output timing rejection, and resize canvas dimensions.
  * Local compile/test execution remains reserved for GitHub Actions; local validation for this slice was limited to stale-symbol searches, code-path inspection, and `git diff --check`.

### M33 Segment-local subtitle timing diagnostics and recombine investigation

Status: Implemented; awaiting GitHub Actions validation

Investigation:
  * Option A, strict segmented intermediate recombine, is the clean long-term model: render thumbnail/pre-roll, intro, main, and outro to identical temporary normalized intermediates, then concatenate and encode/mux the final output.
  * Option A is not a narrow urgent fix in the current architecture. The active streamer owns decode, normalization, subtitle composition, audio fallback/copy decisions, muxing, progress, partial-output cleanup, and thumbnail overlay preparation in one pass. Splitting that now would duplicate reliability policy and risk regressions in temp cleanup, selected audio, and non-ASCII path handling.
  * Option B, segment-local render clocks inside the current streaming pipeline, is the smallest reliable path for this milestone. It keeps the existing muxer and cleanup policy while enforcing that main subtitles are only rendered on main-segment frames with main-video-relative timestamps.

Implemented now:
  * Kept thumbnail/pre-roll, intro, main, and outro as independently processed streaming segments in the existing pipeline.
  * Main subtitles remain tied only to main segment time; thumbnail/pre-roll, intro, and outro never render the main subtitle file.
  * Main subtitle render sessions still use the final output canvas dimensions, so resize presets and ASS positioning stay aligned with encoded output.
  * Decoded source dimensions and final output dimensions are separate: resize must not make decoder validation expect resized dimensions from native decoded frames.
  * The resized timeline subtitle test now asserts bitmap-positive renderer diagnostics for the 160x90 main segment, keeping the separate streaming summary/frame-inspection counter visible in failure output without treating it as the resized subtitle visibility proof.
  * Added diagnostics, gated by the existing subtitle diagnostics mode, for segment name, output timestamp, segment-relative timestamp, and subtitle timestamp passed to the renderer.
  * Defined the current subtitle clock after trim/cadence normalization as the normalized main-segment output PTS rebased to zero; this keeps duplicated frames and cadence-normalized frames deterministic until a future source-frame-clock contract is introduced.

Not implemented now:
  * Strict intermediate render/recombine was not added in this milestone.

Future intermediate recombine plan:
  * Add a job-scoped temporary workspace beside the target output when possible, with unique names and deterministic cleanup on success, failure, and cancel.
  * Encode each segment to an intermediate with identical resolution, pixel format, frame rate/time base, sample aspect ratio, audio sample rate, channel layout, and audio codec/container settings.
  * Generate compatible silence for thumbnail/pre-roll and any segment without audio, and normalize intro/outro audio without changing the selected main audio track.
  * Burn main subtitles only into the main intermediate using main-video-relative timestamps and final output dimensions, including `\img` asset registration.
  * Concatenate only verified-compatible intermediates, then produce the final requested codec/container output without duplicating or dropping audio.
  * Keep the current segment-local streaming path until the intermediate path has focused CI coverage for timing, resize, `\img`, audio selection, non-ASCII paths, cleanup, cancellation, and partial-output removal.

### M24 Long-run encode crash hardening

Status: Implemented; awaiting GitHub Actions validation

Scope:
  * Add long-run diagnostics to the streaming subtitle burn-in path without changing codec quality defaults.
  * Bound default GUI/batch memory and thread behavior; keep aggressive/FFmpeg-auto behavior opt-in.
  * Harden Qt encode-runner cancellation/destruction so app close cannot delete a worker while `run_job` is active.
  * Add cheap sequential subtitle burn-in stability and app lifecycle coverage for CI.

Completed:
  * Added segment/frame checkpoints, stage start/end logs, queue depths, codec/resolution/thread/worker summaries, memory-budget logs, and Windows RSS/peak RSS sampling every 300 encoded frames.
  * Added final streaming failure context with last stage, segment, frame, PTS, output path, codec, resolution, queue depths, FFmpeg thread counts, and worker counts.
  * Expanded working-set estimates for encoder lookahead/thread overhead, subtitle sessions/font/image caches, and worker scratch, then reduced video queue depth automatically before failing the guard.
  * Changed default Auto FFmpeg threading from backend auto (`thread_count=0`) to a small explicit cap, with `allow_ffmpeg_auto_threads` available for deliberate opt-in.
  * Kept subtitle composition serialized by default and worker-local composition behind the existing environment opt-in.
  * Reworked `EncodeJobRunnerController` to use explicit lifecycle states and to request cancel, wait for worker-thread unwind, then stop/delete the worker during destruction.
  * Added app runner lifecycle coverage and a three-job sequential subtitle burn-in stability smoke test.
  * Follow-up fixed finish-state reentrancy when a `job_finished` slot immediately starts the next job, replaced the missing-file lifecycle test with an injected active fake runner, added bounded shutdown waiting with active-state checks, and threaded cancellation polling through streaming decode/subtitle/encode/mux loops.
  * Follow-up changed the sequential smoke to use a generated 1.5x time-compressed source, and added Windows RSS/peak RSS before/after logging plus a bounded-growth assertion across three sequential jobs.
  * Follow-up removed `QThread::terminate()` from encode-runner shutdown; workers that ignore cooperative cancellation past the bounded wait are logged and kept in a process-lifetime quarantine instead of being deleted or force-terminated.
  * Follow-up added FFmpeg input/output interrupt callbacks tied to encode cancellation, including open/read/header/mux/trailer checks that report canceled results instead of generic FFmpeg failures.
  * Follow-up made queue item states explicit (`queued`, `starting`, `running`, `cancel_requested`, `finishing`, `completed`, `failed`, `canceled`) and added fake 12-job queue coverage for non-overlap, queued cancellation, active cancellation, and continued deterministic dispatch.
  * Follow-up added app/controller real encode lifecycle coverage using generated 1.5x subtitle burn-in media, exercising active cancel and destroy during streaming work with CTest timeouts.
  * Follow-up changed `EncodeJobRunnerController::start_job()` to report acceptance, updated queue dispatch so refused starts fail visibly instead of becoming fake running rows, added quarantine-count assertions to real lifecycle coverage, and added queue-layer dispatch coverage for 12 planned jobs through a MainWindow-like runner-slot path.
  * Follow-up made `start_job()` acceptance depend on a running worker thread and a successfully queued `invokeMethod`, with state rollback on queue failure; CI now requires ffmpeg for the real app lifecycle smoke while local config keeps fake lifecycle coverage.

### Test-suite tiering and CI cleanup

Status: Started; first labeling slice implemented

Tier policy:
  * `unit`: no full encode/decode pipeline dependency; should stay in every normal CI run.
  * `integration`: exercises core seams or job orchestration; lightweight cases stay in normal CI.
  * `media`: touches generated media, FFmpeg/FFMS2/libassmod, or encoded output inspection.
  * `smoke`: essential invariant coverage kept in normal CI, including main-relative subtitle timing, resize dimensions, thumbnail/intro/outro subtitle exclusion, selected audio behavior, CRC/output naming helpers, and `\img` asset resolution.
  * `slow`: expensive media regressions excluded from normal CI by `ctest -LE slow`.
  * `stress`: repeated/long subtitle burn-in isolation paths; also labeled `slow media regression`.
  * `regression`: focused cases retained for manual or future scheduled/nightly runs.

Implemented first step:
  * Added reusable CTest regex-label helpers and labels for core/app tests.
  * Labeled subtitle burn-in stress variants and nonessential heavy media regressions as `slow media regression`; stress variants also carry `stress`.
  * Updated the Windows MSYS2 workflow to run normal CI with `UTSURE_CTEST_ARGS="-LE slow"`, which skips running slow tests but still builds the current test target set.
  * Added a CI label/listing log step so the active CTest labels and filtered test inventory are visible in Actions.
  * Kept essential media smoke coverage in the normal run, including H.264 burn-in, `\img` burn-in, timeline subtitle timing, resized timeline subtitle timing, and resized thumbnail pre-roll.

Next cleanup steps:
  * Add a scheduled or manual full-media workflow that runs all labels, including `slow`.
  * Split build targets for optional/nightly media coverage if CI build time remains painful; the current `-LE slow` slice only filters test execution.
  * Continue replacing broad encode regressions with seam/unit tests for normalization decisions where possible, keeping one small encode smoke test for each critical pipeline path.
  * Keep improving media-test failure logs so expected/actual counts, output dimensions, job error/hint, output paths, and first/last diagnostics are visible on the first CI run.

### M34 Parallel encode mode hardening

Status: Started; real parallel validation slice implemented

Scope:
  * Keep parallel mode available for power users while making its resource accounting honest.
  * Avoid double-spending a per-job thread budget across decoder and encoder subsystems.
  * Add diagnostics and tests around subtitle setup/font recovery concurrency that can affect parallel jobs.

Implemented first step:
  * Added an explicit parallel resource plan to `BatchParallelism` with decoder threads/job, encoder threads/job, video workers/job, subtitle workers/job, estimated threads/job, estimated total active threads, and an overcommit flag.
  * Changed parallel execution settings so the full per-job budget is not assigned to both decoder and encoder; decoder threads prefer 1 in parallel mode and encoder threads use remaining budget after worker/overhead allowances.
  * Updated app parallel settings and queue-start logs to show active jobs, usable cores, per-job budget split, estimated total threads, overcommit status, and buffer depth.
  * Added a resource-plan regression test proving codec thread overrides no longer double-spend the budget.
  * Added `UTSURE_SERIALIZE_SUBTITLE_SETUP=1` to serialize libassmod subtitle session setup when debugging parallel subtitle crashes, and expanded renderer setup diagnostics with setup thread id and image asset count.
  * Made FontCollector recovery temporary roots include pid, timestamp, and an atomic counter, and added in-flight sharing so identical concurrent font recovery requests wait for one active FontCollector run.
  * Added a font recovery concurrency test that verifies identical parallel requests launch one FontCollector process.
  * Added a queue-run quarantine baseline so any worker quarantine during a queue run logs a fatal lifecycle diagnostic and stops further dispatch.
  * Added a CI-cheap fake parallel controller smoke that runs two active controllers concurrently, cancels one job, lets the other finish, and asserts quarantine did not increase.
  * Added real-media app/controller parallel smokes for two no-subtitle jobs, two subtitle burn-in jobs, and cancel-one/finish-one subtitle jobs using generated media.
  * Added per-queue and per-runner-slot parallel diagnostics with active job count, job index, planned decoder/encoder threads, estimated worker counts, estimated total threads, overcommit flag, and Windows current/peak RSS where available.
  * Renamed the production quarantine counter to `quarantined_worker_count()`, keeping the test wrapper for existing assertions.
  * Follow-up hardened test/build wiring before further parallel production changes: split lifecycle fake, real cancel/destroy, and real parallel smoke CTest modes; made real parallel cancel-one cancel on first active encode progress; added timeout state/RSS/quarantine diagnostics; and added a CI sanity check that every registered CTest executable exists before running tests.
  * Follow-up made the real parallel cancel-one smoke request cancellation directly from the first `encoding_output` progress callback with a one-shot atomic guard, removing the remaining polling race.

Next steps:
  * Add a scheduled/manual serialized-subtitle parallel run with `UTSURE_SERIALIZE_SUBTITLE_SETUP=1` if CI time allows.
  * Continue refining actual worker-count reporting if the streaming pipeline exposes explicit worker-count overrides.

### M35 Encode tab profile/resolution layout cleanup

Status: Completed

Scope:
  * Make the Encode tab more compact by replacing the large Encoding Profile group with side-by-side Profiles and Resolution sections.
  * Move resolution out of the Video group, keep Video and Audio side by side, and remove the noisy audio auto-selection note.
  * Keep encode pipeline, queue scheduling, parallel scheduling, subtitle rendering, and actual encoder behavior unchanged.

Implemented:
  * Preserve user profiles while ensuring compact built-in defaults exist.
  * Convert always-visible profile buttons into combo selection and context-menu actions.
  * Add focused app-settings tests for required profile defaults and same-name profile preservation.
  * Update the app structure smoke summary to describe the compact Profiles/Resolution row and revised Video/Audio groups.
  * Follow-up equalized the Profiles/Resolution and Video/Audio group spacing, removed the Resolution `Output` label, limited combo content growth so long audio-track names do not squeeze Video, and reduced built-in/loadable profiles to `Default` and `Low Size`.

### M36 HEVC source crash reproduction and diagnostics

Status: Implemented; awaiting GitHub Actions validation

Scope:
  * Reproduce the reported HEVC/H.265 source crash in CI with generated app/controller media.
  * Add first-frame FFmpeg decode diagnostics and HEVC decoder-open diagnostics around the existing streaming path.
  * Harden native decoded-frame handoff with a HEVC-focused bypass and structured swscale/frame-shape errors.
  * Do not redesign parallel mode, touch GUI profile layout, or change subtitle architecture without test evidence.

Implementation approach:
  * Keep existing H.264 app real-media smokes and add separate HEVC CTest modes using libx265-generated sources.
  * Route HEVC yuv420p decoded frames through sws_scale before encoder submission so the encoder receives a fresh owned frame while diagnostics identify the decoded shape.
  * Emit source codec, decoder, pixel format, linesize, color, thread, queue, and RSS/peak RSS diagnostics from the core pipeline and app smoke runner.

Implemented:
  * Added libx265 detection that fails CI configuration loudly when HEVC source tests cannot be registered.
  * Added generated yuv420p HEVC app media with audio, plus optional yuv420p10le HEVC media when the local libx265 encoder advertises that pixel format.
  * Added separate app/controller CTest entries for HEVC single no-subtitle, single subtitle burn-in, parallel no-subtitle, parallel subtitle burn-in, and parallel cancel-one.
  * Added decoder-open logs for inspected codec/pixel format, stream codec id/profile/pixel format/color fields, decoder name, requested threading, and actual post-open threading/pixel format.
  * Added first decoded-frame diagnostics with actual AVFrame format, linesizes, dimensions, color fields, decoder threading, RSS/peak RSS, and native-direct versus sws_scale decision.
  * Added HEVC source native-direct bypass, plus `UTSURE_DISABLE_NATIVE_DIRECT_ENCODE` as a broader diagnostic switch.
  * Added structured sws_getContext/sws_scale/frame-format error context with source codec, frame format, linesizes, stage, frame index, and PTS.
  * Expanded app parallel resource logs with source codec and frame queue depth while preserving existing H.264 real smokes.

Follow-up:
  * Restore the stable observer-facing runtime-settings marker expected by core encode-job tests while keeping the richer HEVC/native-direct bypass diagnostics.

Follow-up completed:
  * Kept the existing `Encoding runtime request:` observer log and added a stable `Runtime settings:` section with video codec, audio mode/codec, resize, decoder/encoder thread counts, frame queue depth, and source codec.
  * Restored the `subtitle-free native-frame fast path` marker in the streaming video-path observer log while preserving the HEVC/env sws_scale bypass explanation.
  * Updated the core encode-job runtime visibility test to assert the new stable `Runtime settings:` marker without weakening the existing observer-log checks.

## Immediate next milestone

### M54 libassmod aligned-allocation diagnostics and cleanup stability

Status: Implemented; awaiting GitHub Actions validation

Scope:
  * Continue the active native-crash investigation without changing subtitle features or bypassing the RGBA API.
  * Finish stale-pointer cleanup hardening in libassmod and make aligned-allocation diagnostics observable in the Windows shared-DLL build.
  * Exercise the same `ass_render_frame_auto()` result-cleanup contract that Utsure uses, not only the direct RGBA renderer API.

Implementation approach:
  * Make renderer-owned rasterizer cleanup idempotent for every owned buffer.
  * Treat a tracked aligned allocation's non-null owner as a free-time ownership invariant and emit the complete diagnostic through both stderr and the Windows debug-output channel.
  * Add an opt-in Utsure CI switch that builds the real shared libassmod DLL with allocation tracking and a repeated auto-render integration reproducer that asserts the DLL reports the feature.

Implemented:
  * Fixed `ass_rasterizer_done()` so it clears both line-buffer pointers and their associated counters before freeing, making repeated teardown safe; added a focused regression that exercises the complete second cleanup.
  * Strengthened aligned-allocation diagnostics with free-time owner matching, exported a query that confirms whether a loaded DLL has the tracker enabled, and forwards invalid-free provenance to the Windows debug-output channel for GUI-host visibility.
  * Corrected the Utsure adapter to free RGBA results only through the public `ASS_RenderResult.use_rgba` ownership contract.
  * Added an opt-in `UTSURE_LIBASSMOD_ALIGNED_ALLOCATION_DEBUG` Windows build switch, enabled it in the Windows workflow, and added a 200-iteration `ass_render_frame_auto()` regression against the actual dynamically linked libassmod DLL.

Validation:
  * Local compilation and CTest execution were not run, per repository instructions.
  * Static validation passed: both working-tree `git diff --check` runs, Git Bash syntax validation for the modified Windows build script, and an export/ownership call-site audit covering the new DLL query and every tagged aligned free.

### M53 Internal libassmod strict owner-thread diagnostics

Status: Implemented; awaiting GitHub Actions validation

Scope:
  * Preserve M52's external-FFmpeg subprocess diagnostic, but do not treat it as a libassmod ownership fix.
  * Make `UTSURE_SUBTITLE_STRICT_SAME_THREAD=1` own the internal `operation=compose` libassmod session on one dedicated subtitle worker thread.
  * Add hard, app-side thread-affinity checks and lifecycle diagnostics for the library, renderer, track, image registration, render, and teardown operations.
  * Keep the current full-FFmpeg pipeline and its queue architecture; do not port the old encoder backend or queue model.

Implementation approach:
  * In strict mode, defer main subtitle session construction until the single subtitle worker has started; that worker then creates, configures, renders with, and destroys its session.
  * Defer strict-mode preflight renderer probing as well, so it does not create a second app-side libassmod session outside that owner worker.
  * Leave normal-mode worker-local session behavior unchanged.
  * Capture strict-mode owner and per-object create/destroy thread ids in the existing libassmod lifecycle diagnostics, and reject any libassmod-facing session operation from another thread.

Implemented:
  * Forced one subtitle worker in strict mode, deferred the main session template to that worker, and kept its complete main-path libassmod session lifetime inside the worker.
  * Kept strict preflight to file/font validation and deferred app-side renderer/track probing to the same worker-owned session.
  * Added strict checks around image registration, render access, `ass_render_frame_auto`, RGBA-image cleanup, and teardown; cross-thread render/mutation fails with a lifecycle diagnostic and cross-thread teardown terminates immediately after reporting the violation.
  * Added lifecycle fields for strict mode, owner, library/renderer/track creation, render, and library/renderer/track destruction thread ids; destruction is sent through the crash-context lifecycle callback.
  * Added strict-mode runtime/report visibility, a runtime-planning regression check, a strict lifecycle teardown CTest, and a strict internal H.264 burn-in CTest that requests worker-local composition.

Validation:
  * Local compile/CTest execution was not run because repository instructions reserve compiling/testing for GitHub Actions.
  * Static validation included `git diff --check`, current-branch confirmation, focused searches over the internal `operation=compose` session, and review that no old backend or queue architecture was introduced.

### M52 Full-FFmpeg strict same-thread diagnostics

Status: Implemented; awaiting GitHub Actions validation

Note: This is intentionally limited to host-side external-FFmpeg subprocess ownership. It does not enforce
the app-side libassmod session that emits `subtitle render start: operation=compose`; M53 owns that diagnostic.

Scope:
  * Port only the `UTSURE_SUBTITLE_STRICT_SAME_THREAD` ownership intent from the older branch into the current full-FFmpeg hardsub backend.
  * Keep the current synchronous external FFmpeg pipeline, command construction, and queue architecture unchanged.
  * Report and enforce that setup, FFmpeg capability probes, subprocess launch/wait, result collection, and output inspection remain on the backend-owner thread.
  * Clearly distinguish host-side subprocess ownership from the external FFmpeg process's internal libassmod lifetime.

Implementation approach:
  * Reintroduce the existing strict-mode environment resolution, including safe-mode activation, in the shared subtitle runtime options.
  * Add a small RAII owner guard only inside `ffmpeg_filter_hardsub_backend.cpp`; it records lifecycle diagnostics and rejects a cross-thread backend transition if one is ever introduced.
  * Add command-plan coverage proving the strict environment setting is observed by the current full-FFmpeg backend without executing an old backend or queue path.

Implemented:
  * Added `UTSURE_SUBTITLE_STRICT_SAME_THREAD` runtime resolution, with `UTSURE_SUBTITLE_SAFE_MODE` preserving its prior strict-mode implication.
  * Added a full-FFmpeg-only owner guard that captures the backend thread, emits creation/destruction diagnostics, and checks ownership around backend setup, capability probes, FFmpeg launch/wait, result handling, and output inspection.
  * Diagnostics explicitly record that the app owns a synchronous subprocess lifecycle, has no app-side libass session for this backend, and passes the environment through to the child FFmpeg process.
  * Added a focused CTest case that enables `UTSURE_SUBTITLE_STRICT_SAME_THREAD=1` and asserts that the current FFmpeg command plan enables the diagnostic.

Validation:
  * Local compile/CTest execution was not run because repository instructions reserve compiling/testing for GitHub Actions.
  * Static validation included `git diff --check`, current-branch confirmation, read-only `git show`/`git grep` review of the older branch, and targeted searches confirming no old FFmpeg backend or queue code was introduced.

### M51 Live encode worker priority changes

Status: Implemented; awaiting GitHub Actions validation

Scope:
  * Keep the global priority selector available while the queue is preparing or encoding.
  * Apply a changed priority immediately to all active encode worker threads.
  * Use the current priority when each subsequent queued job starts.
  * Do not change FFmpeg codec settings, thread-count planning, or queue scheduling behavior.

Implementation approach:
  * Extend the existing app-side runner controller with a small live-priority setter that reuses its current Qt priority mapping.
  * Route selector changes from `MainWindow` to active runner slots and refresh queued dispatches from the current selector value.

Implemented:
  * Left the global priority selector enabled during preflight and encoding, with a tooltip that makes its live effect clear.
  * Added a controller priority setter that reuses the existing Qt worker-thread priority mapping; changes apply to every active runner slot immediately.
  * Refresh each planned job's execution priority from the selector immediately before dispatch, so waiting jobs use the latest choice.
  * Added lifecycle coverage that changes priority from High to Low while a fake encode is running and verifies that the job remains active.

Validation:
  * Local compile/CTest execution was not run because repository instructions reserve compiling/testing for GitHub Actions.
  * Static validation included `git diff --check` and targeted searches over live priority dispatch, active runner updates, and the lifecycle regression case.

### M50 Encode editor control placement

Status: Implemented; awaiting GitHub Actions validation

Scope:
  * Move the existing custom output-name text field into the Output row between the Output label and output-path field.
  * Place Resolution under Codec in the Video section.
  * Place the existing Profiles selector at the top-right of the Main/Encode/Special/Logs tab bar.
  * Preserve all control behavior, data binding, and signal wiring.

Implementation approach:
  * Reuse the existing widgets and only change their parent layouts, stretch factors, and visual labels/tooltips as needed for the new placement.
  * Keep the output-path field responsive but give it less horizontal stretch than before.

Implemented:
  * Moved the existing custom output-name field into the Output row, between its `Output` label and the output-path field; the path now uses three-fifths of the shared flexible width.
  * Removed the duplicate Encode-tab Output Naming container while retaining the custom-text placeholder, clear affordance, tooltip, data binding, and existing generated-name behavior.
  * Moved the existing Resolution selector directly below Codec in the Video form.
  * Moved the existing Profiles selector into a top-right corner widget on the editor tab bar, beside Main, Encode, Special, and Logs.

Validation:
  * Local compile/CTest execution was not run because repository instructions reserve compiling/testing for GitHub Actions.
  * Static validation included `git diff --check` and a constructor-only diff review confirming no signal connections, handlers, or data synchronization code changed.

### M49 Windows per-job taskbar progress

Status: Implemented; awaiting GitHub Actions validation

Scope:
  * Show Windows taskbar progress for the currently represented encoding job, rather than aggregate progress for the batch queue.
  * Reset the taskbar progress when the next queued video starts and clear it when the queue finishes.
  * Keep parallel-mode behavior deterministic because one application window has only one Windows taskbar progress indicator.
  * Keep non-Windows behavior as a no-op and avoid changing the encode pipeline.

Implementation approach:
  * Add a small Windows-shell adapter around `ITaskbarList3`, isolated from `MainWindow` and safely inert on other platforms.
  * Let the window choose its selected active job when applicable, otherwise the first active runner slot, and send that job's own fraction to the shell.
  * Represent preflight as indeterminate and a stopping queue as paused; do not average concurrent jobs or use total queue completion.

Implemented:
  * Added a `WindowsTaskbarProgress` adapter that initializes `ITaskbarList3` on the UI thread, reports normal/indeterminate/paused states, clamps progress values to Windows' 0--10000 range, and is a no-op outside Windows.
  * Wired `MainWindow` refreshes to show the selected active job's individual encode fraction, falling back to the first active runner slot during parallel work instead of averaging videos.
  * Taskbar progress begins indeterminate while jobs are preflighted, resets to zero for each newly dispatched job, pauses during cancellation, and clears after the queue finishes.
  * Added focused conversion coverage and explicitly build the new test target in Windows CI.

Validation:
  * Local compile/CTest execution was not run because repository instructions reserve compiling/testing for GitHub Actions.
  * Static validation included `git diff --check` and targeted searches confirming taskbar progress does not use the toolbar's active-job average.

### M37 Windows crash dump support

Status: Implemented; awaiting GitHub Actions validation

Scope:
  * Add Windows minidump writing for hard crashes without changing encode behavior.
  * Record a lightweight last-known encode context that worker/controller threads can update safely.
  * Preserve normal logging and add crash dump discoverability on next startup.
  * Add CI symbol artifacts and developer documentation for dump collection/analysis.

Implementation approach:
  * Add an app-side crash dump writer module with Windows-only DbgHelp integration and cross-platform no-op/testable helpers.
  * Install crash handlers early in `main()` before heavy Qt startup work.
  * Update crash context from app encode runner lifecycle, progress, cancellation, and runtime log messages.
  * Keep tests focused on path construction, context snapshots, and sidecar JSON writing; do not intentionally crash normal CI.

Implemented:
  * Added an app-side crash dump writer that installs Windows unhandled-exception, terminate, and signal handlers early in `main()`.
  * Writes `%LOCALAPPDATA%/Utsure/crash-dumps/*.dmp` plus JSON sidecar context, using normal dumps by default and full dumps when `UTSURE_FULL_CRASH_DUMP=1`.
  * Records last-known encode context from app controller/worker lifecycle, progress updates, cancellation state, and runtime diagnostic logs.
  * Flushes stdout/stderr around terminal worker results and warns on startup when recent crash dumps are present.
  * Added focused crash-dump helper tests for path construction, context JSON, and sidecar writing without intentionally crashing CI.
  * Switched Windows CI builds to `RelWithDebInfo`, uploads a separate symbols artifact, and strips root portable binaries before zipping to avoid unnecessary normal bundle bloat.
  * Added developer documentation for collecting crash dumps and matching them with CI symbols.

Hardening follow-up:
  * Reordered crash writing so `MiniDumpWriteDump` runs before sidecar snapshot/JSON writing; sidecar failure no longer blocks dump creation.
  * Added `UTSURE_CRASH_DUMP_DIR` for test/debug dump-directory overrides while preserving the default `%LOCALAPPDATA%/Utsure/crash-dumps`.
  * Added per-runner-slot crash contexts, crashing-thread id, last-updated runner slot, and active job count to the sidecar collection JSON.
  * Moved active encode job counting from controller finish handling into the worker execution guard so disconnect/shutdown/quarantine paths cannot strand the count.
  * Kept access violations on the Windows unhandled-exception filter path with `EXCEPTION_POINTERS` by not registering a `SIGSEGV` handler.
  * Added a Windows-only controlled child-process crash smoke inside the crash dump writer test; the parent asserts `.dmp` output and sidecar context without crashing the test process.
  * Extended symbols packaging to capture unstripped build-tree project DLLs if any are introduced later, while portable stripping remains limited to root bundle binaries.
  * Follow-up changed crash dump directory resolution to happen during normal startup, with priority `UTSURE_CRASH_DUMP_DIR`, `crash-dumps` beside `utsure.exe`, then `%LOCALAPPDATA%/Utsure/crash-dumps`.
  * Follow-up caches the resolved dump directory for the crash path, so the handler does not rediscover environment/executable paths before calling `MiniDumpWriteDump`.
  * Follow-up changed crash-path cached-directory access to use a non-blocking try-lock and immediate LocalAppData/temp fallback if the cache mutex is already held.
  * Follow-up fixed the app encode-runner lifecycle test link by compiling the crash dump writer into that target and linking `dbghelp` on Windows, then renamed the production crash-path directory accessor to remove the misleading `for_test` suffix.
  * Follow-up fixed crash context snapshots so runtime-log updates preserve explicit active-job counts while still updating the top-level and per-runner-slot frame/PTS/RSS fields.
  * Follow-up made runtime-log parsing stop string values at whitespace as well as punctuation, and prevented live RSS enrichment from overwriting explicitly parsed RSS fields.

Validation:
  * Local compile/CTest execution was not run because repository instructions reserve compiling/testing for GitHub Actions.
  * Static validation included `git diff --check` and a targeted `QThread::terminate` search over source, tests, scripts, and workflows.

### M38 Resize subtitle canvas crash/cutoff fix

Status: Implemented; awaiting GitHub Actions validation

Scope:
  * Fix resized subtitle burn-in so the libassmod main-subtitle render canvas matches the final encoded output resolution.
  * Use the provided Windows crash dump to guide the fix, without redesigning queue scheduling or broader subtitle architecture.
  * Add focused regression coverage that proves resized main subtitles are rendered on the resized output canvas, not only clipped into it.

Implementation approach:
  * Keep frame normalization before subtitle burn-in, but create the main subtitle render-session template from `VideoOutputPlan` dimensions and sample aspect ratio.
  * Preserve thumbnail overlay behavior, which already renders on the final output canvas.
  * Tighten the resized timeline subtitle smoke to assert the libassmod renderer setup `frame_size` equals the resized output dimensions.

Implemented:
  * Parsed the provided Windows minidump enough to confirm an access violation in bundled `libass-9.dll` during the active resized subtitle encode.
  * Changed streaming main-subtitle session creation to use final `VideoOutputPlan` canvas dimensions and sample aspect ratio instead of the inspected source stream dimensions.
  * Aligned preflight subtitle validation with the same calculated final output dimensions.
  * Tightened resized timeline subtitle tests to assert the libassmod renderer setup canvas is the resized output size.

Validation:
  * Local compile/CTest execution was not run because repository instructions reserve compiling/testing for GitHub Actions.
  * Static validation included `git diff --check` and targeted searches for remaining source-dimension subtitle canvas setup.

## Immediate next milestone

### M60 Utsure v1.0 release identity and README

Status: Implemented; awaiting GitHub Actions validation

Scope:
  * Promote the application/build identity from the original `0.1.0` skeleton version to the first user-facing `1.0` release.
  * Replace the branch README's obsolete skeleton/unfinished-feature description with an accurate Windows v1.0 product, usage, distribution, development, and limitations overview.

Implementation approach:
  * Update CMake's authoritative project version and the core fallback so Qt application metadata, the window title, info dialog, and crash/build diagnostics agree on `1.0`.
  * Refresh stale build-state/about copy and rewrite `README.md` from the current implemented application and documented portable-release workflow without changing packaging architecture.

Implemented:
  * Promoted the top-level CMake project and standalone core fallback to version `1.0`, which feeds the Qt application version, main-window title, and build/crash diagnostic paths.
  * Replaced the obsolete skeleton build-state and information-dialog copy with the v1.0 Windows encoder identity.
  * Rewrote `README.md` as a v1.0 release overview covering implemented workflows, portable Windows use, version identity, supported dependencies, development validation, known platform limits, repository layout, licensing, and credits.

Validation:
  * Static searches found no active `0.1.0`, project-skeleton, placeholder-surface, or unfinished-feature wording outside this historical milestone note.
  * Verified all repository-relative links in the new README resolve to existing files and `git diff --check` passes.
  * Local compile/CTest execution was not run because repository instructions reserve compiling/testing for GitHub Actions.

### M59 Compact 480 x 230 forced-notification layout

Status: Implemented; awaiting GitHub Actions validation

Scope:
  * Preserve the current per-job trigger, visual hierarchy, themes, mascots, sounds, actions, and fixed fade lifetime while reducing the popup to approximately `480 x 230` logical pixels.
  * Rework the real widget/layout/painter metrics proportionally so no content is cropped or left at the previous oversized scale.

Implementation approach:
  * Tighten outer/content margins, header and badge geometry, status icon, mascot region, button sizing, and inter-widget spacing as one coordinated layout pass.
  * Scale typography and decorative painter geometry to the new logical dimensions while keeping the Japanese title prominent and job information readable.

Implemented:
  * Set the forced notification to `480 x 230` logical pixels and proportionally reduced the outer margins, header/logo/badge/close controls, content spacing, status icon, mascot region, and buttons.
  * Scaled the Japanese title, result/detail typography, rounded corners, and decorative background curve to preserve the existing visual hierarchy within the smaller panel.
  * Left per-job presentation, replacement behavior, mascot and WAV mappings, action handling, and the three-second plus five-second lifetime unchanged.

Validation:
  * Static layout checks confirm the exact `480 x 230` logical size and coordinated smaller child metrics rather than an outer-window-only reduction.
  * `git diff --check` passed and targeted review confirmed that only layout/painter styling plus this milestone record changed.
  * Local compile/CTest execution was not run because repository instructions reserve compiling/testing for GitHub Actions.

### M58 Per-job forced-notification lifecycle

Status: Implemented; awaiting GitHub Actions validation

Scope:
  * Preserve M57's compact UI, WAV sounds, actions, and fixed fade lifetime while changing only the notification trigger and copy from whole-queue to individual job results.
  * Notify once when each dispatched job attempt reaches the runner controller's authoritative final success or failure result; do not notify for cancellation or queue completion.
  * Give every job attempt a unique run identity so the same source can notify again when deliberately re-encoded while repeated terminal observations cannot duplicate a result.

Implementation approach:
  * Assign a notification run id when a runner slot dispatches a job, claim it once at `handle_runner_finished()` or a definitive start refusal, and clear it with the slot.
  * Build job-specific GUI presentation data from the actual source display name, final output path, and short terminal status already held by `MainWindow`.
  * Remove the forced-notification call from `finish_queue_run()` and replace queue-oriented component copy/actions with single-job wording and paths.

Implemented:
  * Replaced queue-run aggregation with a per-dispatch job-run identity and one-time terminal claim; repeated observations of a run cannot present twice, while a deliberate re-encode receives a fresh identity.
  * Present success/failure only from the runner controller's final job callback or a definitive runner start refusal; canceled jobs are consumed without notification and `finish_queue_run()` no longer presents anything.
  * Changed notification copy and actions to use the completed job's actual display name/output path while preserving the existing compact SVG-inspired UI, WAV mapping, and three-second plus five-second lifetime.

Validation:
  * Updated the notification tracker/resource test for unique job-run identities, duplicate terminal rejection, later reruns, and retained WAV/mascot/logo resources.
  * Static validation confirmed that `ForcedQueueNotification::present()` is called only by the per-job terminal helper and no queue-finished presentation remains.
  * Local compile/CTest execution was not run because repository instructions reserve compiling/testing for GitHub Actions.

### M57 Compact forced notification, WAV playback, and fixed lifetime

Status: Implemented; awaiting GitHub Actions validation

Scope:
  * Preserve M56's queue-level terminal trigger and anime-themed success/failure design while reducing the popup to approximately `540 x 270` logical pixels.
  * Convert the two notification MP3 source assets once to bundled PCM signed 16-bit little-endian, 48 kHz, mono WAV files and play them through persistent `QSoundEffect` objects.
  * Keep each new result fully visible for three seconds, fade the entire top-level popup over five seconds, then dismiss it; a newer result must safely restart the lifecycle.
  * Consolidate the existing notification asset attribution in repository-level `CREDITS.md` without changing the assets' stated ownership or usage terms.

Implementation approach:
  * Scale the current widget's real layout metrics and painter geometry rather than cropping or redesigning it.
  * Keep two preloaded GUI-owned sound effects and log only resource/status failures associated with a genuinely new run id.
  * Use one single-shot GUI timer and one `QPropertyAnimation`, stopping both before dismissal, action handling, shutdown, or replacement by a newer notification.

Implemented:
  * Reduced the existing notification from `880 x 430` to `540 x 270` logical pixels and proportionally adjusted its margins, header, logo, badge, status icon, title, detail text, mascot region, buttons, corner radius, outline, and decorative curve without changing its design or queue content logic.
  * Converted the two source MP3 effects with the user-provided local FFmpeg to ASCII-named repository WAV assets; FFprobe reports `pcm_s16le`, `48000 Hz`, and one channel for both. The QRC retains Japanese `.wav` aliases and no longer bundles the MP3 files.
  * Replaced the notification's `QMediaPlayer`/resource-device path with two component-owned, preloaded, one-loop `QSoundEffect` instances and focused failure diagnostics containing state, qrc URL, status, resource existence, and reason.
  * Added an asynchronous three-second fully opaque phase followed by a five-second `windowOpacity` animation. Explicit dismissal/actions and new results stop and disconnect the previous timer/animation first; captured run ids prevent stale callbacks from closing replacement content.
  * Made Open File, Open Folder, and Open Logs dismiss after performing their existing actions, while preserving immediate Dismiss/close behavior and the existing queue-run duplicate protection.
  * Renamed the repository-level attribution file to `CREDITS.md`, preserved the artwork terms, and documented the original Sound Effect Lab MP3s plus the PCM WAV conversions and runtime aliases.

Validation:
  * FFprobe validation passed for both generated WAV files: `pcm_s16le`, `48000 Hz`, mono; the app resource test now checks the bundled RIFF/WAVE PCM format, channel count, sample rate, and bit depth.
  * Static validation passed for the `540 x 270`, `3000 ms`, and `5000 ms` constants, QRC source existence/ASCII build paths, absence of notification MP3/FFmpeg runtime references, and `git diff --check`.
  * Local compilation and interactive Windows playback/focus verification were not run because repository instructions reserve compiling/testing for GitHub Actions and the local workspace has no configured Qt/compiler toolchain.

### M56 Windows forced queue-finished notifications

Status: Implemented; awaiting GitHub Actions validation

Scope:
  * Show one persistent, non-activating Windows popup when an active encode queue reaches a genuine success or failure terminal state.
  * Follow the supplied green/red SVG mockups, using the existing Utsure logo plus the bundled success/failure mascot and MP3 resources.
  * Keep notification presentation, actions, positioning, and sound on the GUI thread without changing queue scheduling or encode behavior.

Implementation approach:
  * Derive a run-scoped presentation result only at the existing queue terminal boundary, recording each planned job outcome once and distinguishing real failures from a clean user cancellation.
  * Add one reusable top-level notification component with Windows no-activate/topmost behavior, available-work-area placement, persistent dismissal, and replacement by a newer run result.
  * Reuse Qt resource paths, Qt Multimedia, desktop services, and the existing Logs tab; add focused lifecycle-summary tests and static resource checks.

Implemented:
  * Added a run-scoped terminal-result tracker at the existing queue finish boundary. It records each planned job once, reports success only when all planned jobs succeeded, preserves a real job/start/worker failure through later queue work, ignores clean manual cancellation, and gives every new run its own identity.
  * Added one reusable frameless green/red popup that closely follows the supplied SVG geometry and palette, uses the real Utsure logo and mapped Zundamon PNG, supplies real output/count summaries and allowed actions, and replaces an older visible result instead of stacking.
  * Made Windows presentation independent of the main window's foreground/minimized state and non-activating through `WindowDoesNotAcceptFocus`, `WA_ShowWithoutActivating`, `WS_EX_NOACTIVATE`, `WM_MOUSEACTIVATE`, and `SetWindowPos(... SWP_NOACTIVATE)` while retaining global topmost behavior.
  * Positioned the popup against the preferred monitor's available geometry, kept it visible until explicit dismissal, stopped/deleted it during shutdown, and kept all construction, updates, actions, and one-shot Qt Multimedia playback on the GUI layer.
  * Registered both MP3s and both mascot PNGs under Qt resource prefixes, added resource/lifecycle coverage, and registered the new test target in the Windows CI build script.
  * Windows CI follow-up kept the required Japanese runtime resource aliases but changed the four repository-side source filenames to ASCII after Ninja replaced their Japanese dependency paths with `?` and failed to find them.

Validation:
  * Local compilation and CTest execution were not run because repository instructions reserve them for GitHub Actions; the available local caches also have `CMAKE_CXX_COMPILER-NOTFOUND` and no Qt 6 installation.
  * Static validation passed: `git diff --check`, Windows CI shell syntax, XML/resource existence checks for every `.qrc` entry, Unicode runtime-path searches, and audits confirming sound is triggered only by a new run id and no developer/source/executable-relative notification paths remain.
  * The first GitHub Actions build reached resource generation and exposed the non-ASCII Ninja dependency-path failure; the follow-up manifest now has ASCII-only physical paths while preserving the original `:/audio/...` and `:/images/...` API verified by the resource test.

### M55 Legacy Bitmap ownership diagnosis and decoration-rnd lifetime repair

Status: Implemented; awaiting GitHub Actions validation

Scope:
  * Continue the native `libass-9.dll` stability investigation from the diagnostic
    aligned-free capture rather than treating RGBA cleanup as the active failure.
  * Make aligned-allocation diagnostics correlate an invalid legacy `Bitmap`
    free with the most recent live or released allocation for the same
    `Bitmap` owner.
  * Repair two concrete stale-owner paths: shaped glyph-chain nodes freed
    without detaching their roots, and custom-decoration plus `\\rnd*`
    temporary legacy bitmap owners that outlive stack storage.
  * Add a focused repeat-render regression that exercises custom underline or
    strike decoration with randomized bitmap generation.

Implementation approach:
  * Keep the renderer diagnostic opt-in and fail-fast, but extend its report
    with owner-level allocation provenance so a future dump distinguishes a
    stale `Bitmap` object from a buffer-field overwrite.
  * Detach and release shaped glyph-chain nodes before renderer cleanup can
    walk them, and transfer decoration-local randomized bitmaps into
    explicitly owned combined-render storage until composition completes.
  * Preserve the normal Mangetsu `\\rnd*` rendering behavior and its legacy
    bitmap API; do not bypass either path as a workaround.

Validation:
  * Local compilation and test execution will not be run, per repository
    instructions; GitHub Actions will build and run the added regression.
  * Static validation will include `git diff --check`, lifecycle-path review,
    and targeted searches for all temporary legacy bitmap ownership releases.

Implemented:
  * Found the direct stale-object path behind the diagnostic: shaped glyph
    chains were freed while their root `next` pointers remained live; the
    immediately following renderer cleanup walked those freed nodes and could
    pass their reused `Bitmap::buffer` fields to `ass_free_bitmap()`.
  * Made shaper cleanup detach each root before releasing its chain and release
    chain-owned distorted bitmaps/outlines exactly once; renderer cleanup now
    only visits live root glyphs.
  * Moved temporary custom-decoration `\\rnd*` bitmaps out of stack-local
    glyph storage into combined-render ownership until composition finishes.
  * Added focused chain-detach and custom-decoration randomized-render
    regression coverage, plus owner-level live/released allocation provenance
    in the opt-in aligned-allocation diagnostic.

### M41 Subtitle renderer lifetime crash hardening

Status: Implemented; awaiting GitHub Actions validation

Scope:
  * Fix intermittent native crashes in libassmod/libass during subtitle burn-in by hardening renderer/session lifetime, image asset ownership, and render/cleanup synchronization.
  * Add crash-sidecar subtitle render state so future dumps identify renderer, track, thread, active render count, timestamp, event count, and registered image asset state.
  * Add a debug safety mode and focused repro support without changing normal encode output behavior.

Implementation approach:
  * Keep GUI and encode-job code thin; concentrate fixes in the core libassmod adapter, runtime subtitle options, crash context parsing, and existing repro/test support.
  * Preserve worker-local subtitle sessions for normal performance, while `UTSURE_SUBTITLE_SAFE_MODE=1` forces copied bitmap transfer, serialized subtitle workers, and global libassmod call serialization.
  * Treat libassmod image/tag assets as app-owned session data and keep them alive until the renderer, track, and library have been torn down after all active renders finish.

Implemented:
  * Replaced the subtitle session's atomic overlap flag with a mutex/condition-variable render guard that records active render count and prevents cleanup while `ass_render_frame_auto` or synchronous composition is in flight.
  * Follow-up changed the render guard to hold the per-session mutex from before `ass_render_frame_auto` until after returned image nodes have been copied/composited, making per-session rendering exclusive in normal mode.
  * Serialized libassmod setup, font, image registration, render, RGBA image free, tag-clear, and teardown calls when safe mode is enabled.
  * Kept decoded image asset RGBA buffers in the session through teardown, registered image tags from final session-owned `image_assets_` storage, and added assertions for valid dimensions, stride, and non-empty owned pixel storage.
  * Added lifecycle diagnostics for session creation, `ass_read_file` success, image asset registration, render start/end, renderer/track/library pointers, thread ids, event counts, and cleanup state.
  * Extended crash context JSON and runtime-log parsing with subtitle renderer pointers, render thread ids, active render count, start/end PTS, event count, image asset count/name/path, and cleanup-started state.
  * Added `UTSURE_LIBASSMOD_REPRO_REPEAT` support to the libassmod RGBA reproducer and wired normal/safe-mode repeat runs into CTest so a single renderer/session is reused repeatedly in CI.
  * Follow-up made crash parsing read the registered image asset path as the final lifecycle-log field so paths containing spaces or commas are preserved.
  * Follow-up split deterministic crash-context RSS parser assertions from final live snapshot assertions, because later sparse crash-context updates may refresh live Windows RSS values.
  * Follow-up split subtitle render lifecycle state updates from visible encode logging: lifecycle messages now feed crash-context callbacks separately, while normal UI logs stay clean unless `UTSURE_SUBTITLE_RENDER_TRACE=1` is set.
  * Follow-up throttled explicit subtitle render trace logging to the first five frames and then every 300 frames, with `UTSURE_SUBTITLE_RENDER_TRACE_FULL=1` reserved for deliberate per-frame trace spam.

Validation:
  * Local compile/CTest execution was not run because repository instructions reserve compiling/testing for GitHub Actions.
  * Static validation included `git diff --check` and targeted searches for stale subtitle session guard calls, raw ASS image pointer storage, crash-context subtitle fields, and lifecycle log visibility paths.

### M40 Batch import order and multi-select queue editing

Status: Implemented; awaiting GitHub Actions validation

Scope:
  * Add deterministic batch import planning for files/folders, including natural sorting and common episode/version detection.
  * Match `.ass`/`.ssa` sidecar subtitles by exact stem first, then unambiguous detected episode.
  * Store queue-order/import metadata on UI jobs and make automatic output naming consume queue order.
  * Enable multi-select queue behavior plus selected-row move/sort/remove actions.
  * Add focused tests for import planning, natural sort, episode detection, subtitle matching, and queue-order naming behavior.

Implementation approach:
  * Add a small app-side `batch_import_planner` helper instead of moving queue logic into `MainWindow`.
  * Keep the encode pipeline unchanged; only UI job metadata and output-name planning are touched.
  * Use `QTableWidget` extended row selection and internal move hooks, with explicit queue vector reordering after model row moves.
  * Keep batch editing conservative by applying user-triggered editor changes to selected queued/editable jobs without sharing settings objects.

Validation:
  * Local compile/CTest execution was not run because repository instructions reserve compiling/testing for GitHub Actions.
  * Static validation included `git diff --check` and targeted searches for stale drop-import helpers, queue selection mode, and new planner wiring.
  * Follow-up fixed Windows CI target wiring by adding `utsure_app_batch_import_planner_tests` to the explicit build list before CTest.
  * Follow-up restored GitHub Actions FFmpeg cache restore/save around the pinned FFmpeg build and made the FFmpeg build stamp include version, configure flags, toolchain id, and MSYS2 prefix.

### M39 Qt usability fixes

Status: Implemented; awaiting GitHub Actions validation

Scope:
  * Fix encode-time log views so appending output does not steal focus, force tab navigation, or reset user scroll position.
  * Keep read-only navigation available while an encode is preparing/running, locking only controls that mutate the active job/queue.
  * Persist last-used intro/outro clip paths and enabled state without clearing missing-file paths.
  * Fix automatic batch output naming so generated names are per source/job, preserve manual output overrides, and avoid collisions deterministically.

Implementation approach:
  * Keep GUI changes thin by centralizing encode-control locking in `MainWindow` refresh logic.
  * Use incremental `QPlainTextEdit` appends with scrollbar-state preservation instead of replacing whole log documents on every log line.
  * Extend `AppSettings` JSON with backward-compatible optional intro/outro fields.
  * Tighten `OutputNaming` behavior and tests for source-stem naming, stable sequence allocation, and collision suffixes.

Validation:
  * Local compile/CTest execution was not run because repository instructions reserve compiling/testing for GitHub Actions.
  * Static validation included `git diff --check` and targeted searches for stale folder-based naming expectations, broad encode-time disabling, and log focus/tab forcing.
