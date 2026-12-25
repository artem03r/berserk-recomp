#!/usr/bin/env python3
"""Automated headless/windowed soak sweep for Sword of the Berserk: Guts' Rage (USA, T-36805N V1.000).

Runs berserk-recomp.exe unthrottled across attract demo loop, Stage 1 at 4 orbit
angles (16:9 and true 21:9 3440:1440), 6x internal resolution OIT stress check,
and Pause/VMU save persistence check. Parses each log for traps, unmapped memory
accesses, refused ch2/G2 DMAs, failed textures, AICA audio health, camera/PVS
telemetry, and untranslated indirect call targets, and writes a markdown summary
report plus PNG screenshots.

Clean-room: contains zero hardcoded local user paths or disc data.
"""
from __future__ import annotations

import argparse
import array
import glob
import math
import os
import re
import subprocess
import sys
import wave
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

STAGE1_PRESS = (
    "start@800,start@1100,a@1300,start@1500,a@1700,start@1900,start@2100,a@2300,start@2500"
)

DEFAULT_SCENARIOS = [
    {
        "name": "attract_extended",
        "desc": "Extended attract demo loop (title + attract demo camera & audio)",
        "aspect": "16:9",
        "scale": 2,
        "max_frames": 6000,
        "press": "",
        "shots": "1150,2800,5200",
        "env": {},
        "sets": ["hud_layout=center"],
    },
    {
        "name": "stage1_orbit_0",
        "desc": "Stage 1 baseline (yaw 0, 16:9, center HUD)",
        "aspect": "16:9",
        "scale": 2,
        "max_frames": 3200,
        "press": STAGE1_PRESS,
        "shots": "2900",
        "env": {"BERSERK_TEST_YAW_DEG": "0"},
        "sets": ["hud_layout=center"],
    },
    {
        "name": "stage1_orbit_90",
        "desc": "Stage 1 orbit +90 (culler/PVS bypass & HUD check)",
        "aspect": "16:9",
        "scale": 2,
        "max_frames": 3200,
        "press": STAGE1_PRESS,
        "shots": "2900",
        "env": {"BERSERK_TEST_YAW_DEG": "90"},
        "sets": ["hud_layout=center"],
    },
    {
        "name": "stage1_orbit_270",
        "desc": "Stage 1 orbit -90/270 (culler/PVS bypass check)",
        "aspect": "16:9",
        "scale": 2,
        "max_frames": 3200,
        "press": STAGE1_PRESS,
        "shots": "2900",
        "env": {"BERSERK_TEST_YAW_DEG": "270"},
        "sets": ["hud_layout=center"],
    },
    {
        "name": "stage1_21x9_180",
        "desc": "Stage 1 true 21:9 ultrawide (3440:1440) + yaw 180",
        "aspect": "3440:1440",
        "scale": 2,
        "max_frames": 3200,
        "press": STAGE1_PRESS,
        "shots": "2900",
        "env": {"BERSERK_TEST_YAW_DEG": "180"},
        "sets": ["hud_layout=center"],
    },
    {
        "name": "stage1_edges_21x9",
        "desc": "Stage 1 true 21:9 ultrawide (3440:1440) hud_layout=edges check",
        "aspect": "3440:1440",
        "scale": 2,
        "max_frames": 3200,
        "press": STAGE1_PRESS,
        "shots": "2900",
        "env": {"BERSERK_TEST_YAW_DEG": "0"},
        "sets": ["hud_layout=edges"],
    },
    {
        "name": "scale6_oit",
        "desc": "6x internal resolution OIT node-pool stress check (title + Stage 1)",
        "aspect": "16:9",
        "scale": 6,
        "max_frames": 3000,
        "press": STAGE1_PRESS,
        "shots": "1050,2900",
        "env": {"BERSERK_TEST_YAW_DEG": "0"},
        "sets": ["hud_layout=center"],
    },
    {
        "name": "menu_pause_vmu",
        "desc": "Stage 1 Pause overlay & VMU persistence check",
        "aspect": "16:9",
        "scale": 2,
        "max_frames": 3100,
        "press": STAGE1_PRESS + ",start@2800",
        "shots": "2880",
        "env": {},
        "sets": ["hud_layout=center"],
    },
]


