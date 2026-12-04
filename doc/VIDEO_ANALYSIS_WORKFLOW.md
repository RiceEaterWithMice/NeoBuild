# Video evidence analysis workflow

The repository includes `.github/workflows/analyze-video-evidence.yml` and
`.github/scripts/analyze_video.py` to create a clear visual exhibit from a
runtime recording. The primary output is an annotated replay plus a
timestamped, chronological storyboard. The goal is to let a reviewer see the
problematic sequence and its transitions immediately; codec details and image
metrics are supporting evidence, not the main presentation.

For the current Atomic intro investigation, the showcase is labeled
**Nuke logo -> 3D Realms -> title card intro**. It presents the complete
recorded sequence in order so the transition between those stages can be
reviewed as a visual progression.

## Run it manually

1. Open **Actions → analyze-video-evidence → Run workflow**.
2. Select the branch containing the video.
3. Enter a repository-relative path, such as `screenshots/intro anm.mp4`.
4. Keep the default settings for this intro investigation, then run the job.
5. Open the run summary and download the `video-analysis-<run>-<attempt>` artifact.
6. Open `sequence_preview.mp4` to watch the labeled sequence, or
   `sequence_storyboard.jpg` to scan the entire transition at once.

The workflow first syntax-checks the Python analyzer and runs it against a
small generated video containing both test imagery and audio. This catches
workflow/script regressions without needing commercial game assets. It then
creates the real visual showcase when a PR adds or changes supported video
evidence under `screenshots/`. When the analyzer or workflow itself changes,
it also runs the showcase against the existing
`screenshots/intro anm.mp4` recording, so the tool change is accompanied by a
real output artifact. Documentation-only and ordinary C++-only pull requests
do not trigger this workflow.

Supported extensions are AVI, M4V, MKV, MOV, MP4, MPEG, MPG, WebM and WMV.
Video paths must be inside the checked-out repository.

## What the artifact contains

Each analyzed input gets its own directory, named with the video stem and a
short prefix of its SHA-256 hash. This keeps two different files with the same
name separate and makes it possible to identify exactly which source recording
was analyzed.

| Output | What it is useful for |
| --- | --- |
| `sequence_preview.mp4` | The complete recording with a visible **Nuke logo -> 3D Realms -> title card intro** banner. The video is scaled down for easy sharing and retains its first audio stream. |
| `sequence_storyboard.jpg` | One chronological overview of the intro, with a timestamp on every sampled frame. This is the first image to inspect when identifying where a transition goes wrong. |
| `showcase_frames/` | PNG source frames used to assemble the storyboard. |
| `report.md` | Short visual-showcase summary first, followed by optional recording/codec details and links to supporting evidence. |
| `sample_frames/` | Additional PNG captures at the configurable uniform interval. |
| `scene_frames/` | Additional PNG captures at detected scene transitions. |
| `contact_sheets/` | Supporting JPEG overviews of regular and scene-change samples. |
| `frame_metrics.csv` | Optional timestamp, dimensions, mean luma, luma spread, near-black pixel percentage, approximate unique-color count and frame SHA-256 for each diagnostic frame. |
| `audio_mono_16k.wav` | First audio stream converted to mono 16 kHz PCM for convenient listening. |
| `audio_levels.csv` | Supporting 100 ms RMS/peak timeline; useful for locating audio events, not identifying their sound. |
| `ffprobe.json` and `tool_versions.txt` | Recording metadata and tool versions for reproducibility. |

The report flags frames where mean luma is below 20 and at least 90% of pixels
have luma values 0–12. This is only a prompt to inspect a possible black-frame
problem. It can also flag intentional fades, black title cards or dark scenes;
it must never be treated as an automatic defect verdict.

## Choosing settings

Manual workflow inputs:

- `showcase_interval`: seconds between storyboard frames, from 0.05 to 2.
  The default 0.25-second interval gives a dense view of the intro progression.
  The interval is automatically increased if needed to respect the frame cap.
- `showcase_title`: label overlaid on the replay and storyboard. The default
  names the three stages under investigation.
- `max_showcase_frames`: maximum storyboard frames, from 1 to 1000.
- `sample_interval`, `scene_threshold` and `max_sample_frames`: optional
  supporting forensic captures. These do not change the main replay.

A scene-change image is not necessarily the exact frame where a one-frame
artifact occurs. For suspected single-frame corruption, rerun with a very small
sample interval or use a dedicated frame-by-frame extraction on the downloaded
video. The workflow keeps source recordings unchanged.

## ANM-specific investigation guidance

For the Atomic `LOGO.ANM` intro, start with the replay and storyboard. Follow
the intended progression in order: Nuke logo, 3D Realms logo, then the title
card intro. Note the timestamp and the first frame where the output stops
matching that progression. The storyboard is intended to make the transition
and any blank, corrupted or unexpectedly repeated frames easy to point out.

Use the following supporting details only after the visual sequence has been
identified:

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
  --showcase-title "Nuke logo -> 3D Realms -> title card intro" \
  --showcase-interval 0.25 \
  --max-showcase-frames 160 \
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
