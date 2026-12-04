# Video evidence analysis workflow

The repository includes `.github/workflows/analyze-video-evidence.yml` and
`.github/scripts/analyze_video.py` to turn runtime recordings into repeatable
visual and audio evidence. This is intended for menu, intro/ANM, renderer,
input and gameplay investigations. It does not modify game assets or runtime
code and does not add generated analysis files to Git.

## Run it manually

1. Open **Actions → analyze-video-evidence → Run workflow**.
2. Select the branch containing the video.
3. Enter a repository-relative path, such as `screenshots/intro anm.mp4`.
4. Keep the default settings for a normal investigation, then run the job.
5. Open the run summary and download the `video-analysis-<run>-<attempt>` artifact.

The workflow first syntax-checks the Python analyzer and runs it against a
small generated video containing both test imagery and audio. This catches
workflow/script regressions without needing commercial game assets. It also
runs automatically on a pull request that adds or changes supported video
evidence under `screenshots/`, analyzing each changed recording with the
default settings. Changes to the analyzer or workflow itself also trigger this smoke
validation. Documentation-only and ordinary C++-only pull requests do not
trigger this workflow.

Supported extensions are AVI, M4V, MKV, MOV, MP4, MPEG, MPG, WebM and WMV.
Video paths must be inside the checked-out repository.

## What the artifact contains

Each analyzed input gets its own directory, named with the video stem and a
short prefix of its SHA-256 hash. This keeps two different files with the same
name separate and makes it possible to identify exactly which source recording
was analyzed.

| Output | What it is useful for |
| --- | --- |
| `report.md` | Human-readable summary of the source, codec, resolution, frame rate, duration, extraction settings, audio streams and automated flags. |
| `ffprobe.json` | Complete FFprobe metadata used by the report. |
| `sample_frames/` | Lossless PNG captures at a regular time interval. The default interval is 0.5 seconds. |
| `scene_frames/` | Additional PNG captures at detected scene transitions. |
| `contact_sheets/` | Labeled JPEG overviews of sampled and scene-change frames, split into multiple sheets for long recordings. |
| `frame_metrics.csv` | Timestamp, dimensions, mean luma, luma spread, near-black pixel percentage, approximate unique-color count and frame SHA-256 for each extracted image. |
| `audio_mono_16k.wav` | First audio stream converted to mono 16 kHz PCM for convenient listening and timeline review. |
| `audio_levels.csv` | 100 ms RMS level, peak level and a conservative silence flag, aligned to the extracted audio timeline. |
| `tool_versions.txt` | FFmpeg, FFprobe, Pillow and Python versions for reproducibility. |

The report flags frames where mean luma is below 20 and at least 90% of pixels
have luma values 0–12. This is only a prompt to inspect a possible black-frame
problem. It can also flag intentional fades, black title cards or dark scenes;
it must never be treated as an automatic defect verdict.

## Choosing settings

Manual workflow inputs:

- `sample_interval`: seconds between regular captures, from 0.05 to 30. Use
  `0.1` or `0.05` when tracking fast transitions; `0.5` is a useful default
  for intros and menu recordings.
- `scene_threshold`: FFmpeg scene-change threshold from 0.01 to 0.99. Lower
  values detect more transitions and may also select subtle animation changes.
- `max_sample_frames`: cap on regular captures, from 1 to 1000. When a video
  is longer than the requested interval would allow, the tool increases the
  effective interval so it stays under this cap. Scene-change captures are
  additional and are not counted against the regular-sample cap.

A scene-change image is not necessarily the exact frame where a one-frame
artifact occurs. For suspected single-frame corruption, rerun with a very small
sample interval or use a dedicated frame-by-frame extraction on the downloaded
video. The workflow keeps source recordings unchanged.

## ANM-specific investigation guidance

For the Atomic `LOGO.ANM` intro, use this workflow to establish the visible
symptom and its time position, then compare it with the corresponding runtime
and source-level behavior. Inspect these dimensions separately:

1. **Frame decoding:** look for missing blocks, shifted rows, repeated tiles,
   garbage pixels, stale regions and corruption that persists into later frames.
2. **Palette handling:** inspect washed-out, swapped or posterized colors and
   compare fixed palette content. Original Duke3D ANM playback installs its
   palette for playback; it does not dynamically run the stored palette-cycle
   records.
3. **Frame timing:** compare video timestamps and repeated/held frames with the
   ANM record rate and the host playback clock. Video frame rate is not proof
   of the original ANM timing.
4. **Presentation:** check aspect ratio, scaling, centering, background fill,
   viewport changes and the first/last visible frames.
5. **Audio cues:** use the WAV and RMS CSV to locate cue timing, then listen to
   the extracted audio. Level changes do not identify a sound by themselves.

The source recording is not the original ANM. Encoding a recording to MP4 can
introduce chroma subsampling, compression artifacts, scaling, color-space
changes and frame-rate conversion. The extracted PNGs are lossless copies of
the decoded video frames, not recovered ANM palette indices. A 1:1 claim still
requires testing with user-owned registered/Atomic game data and comparing the
actual engine output against the original executable under matched conditions.

## Local use

Install FFmpeg, Python 3.12 and Pillow, then run from the repository root:

```sh
python .github/scripts/analyze_video.py \
  --video "screenshots/intro anm.mp4" \
  --interval 0.5 \
  --scene-threshold 0.12 \
  --max-frames 240 \
  --output video-analysis
```

Multiple `--video` arguments can be supplied in one run. The output directory
is generated locally and should not be committed. The workflow uploads it as a
14-day GitHub Actions artifact instead.

## Safety and limitations

- The script only reads files from the checked-out repository and rejects paths
  that resolve outside it.
- FFmpeg decoding is not a substitute for a decoder-specific ANM test. It
  analyzes the rendered recording supplied by the developer.
- Automatic scene and near-black detection are heuristics, not assertions of
  visual correctness.
- The audio analysis provides a waveform-level timeline, not speech/music
  recognition or proof that a particular Duke3D cue played.
- Analysis artifacts expire after 14 days. Download important reports and
  preserve only the relevant conclusions and hashes in the subsystem docs.