def analyze_wav(wav_path: Path) -> dict:
    if not wav_path.is_file() or wav_path.stat().st_size < 44:
        return {
            "ok": False,
            "dur_s": 0.0,
            "peak_db": -99.0,
            "rms_db": -99.0,
            "dropouts": 0,
            "clicks": 0,
            "stuck_blocks": 0,
            "clip_pct": 0.0,
        }
    with wave.open(str(wav_path), "rb") as wf:
        ch = wf.getnchannels()
        sr = wf.getframerate()
        sw = wf.getsampwidth()
        nframes = wf.getnframes()
        raw = wf.readframes(nframes)
    if sw != 2 or nframes == 0:
        return {
            "ok": False,
            "dur_s": 0.0,
            "peak_db": -99.0,
            "rms_db": -99.0,
            "dropouts": 0,
            "clicks": 0,
            "stuck_blocks": 0,
            "clip_pct": 0.0,
        }
    samples = array.array("h")
    samples.frombytes(raw)
    if sys.byteorder != "little":
        samples.byteswap()
    total = len(samples)
    peak = 0
    sum_sq = 0.0
    clips = 0
    first_active = -1
    last_active = -1
    for i, s in enumerate(samples):
        a = -s if s < 0 else s
        if a > peak:
            peak = a
        if a >= 32767:
            clips += 1
        sum_sq += float(s) * float(s)
        if a > 0:
            if first_active < 0:
                first_active = i // ch
            last_active = i // ch
    rms = math.sqrt(sum_sq / total) if total else 0.0
    peak_db = 20.0 * math.log10(peak / 32768.0) if peak > 0 else -99.0
    rms_db = 20.0 * math.log10(rms / 32768.0) if rms > 0 else -99.0
    clip_pct = 100.0 * clips / total if total else 0.0

    # Mid-stream silence dropouts: all-zero runs > 25 ms between first & last active frame.
    dropouts = 0
    dropout_thresh = max(1, int(sr * 0.025))
    if first_active >= 0 and last_active > first_active:
        zero_run = 0
        for fi in range(first_active, last_active + 1):
            base = fi * ch
            if samples[base] == 0 and (ch == 1 or samples[base + 1] == 0):
                zero_run += 1
            else:
                if zero_run > dropout_thresh:
                    dropouts += 1
                zero_run = 0

    # Sharp clicks/pops: |s[n] - s[n-1]| > 16000 with surrounding 32-sample RMS < 4000.
    clicks = 0
    win = 32
    n_c = total // ch
    for c_idx in range(ch):
        for i in range(win, n_c - win):
            idx = i * ch + c_idx
            diff = abs(samples[idx] - samples[idx - ch])
            if diff > 16000:
                sq = 0.0
                for j in range(i - win, i):
                    v = samples[j * ch + c_idx]
                    sq += float(v) * float(v)
                local_rms = math.sqrt(sq / win)
                if local_rms < 4000.0:
                    clicks += 1

    # Stuck/faulty BGM loop blocks: consecutive identical 2048-frame non-silent PCM blocks.
    stuck_blocks = 0
    blk_frames = 2048
    blk_bytes = blk_frames * ch * sw
    prev_blk = None
    zero_blk = b"\x00" * blk_bytes
    for off in range(0, len(raw) - blk_bytes + 1, blk_bytes):
        blk = raw[off : off + blk_bytes]
        if blk != zero_blk and blk == prev_blk:
            stuck_blocks += 1
        prev_blk = blk

    return {
        "ok": True,
        "dur_s": nframes / float(sr),
        "peak_db": peak_db,
        "rms_db": rms_db,
        "dropouts": dropouts,
        "clicks": clicks,
        "stuck_blocks": stuck_blocks,
        "clip_pct": clip_pct,
    }


