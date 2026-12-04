#!/usr/bin/env python3
"""Build frame, scene, image-metric and audio diagnostics for a video in this repo."""

import argparse
import array
import csv
import hashlib
import json
import math
import re
import shutil
import subprocess
import sys
import wave
from pathlib import Path

import PIL
from PIL import Image, ImageDraw, ImageFont, ImageOps

ROOT = Path(__file__).resolve().parents[2]
EXTENSIONS = {".avi", ".m4v", ".mkv", ".mov", ".mp4", ".mpeg", ".mpg", ".webm", ".wmv"}


def command(args, capture=False):
    try:
        return subprocess.run(args, check=True, text=True,
                              stdout=subprocess.PIPE if capture else subprocess.DEVNULL,
                              stderr=subprocess.PIPE)
    except FileNotFoundError as error:
        raise RuntimeError(f"Required tool not found: {args[0]}") from error
    except subprocess.CalledProcessError as error:
        raise RuntimeError(f"Command failed: {' '.join(args)}\n{(error.stderr or '')[-3000:]}") from error


def sha256(path):
    digest = hashlib.sha256()
    with path.open("rb") as source:
        for chunk in iter(lambda: source.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def probe(path):
    raw = json.loads(command(["ffprobe", "-v", "error", "-count_frames", "-show_streams",
                              "-show_format", "-of", "json", str(path)], True).stdout)
    streams = raw.get("streams", [])
    videos = [item for item in streams if item.get("codec_type") == "video"]
    audios = [item for item in streams if item.get("codec_type") == "audio"]
    if not videos:
        raise RuntimeError("No video stream was found.")
    video = videos[0]
    duration = float(video.get("duration") or raw.get("format", {}).get("duration") or 0)
    if duration <= 0:
        raise RuntimeError("Could not read a valid video duration.")
    return raw, video, audios, duration


def extract(path, output, interval, threshold, limit, duration):
    samples_dir = output / "sample_frames"
    scenes_dir = output / "scene_frames"
    samples_dir.mkdir(parents=True, exist_ok=True)
    scenes_dir.mkdir(parents=True, exist_ok=True)
    interval = max(interval, duration / limit)
    command(["ffmpeg", "-hide_banner", "-loglevel", "error", "-i", str(path), "-map", "0:v:0",
             "-vf", f"fps=1/{interval:.6f}", "-frames:v", str(limit), "-vsync", "0",
             str(samples_dir / "sample_%04d.png")])
    scene_result = command(["ffmpeg", "-hide_banner", "-loglevel", "info", "-i", str(path),
                            "-map", "0:v:0", "-vf", f"select='gt(scene,{threshold:.4f})',showinfo",
                            "-vsync", "0", "-frames:v", "500", str(scenes_dir / "scene_%04d.png")], True)
    times = [float(item) for item in re.findall(r"pts_time:([0-9]+(?:\.[0-9]+)?)", scene_result.stderr)]
    sample_files = sorted(samples_dir.glob("sample_*.png"))
    scene_files = sorted(scenes_dir.glob("scene_*.png"))
    samples = [{"path": p, "kind": "sample", "time": i * interval} for i, p in enumerate(sample_files)]
    scenes = [{"path": p, "kind": "scene", "time": times[i] if i < len(times) else None}
              for i, p in enumerate(scene_files)]
    return samples, scenes, interval


def measure(frame):
    path = frame["path"]
    with Image.open(path) as source:
        image = source.convert("RGB")
        width, height = image.size
        histogram = image.convert("L").histogram()
        colors = image.getcolors(maxcolors=65536)
    unique_colors = len(colors) if colors is not None else ">65536"
    total = max(width * height, 1)
    mean = sum(i * n for i, n in enumerate(histogram)) / total
    deviation = math.sqrt(sum((i - mean) ** 2 * n for i, n in enumerate(histogram)) / total)
    dark = sum(histogram[:13]) / total * 100
    return {"kind": frame["kind"], "index": frame["index"],
            "time_seconds": "" if frame["time"] is None else f"{frame['time']:.3f}",
            "file": str(path.relative_to(frame["root"])), "width": width, "height": height,
            "mean_luma": f"{mean:.2f}", "luma_stddev": f"{deviation:.2f}",
            "near_black_percent": f"{dark:.2f}", "unique_colors": unique_colors, "sha256": sha256(path)}


def contact_sheets(frames, directory, label):
    if not frames:
        return []
    directory.mkdir(parents=True, exist_ok=True)
    try:
        font = ImageFont.truetype("DejaVuSans.ttf", 15)
    except OSError:
        font = ImageFont.load_default()
    outputs = []
    for sheet_number, offset in enumerate(range(0, len(frames), 30), 1):
        group = frames[offset:offset + 30]
        columns, tile_w, tile_h = 3, 360, 270
        sheet = Image.new("RGB", (columns * tile_w, math.ceil(len(group) / columns) * tile_h), "#202020")
        draw = ImageDraw.Draw(sheet)
        for position, frame in enumerate(group):
            x, y = (position % columns) * tile_w, (position // columns) * tile_h
            time = "time unknown" if frame["time"] is None else f"{frame['time']:.3f}s"
            draw.text((x + 8, y + 7), f"{label} {frame['index']:04d}  {time}", fill="white", font=font)
            with Image.open(frame["path"]) as image:
                thumb = ImageOps.contain(image.convert("RGB"), (tile_w - 16, tile_h - 48))
            sheet.paste(thumb, (x + (tile_w - thumb.width) // 2, y + 36 + (tile_h - 44 - thumb.height) // 2))
        target = directory / f"{label}_contact_{sheet_number:02d}.jpg"
        sheet.save(target, quality=92, optimize=True)
        outputs.append(target)
    return outputs


def analyze_audio(path, audios, output):
    if not audios:
        return []
    wav_path = output / "audio_mono_16k.wav"
    command(["ffmpeg", "-hide_banner", "-loglevel", "error", "-i", str(path), "-map", "0:a:0",
              "-vn", "-ac", "1", "-ar", "16000", "-c:a", "pcm_s16le", "-y", str(wav_path)])
    rows = []
    with wave.open(str(wav_path), "rb") as source:
        rate = source.getframerate()
        while raw := source.readframes(1600):
            values = array.array("h")
            values.frombytes(raw[:len(raw) // 2 * 2])
            if sys.byteorder != "little":
                values.byteswap()
            if not values:
                continue
            peak = max(abs(value) for value in values)
            rms = math.sqrt(sum(value * value for value in values) / len(values))
            db = 20 * math.log10(max(rms / 32768, 1e-8))
            start = len(rows) * 0.1
            rows.append({"start_seconds": f"{start:.3f}", "end_seconds": f"{start + len(values) / rate:0.3f}",
                         "rms_dbfs": f"{db:.2f}", "peak": peak,
                         "silence_below_minus_55dbfs": str(db < -55).lower()})
    fields = ["start_seconds", "end_seconds", "rms_dbfs", "peak", "silence_below_minus_55dbfs"]
    with (output / "audio_levels.csv").open("w", newline="", encoding="utf-8") as target:
        writer = csv.DictWriter(target, fieldnames=fields)
        writer.writeheader()
        writer.writerows(rows)
    return rows

def analyze(video_arg, output_root, interval, threshold, limit):
    path = (ROOT / video_arg).resolve()
    if not path.is_relative_to(ROOT):
        raise RuntimeError("Video path must remain inside the checked-out repository.")
    if not path.is_file() or path.suffix.lower() not in EXTENSIONS:
        raise RuntimeError(f"Missing or unsupported video file: {video_arg}")
    digest = sha256(path)
    output = output_root / f"{path.stem}-{digest[:8]}"
    if output.exists():
        shutil.rmtree(output)
    output.mkdir(parents=True, exist_ok=True)
    raw, video, audios, duration = probe(path)
    (output / "ffprobe.json").write_text(json.dumps(raw, indent=2), encoding="utf-8")
    samples, scenes, effective_interval = extract(path, output, interval, threshold, limit, duration)
    frames = samples + scenes
    for index, frame in enumerate(frames, 1):
        frame.update(index=index, root=output)
    metrics = [measure(frame) for frame in frames]
    fields = ["kind", "index", "time_seconds", "file", "width", "height", "mean_luma",
              "luma_stddev", "near_black_percent", "unique_colors", "sha256"]
    with (output / "frame_metrics.csv").open("w", newline="", encoding="utf-8") as target:
        writer = csv.DictWriter(target, fieldnames=fields)
        writer.writeheader()
        writer.writerows(metrics)
    sheets = contact_sheets(samples, output / "contact_sheets", "uniform")
    sheets += contact_sheets(scenes, output / "contact_sheets", "scene")
    audio_rows = analyze_audio(path, audios, output)
    versions = [command([tool, "-version"], True).stdout.splitlines()[0] for tool in ("ffmpeg", "ffprobe")]
    (output / "tool_versions.txt").write_text("\n".join(versions + [f"Pillow: {PIL.__version__}", f"Python: {sys.version.split()[0]}"]) + "\n", encoding="utf-8")
    black = [m for m in metrics if float(m["mean_luma"]) < 20 and float(m["near_black_percent"]) >= 90]
    report = [f"# Video analysis: {path.name}", "", "## Source", "",
              f"- Repository path: `{path.relative_to(ROOT).as_posix()}`", f"- SHA-256: `{digest}`",
              f"- File size: {path.stat().st_size:,} bytes", f"- Container: `{raw.get('format', {}).get('format_name', 'unknown')}`",
              f"- Duration: {duration:.3f} seconds", "", "## Video stream", "",
              f"- Codec/profile: `{video.get('codec_name', 'unknown')}` / `{video.get('profile', 'unknown')}`",
              f"- Resolution: **{video.get('width', '?')} × {video.get('height', '?')}**",
              f"- Pixel format: `{video.get('pix_fmt', 'unknown')}`; frame rate: `{video.get('avg_frame_rate', 'unknown')}`",
              f"- Decoded frame count: `{video.get('nb_read_frames', 'unknown')}`",
              f"- Color: range `{video.get('color_range', 'unknown')}`, space `{video.get('color_space', 'unknown')}`, transfer `{video.get('color_transfer', 'unknown')}`, primaries `{video.get('color_primaries', 'unknown')}`",
              "", "## Extracted evidence", "", f"- Uniform sampling interval: {effective_interval:.3f} seconds",
              f"- Scene-change threshold: {threshold:.3f}", f"- Uniform frames: {len(samples)}; scene-change frames: {len(scenes)} (capped at 500)",
              "- Frame metrics: [`frame_metrics.csv`](frame_metrics.csv)",
              "", "The PNGs are decoded video frames, not original ANM frames. Video encoding may already have changed scaling, palette, color space or frame timing.",
              "", "## Automated near-black screening", ""]
    if black:
        report.append(f"- **{len(black)} frame(s)** have mean luma below 20 and at least 90% of pixels at luma 0–12:")
        report += [f"  - `{row['file']}` at {row['time_seconds'] or 'unknown'} s — mean {row['mean_luma']}, near-black {row['near_black_percent']}%" for row in black[:20]]
    else:
        report.append("- No extracted frame met the near-black screening threshold.")
    report += ["", "This is only a heuristic. Intentional fades and dark scenes can also be flagged.", "", "## Contact sheets", ""]
    report += [f"- [`{p.relative_to(output).as_posix()}`]({p.relative_to(output).as_posix()})" for p in sheets] or ["- No contact sheets were produced."]
    report += ["", "## Audio", ""]
    if audios:
        audio = audios[0]
        report += [f"- Codec: `{audio.get('codec_name', 'unknown')}`; rate: `{audio.get('sample_rate', 'unknown')} Hz`; channels: `{audio.get('channels', 'unknown')}`",
                   "- Extracted first stream as [`audio_mono_16k.wav`](audio_mono_16k.wav)",
                   f"- 100 ms RMS/peak timeline: [`audio_levels.csv`](audio_levels.csv) ({len(audio_rows)} rows)"]
    else:
        report.append("- No audio stream found.")
    report += ["", "## Files and limits", "", "- Full FFprobe metadata: [`ffprobe.json`](ffprobe.json)",
               "- Tool versions: [`tool_versions.txt`](tool_versions.txt)",
               "- Uniform samples can miss brief glitches; use a smaller interval or frame-by-frame extraction for one-frame defects.",
               "- Scene and near-black detection are heuristics. Audio levels do not identify sounds or prove cue timing.",
               "- Video-derived PNGs cannot recover original ANM palette indices or information lost during video encoding.", ""]
    (output / "report.md").write_text("\n".join(report), encoding="utf-8")
    print(f"Analysis written to {output.relative_to(ROOT)}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--video", action="append", required=True, help="Repository-relative video path; repeat for multiple files.")
    parser.add_argument("--output", default="video-analysis")
    parser.add_argument("--interval", type=float, default=0.5)
    parser.add_argument("--scene-threshold", type=float, default=0.12)
    parser.add_argument("--max-frames", type=int, default=240)
    args = parser.parse_args()
    if not 0.05 <= args.interval <= 30 or not 0.01 <= args.scene_threshold <= 0.99 or not 1 <= args.max_frames <= 1000:
        parser.error("interval must be 0.05–30, scene threshold 0.01–0.99 and max frames 1–1000")
    output = (ROOT / args.output).resolve()
    if not output.is_relative_to(ROOT):
        parser.error("Output directory must stay inside the repository.")
    try:
        for video in args.video:
            analyze(video, output, args.interval, args.scene_threshold, args.max_frames)
    except (RuntimeError, OSError, ValueError, json.JSONDecodeError) as error:
        print(f"Video analysis failed: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
