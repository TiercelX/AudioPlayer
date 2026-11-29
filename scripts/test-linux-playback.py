#!/usr/bin/env python3
"""Check playback through an isolated ALSA file PCM without an audio device."""

import argparse
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import wave


def write_fixture(path, sample_width, frames):
    peak = 1 << (sample_width * 8 - 3)
    samples = (peak, -peak, 0, peak // 2)
    period = b"".join(sample.to_bytes(sample_width, "little", signed=True) * 2
                      for sample in samples)
    pcm = period * (frames // len(samples))

    with wave.open(str(path), "wb") as output:
        output.setparams((2, sample_width, 48000, 0, "NONE", "not compressed"))
        output.writeframes(pcm)
    return pcm


def file_pcm_configuration(raw_file):
    return f'''pcm.null {{
    type null
}}
pcm.!default {{
    type file
    slave.pcm "null"
    file {json.dumps(str(raw_file))}
    format "raw"
}}
'''


def run_player(app, source, case_dir, alsa_config, environment, *options):
    config = case_dir / "alsa.conf"
    config.write_text(alsa_config, encoding="utf-8")
    report_file = case_dir / "report.json"

    with (case_dir / "stderr.log").open("w", encoding="utf-8") as stderr:
        subprocess.run(
            [app, "--quit-after-ms", "1500", "--report-file", report_file, *options, source],
            env={**environment, "ALSA_CONFIG_PATH": str(config),
                 "AUDIOPLAYER_LOG_DIR": str(case_dir / "logs")},
            stdout=subprocess.DEVNULL, stderr=stderr, timeout=15, check=True,
        )

    report = json.loads(report_file.read_text(encoding="utf-8"))
    log = Path(report["textLogFile"]).read_text(encoding="utf-8")
    return report, log


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("app", type=Path)
    parser.add_argument("audio_core", type=Path)
    parser.add_argument("output_dir", type=Path)
    args = parser.parse_args()

    args.output_dir.mkdir(parents=True, exist_ok=True)
    output = Path(tempfile.mkdtemp(prefix="run-", dir=args.output_dir.resolve()))
    print(f"Linux playback evidence: {output}", flush=True)
    core = args.audio_core.resolve()
    environment = {
        **os.environ,
        "QT_QPA_PLATFORM": "offscreen",
        "XDG_CONFIG_HOME": str(output / "config"),
        "XDG_CACHE_HOME": str(output / "cache"),
        "AUDIOPLAYER_FFMPEG_PATH": str(core / "bin/ffmpeg"),
        "AUDIOPLAYER_FFPROBE_PATH": str(core / "bin/ffprobe"),
    }
    environment.pop("AUDIOPLAYER_LOG_FILE", None)
    environment.pop("AUDIOPLAYER_CACHE_DIR", None)
    app = args.app.resolve()

    for name, sample_width, frames in [
        ("short-8bit", 1, 2400), ("short-16bit", 2, 2400), ("packed-24bit", 3, 48000),
    ]:
        case_dir = output / name
        case_dir.mkdir()
        source = case_dir / "test audio.wav"
        expected = write_fixture(source, sample_width, frames)
        raw_file = case_dir / "submitted.raw"
        config = file_pcm_configuration(raw_file)
        report, log = run_player(app, source, case_dir, config, environment)
        if not report["playbackStarted"] or "libavSeek seekTo" not in log:
            raise RuntimeError(f"{name}: playback did not start through libav")
        if log.count("finalizePlayback") != 1 or "errorReceived" in log:
            raise RuntimeError(f"{name}: playback did not finish cleanly")
        if raw_file.read_bytes() != expected:
            raise RuntimeError(f"{name}: submitted PCM differs from the fixture")
        print(f"{name}: PASS")

    case_dir = output / "unavailable-output"
    case_dir.mkdir()
    source = output / "short-16bit" / "test audio.wav"
    config = 'pcm.!default { type hw; card 99; }\n'
    report, log = run_player(app, source, case_dir, config, environment)
    if (report["playbackStarted"] or report["result"] != "FAIL"
            or not report["backendErrorsOccurred"]
            or "openDevice failed device=default" not in log):
        raise RuntimeError("unavailable-output: the device-open error was not reported")
    print("unavailable-output: PASS")

    case_dir = output / "invalid-audio"
    case_dir.mkdir()
    source = case_dir / "invalid.wav"
    source.write_text("not a WAV file", encoding="ascii")
    config = 'pcm.!default { type null; }\n'
    report, log = run_player(app, source, case_dir, config, environment)
    if report["result"] != "FAIL" or not report["backendErrorsOccurred"] or "finalizePlayback" in log:
        raise RuntimeError("invalid-audio: the decode error was not reported")
    print("invalid-audio: PASS")

    case_dir = output / "headless-cli"
    case_dir.mkdir()
    source = output / "short-16bit" / "test audio.wav"
    raw_file = case_dir / "submitted.raw"
    cli_config = case_dir / "alsa.conf"
    gui_pcm = output / "short-16bit" / "submitted.raw"
    cli_config.write_text(file_pcm_configuration(raw_file), encoding="utf-8")
    cli_environment = {**environment, "ALSA_CONFIG_PATH": str(cli_config),
                       "AUDIOPLAYER_LOG_DIR": str(case_dir / "logs")}
    for name in ("DISPLAY", "WAYLAND_DISPLAY", "QT_QPA_PLATFORM"):
        cli_environment.pop(name, None)
    with (case_dir / "terminal.log").open("w", encoding="utf-8") as log:
        subprocess.run([app, "--cli", source], env=cli_environment,
                       stdin=subprocess.DEVNULL, stdout=log, stderr=subprocess.STDOUT,
                       timeout=15, check=True)
    if "Finished" not in (case_dir / "terminal.log").read_text(encoding="utf-8").splitlines():
        raise RuntimeError("headless-cli: playback did not finish")
    if raw_file.read_bytes() != gui_pcm.read_bytes():
        raise RuntimeError("headless-cli: submitted PCM differs from the fixture")
    print("headless-cli: PASS")

    case_dir = output / "native-output-selection"
    case_dir.mkdir()
    config = '''pcm.hw {
    @args [ CARD ]
    @args.CARD { type string }
    type null
}
namehint.pcm {
    virtual "hw:Virtual|AudioPlayer virtual exclusive output"
}
'''
    config_file = case_dir / "alsa.conf"
    config_file.write_text(config, encoding="utf-8")
    inventory_file = case_dir / "output devices.json"
    inventory_env = {**environment, "ALSA_CONFIG_PATH": str(config_file),
                     "AUDIOPLAYER_LOG_DIR": str(case_dir / "inventory-logs")}
    subprocess.run([app, "--output-devices-json", inventory_file],
                   env=inventory_env, timeout=15, check=True)
    inventory = json.loads(inventory_file.read_text(encoding="utf-8"))
    devices = inventory["alsa"]
    if (inventory["schemaVersion"] != 1 or inventory["defaultAlsaIndex"] != -1
            or len(devices) != 1 or devices[0]["idHex"] != b"hw:Virtual".hex()
            or devices[0]["index"] != 0 or devices[0]["transport"] != "ALSA-hw"):
        raise RuntimeError("native-output-selection: ALSA inventory differs from the fixture")

    report, log = run_player(app, source, case_dir, config, environment,
                             "--output-device-index", str(devices[0]["index"]), "--exclusive-mode")
    if (not report["playbackStarted"] or "openDevice success device=hw:Virtual exclusive=1" not in log
            or "formatNegotiated rate=48000 channels=2 format=16 exclusive=1" not in log
            or log.count("finalizePlayback") != 1 or "errorReceived" in log):
        raise RuntimeError("native-output-selection: selected ALSA PCM did not finish in exclusive mode")
    print("native-output-selection: PASS")

    for name, plugin, opened_device, exclusive in (
        ("exclusive-compatible-format", "lfloat", "hw:0", True),
        ("exclusive-format-fallback", "adpcm", "plughw:0", False),
        ("exclusive-default-fallback", "adpcm", "default", False),
    ):
        case_dir = output / name
        case_dir.mkdir()
        config = f'''pcm.null {{ type null; }}
pcm.hw {{
    @args [ CARD ]
    @args.CARD {{ type string }}
    type {plugin}
    slave {{ pcm "null"; format S16_LE; }}
}}
'''
        if opened_device == "default":
            config += "pcm.!default { type null; }\n"
        else:
            config += """pcm.plughw {
    @args [ CARD ]
    @args.CARD { type string }
    type null
}
"""
        report, log = run_player(app, source, case_dir, config, environment, "--exclusive-mode")
        expected_bits = 32 if exclusive else 16
        negotiated = f"formatNegotiated rate=48000 channels=2 format={expected_bits} exclusive={int(exclusive)}"
        if (not report["playbackStarted"] or negotiated not in log
                or f"openDevice success device={opened_device} exclusive={int(exclusive)}" not in log
                or log.count("finalizePlayback") != 1 or "errorReceived" in log):
            raise RuntimeError(f"{name}: expected ALSA format or output path was not used")
        if not exclusive and "formatNegotiationFailed device=hw:0 exclusive=1" not in log:
            raise RuntimeError(f"{name}: direct PCM did not reject the available linear PCM formats")
        if opened_device == "default" and "openDevice failed device=plughw:0" not in log:
            raise RuntimeError(f"{name}: compatibility PCM was not tried before default")
        print(f"{name}: PASS")


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, KeyError, RuntimeError, subprocess.SubprocessError) as error:
        print(f"Linux playback smoke: FAIL ({error})", file=sys.stderr)
        sys.exit(1)
