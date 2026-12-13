# FFmpeg Filter Hardsub Backend

Utsure keeps the internal libassmod subtitle renderer for debugging and future repair, but production hardsub encodes can opt into an FFmpeg-owned subtitle path:

```text
UTSURE_HARDSUB_BACKEND=ffmpeg_filter
```

This backend exists as a production workaround for nondeterministic crashes in Utsure's internal subtitle render/composite pipeline. When selected for a subtitle-enabled encode, Utsure remains the GUI and queue manager, while FFmpeg owns decode, scale/filter ordering, subtitle filtering/compositing, video encode, audio handling, and mux.

## FFmpeg Source

The Windows CI build can use either upstream FFmpeg or the Mangetsu-enabled fork:

```text
UTSURE_FFMPEG_SOURCE=upstream
UTSURE_FFMPEG_SOURCE=mangetsu
```

The Mangetsu mode is pinned to:

```text
Repo: https://github.com/amanosatosi/FFmpeg
Branch: 9.0
Commit: 4a1a02cf9489319871135710d4a8f98baf461608
Commit title: avfilter/subtitles: correct diagnostic newline escaping
```

The renderer itself is not pinned: every Windows build fetches the current `mangetsu` branch HEAD. FFmpeg cache and build identity include the resolved renderer SHA. The portable bundle retains the native libass-compatible DLL filename and records its revision in `mangetsu-commit.txt`. CI compares style metadata pixels against equivalent inline tags through both external-file filters.

The Mangetsu build enables FFmpeg's existing `ass` and `subtitles` filters with libassmod-backed Mangetsu options. It does not introduce new FFmpeg filter names.

## Runtime Behavior

The default remains:

```text
UTSURE_HARDSUB_BACKEND=internal
```

Set this before launching Utsure to force the FFmpeg filter backend:

```powershell
$env:UTSURE_HARDSUB_BACKEND = "ffmpeg_filter"
.\utsure.exe
```

For sidecar `.ass`/`.ssa` subtitles, Utsure generates an FFmpeg filtergraph using:

```bash
ass=filename='PATH_TO_SUBS.ass':mangetsu_rgba=auto:mangetsu_actor_colorcoding=auto
```

For a trimmed main source, the graph trims first, establishes the subtitle source/media clock as `PTS-STARTPTS+trim_start/TB`, renders the unchanged ASS script, and only then applies the final `PTS-STARTPTS` rebase for encoded output. This mirrors the internal renderer's `source_media_time = output_relative_time + trim_start` boundary and naturally preserves events already active at the trim point.

Embedded subtitle streams are not exposed in the current Utsure job model. When selected stream metadata is added, the intended FFmpeg form is:

```bash
subtitles=filename='INPUT.mkv':si=0:mangetsu_rgba=auto:mangetsu_actor_colorcoding=auto
```

If `ffmpeg_filter` is selected, Utsure must not silently fall back to the internal compositor. Missing or incompatible FFmpeg builds fail with a clear error.

## Smoke Tests

Check that the expected filters exist:

```bash
ffmpeg -filters | findstr /i "ass subtitles"
```

Check that Mangetsu options are exposed:

```bash
ffmpeg -hide_banner -h filter=ass
```

Manual sidecar encode:

```bash
ffmpeg -y -i input.mkv -vf "ass=filename='subs.ass':mangetsu_rgba=auto:mangetsu_actor_colorcoding=auto" -c:v libx265 -crf 18 output.mp4
```

Manual embedded-stream encode:

```bash
ffmpeg -y -i input.mkv -vf "subtitles=filename='input.mkv':si=0:mangetsu_rgba=auto:mangetsu_actor_colorcoding=auto" -c:v libx265 -crf 18 output.mp4
```

## Known Limitations

- The internal compositor remains available for debugging and development.
- The FFmpeg filter backend should be preferred for real production hardsub encodes while the internal crash is being repaired.
- Thumbnail pre-roll is rejected when `ffmpeg_filter` is forced because it currently depends on Utsure's internal subtitle renderer.