def parse_log(text: str) -> dict:
    def find_int(pat: str) -> str:
        m = re.search(pat, text)
        return m.group(1) if m else "?"

    traps = find_int(r"traps:\s*(\d+)")
    unmapped = find_int(r"unmapped memory accesses:\s*(\d+)")
    refused_ch2 = find_int(r"ch2 DMA:.*?(\d+)\s*refused")
    refused_g2 = find_int(r"G2 DMA:.*?(\d+)\s*refused")
    key_ons = find_int(r"mixer:\s*(\d+)\s*key-ons")
    nonzero = find_int(r"(\d+)\s+of\s+\d+\s+samples non-zero")
    rt = find_int(r"\(([0-9.]+x real time)\)")
    tex_fail = find_int(r"textures.*?(\d+)\s+failed") if "textures" in text else "0"
    untrans = re.findall(r"^(0x[0-9a-fA-F]+)\s+r\d+\s+x(\d+)", text, re.M)
    cam_paths = sorted(set(re.findall(r"path=(\d+)@", text)))
    pvs_hits = re.findall(r"pvs=(\d+)", text)
    max_pvs = pvs_hits[-1] if pvs_hits else "0"
    vmu_writes = find_int(r"memory card:.*?(\d+)\s+block writes")
    crash = bool(re.search(r"crash:|exception 0x", text, re.I))
    return {
        "traps": traps,
        "unmapped": unmapped,
        "refused_ch2": refused_ch2,
        "refused_g2": refused_g2,
        "key_ons": key_ons,
        "nonzero": nonzero,
        "rt": rt,
        "tex_fail": tex_fail,
        "untrans": untrans,
        "cam_paths": cam_paths,
        "max_pvs": max_pvs,
        "vmu_writes": vmu_writes,
        "crash": crash,
    }


def convert_ppms(run_dir: Path) -> list[str]:
    outs: list[str] = []
    try:
        from PIL import Image
    except ImportError:
        return outs
    for ppm in sorted(glob.glob(str(run_dir / "screenshot-*.ppm"))):
        png = ppm[:-4] + ".png"
        Image.open(ppm).save(png)
        Path(ppm).unlink(missing_ok=True)
        outs.append(png)
    return outs


def main() -> int:
    ap = argparse.ArgumentParser(
        description="Automated soak sweep for Sword of the Berserk: Guts' Rage."
    )
    ap.add_argument("--exe", default=str(ROOT / "build" / "game" / "berserk-recomp.exe"))
    ap.add_argument("--config", default=str(ROOT / "game" / "berserk.toml"))
    ap.add_argument("--disc", required=True, help="Path to USA Berserk (.cue/.gdi/.chd)")
    ap.add_argument("--out-dir", required=True, help="Directory for logs, temp VMU, and screenshots")
    ap.add_argument("--only", default="", help="Comma-separated scenario names to run")
    ap.add_argument("--extra-path", default="", help="Extra PATH entries (e.g. Vulkan bin dir)")
    ap.add_argument("--suggest-config", action="store_true", help="Emit --suggest-config TOML per run")
    args = ap.parse_args()

    out_dir = Path(args.out_dir)
    out_dir.mkdir(parents=True, exist_ok=True)
    only_set = {s.strip() for s in args.only.split(",") if s.strip()}

    scenarios = [s for s in DEFAULT_SCENARIOS if not only_set or s["name"] in only_set]
    if not scenarios:
        print("No matching scenarios.", file=sys.stderr)
        return 2

    rows = []
    all_untrans: dict[str, int] = {}

    for sc in scenarios:
        name = sc["name"]
        run_dir = out_dir / name
        run_dir.mkdir(parents=True, exist_ok=True)
        env = os.environ.copy()
        if args.extra_path:
            env["PATH"] = args.extra_path + os.pathsep + env.get("PATH", "")
        env["BERSERK_DEBUG_CAM"] = "1"
        for k, v in sc["env"].items():
            env[k] = v

        vmu_path = run_dir / "vmu.bin"
        vmu_path.unlink(missing_ok=True)
        wav_path = run_dir / "audio.wav"
        cmd = [
            args.exe,
            "--config",
            args.config,
            "--disc",
            args.disc,
            "--vmu",
            str(vmu_path),
            "--settings",
            str(run_dir / "settings.ini"),
            "--wav",
            str(wav_path),
            "--no-launcher",
            "--window",
            "--no-audio",
            "--unthrottled",
            "--scale",
            str(sc["scale"]),
            "--aspect",
            sc["aspect"],
            "--max-frames",
            str(sc["max_frames"]),
            "--screenshot-at",
            sc["shots"],
        ]
        if args.suggest_config:
            cmd += ["--suggest-config", str(run_dir / "suggest.toml")]
        if sc["press"]:
            cmd += ["--press", sc["press"]]
        for kv in sc["sets"]:
            cmd += ["--set", kv]

        print(f"[soak] Running {name}: {sc['desc']} ...", flush=True)
        proc = subprocess.run(
            cmd,
            cwd=str(run_dir),
            env=env,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=True,
            errors="replace",
            timeout=300,
        )
        (run_dir / "log.txt").write_text(proc.stdout, encoding="utf-8")
        info = parse_log(proc.stdout)
        audio = analyze_wav(wav_path)
        wav_path.unlink(missing_ok=True)
        info["audio"] = audio
        info["vmu_size"] = vmu_path.stat().st_size if vmu_path.is_file() else 0
        pngs = convert_ppms(run_dir)
        for addr, cnt in info["untrans"]:
            all_untrans[addr.lower()] = all_untrans.get(addr.lower(), 0) + int(cnt)
        rows.append((name, proc.returncode, info, pngs))
        print(
            f"  -> exit={proc.returncode} crash={info['crash']} rt={info['rt']} "
            f"traps={info['traps']} unmapped={info['unmapped']} "
            f"dma={info['refused_ch2']}/{info['refused_g2']} tex_fail={info['tex_fail']} "
            f"paths={info['cam_paths']} pvs={info['max_pvs']} vmu={info['vmu_size']}B "
            f"keyons={info['key_ons']} audio(dur={audio['dur_s']:.1f}s peak={audio['peak_db']:.1f}dB "
            f"rms={audio['rms_db']:.1f}dB drops={audio['dropouts']} clicks={audio['clicks']} "
            f"stuck={audio['stuck_blocks']} clip={audio['clip_pct']:.3f}%) "
            f"shots={len(pngs)}",
            flush=True,
        )

    lines = [
        "# Berserk Automated Soak Summary",
        "",
        "| Scenario | Exit | RT | Traps | Unmapped | Refused ch2/G2 | Tex Fail | Paths | PVS Hits | Key-ons | Audio (drop/clk/stuck/clip% / RMS) | Untranslated |",
        "|---|---:|---:|---:|---:|---:|---:|---|---:|---:|---|---|",
    ]
    for name, rc, info, _ in rows:
        ut = ", ".join(f"{a}x{c}" for a, c in info["untrans"]) or "none"
        au = info["audio"]
        au_s = (
            f"{au['dropouts']}/{au['clicks']}/{au['stuck_blocks']}/{au['clip_pct']:.3f}% ({au['rms_db']:.1f}dB)"
            if au["ok"]
            else "n/a"
        )
        lines.append(
            f"| `{name}` | {rc} | {info['rt']} | {info['traps']} | {info['unmapped']} | "
            f"{info['refused_ch2']}/{info['refused_g2']} | {info['tex_fail']} | "
            f"{','.join(info['cam_paths']) or '-'} | {info['max_pvs']} | {info['key_ons']} | "
            f"{au_s} | {ut} |"
        )
    lines += [
        "",
        f"## Aggregate Untranslated Call Targets: `{all_untrans}`",
    ]
    summary_path = out_dir / "summary.md"
    summary_path.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"[soak] Summary written to {summary_path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
