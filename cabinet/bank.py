#!/usr/bin/env python3
"""Verify a Kilix arcade art and audio bank, or rebuild its manifests."""
from hashlib import sha256
from pathlib import Path
import argparse
import json
import re
import struct
import sys
import wave

ROOT = Path(__file__).resolve().parents[1]
ROSTER = re.findall(r'\{"([a-z]+)", "', (ROOT / "cabinet/cast.c").read_text())


def atlas(assets, name, game, sheets):
    path = Path("art", name + ".png")
    data = (assets / path).read_bytes()
    if data[:8] != b"\x89PNG\r\n\x1a\n" or data[12:16] != b"IHDR":
        raise ValueError(f"{path} is not a PNG")
    width, height, depth, color = struct.unpack(">IIBB", data[16:26])
    size = (1216, 960) if name in sheets else (1024, 342 if game == "wrestling" else 576)
    if name == "title":
        size = (960, 540)
    if name == "logo":
        size = (800, 381 if game == "fighter" else 400)
    extra = name in ("referee", "kit")
    if extra:
        size = (608, 480)
    alpha = name in sheets or name == "logo" or extra
    if (width, height) != size or depth != 8 or color != (6 if alpha else 2):
        raise ValueError(f"{path} must be {size} 8-bit RGB{'A' if alpha else ''}")
    n = 4 if name in sheets else 2 if extra else 1
    return dict(id=name, path=path.as_posix(), sha256=sha256(data).hexdigest(),
                alpha_required=alpha, grid=dict(columns=n, rows=n, width=width,
                height=height, cell_width=width // n, cell_height=height // n))


def check_cast():
    # Resolve the same two generated aliases used by Land's cast table.
    game = (ROOT / "src/game.c").read_text()
    parity = (ROOT / "src/source_parity.h").read_text()
    land = game.split("CAST_PROFILES[LAND_CAST_COUNT] = {", 1)[1].split("};", 1)[0]
    for alias, label in re.findall(r'#define (LAND_PARITY_\w+_ALLY_3) ("[^"]+")', parity):
        land = land.replace(alias, label)
    groups = re.findall(r'\{("[A-Z ]+"(?:,\s*"[A-Z ]+"){3})\}', land)
    names = [label for group in groups for label in re.findall(r'"([^"]+)"', group)]
    cast = (ROOT / "cabinet/cast.c").read_text()
    players = re.findall(r'\{"[a-z]+", "([^"]+)"', cast)
    crew = [label.upper() for i, label in enumerate(players) if i % 5 != 4]
    if len(crew) != 16 or crew != names:
        raise ValueError("the 16 crew members must match Land's four casts in order")
    for i in (4, 9, 14):
        if f'"{players[i].upper()}"' not in game + parity:
            raise ValueError(f"missing Land enemy {players[i]}")
    # The fourth boss comes from Pleb Bound's campaign, outside the
    # seven regular enemy types in Land's practice room.
    if players[19] != "Vice Principal" or '"of the Moon"' not in cast:
        raise ValueError("expected Pleb Bound's moon_principal")


def check_audio(game, assets, count, write):
    assets = assets / "audio"
    bank = (ROOT / game / "src/sound.c").read_text()
    expected = set(re.findall(r'CUE\([^,]+,"([a-z-]+)"', bank))
    if len(expected) != count or expected != {p.stem for p in assets.glob("*.wav")}:
        raise ValueError(f"expected the complete {count}-cue audio bank")
    files = []
    for name in sorted(expected):
        path = assets / (name + ".wav")
        with wave.open(str(path), "rb") as f:
            if (f.getnchannels(), f.getsampwidth(), f.getframerate()) != (1, 2, 44100):
                raise ValueError(f"{path} is not mono 16-bit 44.1 kHz PCM")
            files.append(dict(file=path.name, frames=f.getnframes(),
                              sha256=sha256(path.read_bytes()).hexdigest()))
    manifest = dict(schema_version=1, generator=f"{game}/tools/score.py",
                    external_samples=[], artifacts=files)
    path = assets / "manifest.json"
    if write:
        path.write_text(json.dumps(manifest, indent=2) + "\n")
    if manifest != json.loads(path.read_text()):
        raise ValueError("audio manifest differs from shipped WAVs")


def check(game, stages, cues):
    extras = {"wrestling": ["referee"], "boxing": ["kit"]}
    assets = ROOT / "assets" / game
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--write", action="store_true", help="record approved PNG and WAV hashes")
    args = parser.parse_args()
    check_cast()
    check_audio(game, assets, cues, args.write)
    sheets = ROSTER.copy()
    if game == "boxing":
        sheets.extend("motion-" + name for name in ROSTER)
    ids = sheets + stages + ["title", "logo"] + extras.get(game, [])
    if len(set(ROSTER)) != 20 or set(ids) != {p.stem for p in (assets / "art").glob("*.png")}:
        raise ValueError("roster and art disagree")
    provenance = json.loads((assets / "prompts.json").read_text())["assets"]
    if [item["id"] for item in provenance] != ids:
        raise ValueError("expected one generation record per image in roster order")
    for item in provenance:
        if not item["prompt"] or not re.fullmatch("[a-f0-9]{64}", item["master_sha256"]):
            raise ValueError(f"incomplete provenance for {item['id']}")
        for ref in item["references"]:
            if ref.startswith("assets/") and not (ROOT / ref).is_file():
                raise ValueError(f"missing Land reference {ref}")
            if Path(ref).is_absolute():
                raise ValueError(f"local path in provenance for {item['id']}")
    path = assets / "manifest.json"
    expected = dict(schema_version=1, game="kilix-" + game,
                    provenance=dict(original_project_material_only=True,
                                    generation_records="prompts.json"),
                    atlases=[atlas(assets, name, game, sheets) for name in ids], bitmaps=[])
    if args.write:
        path.write_text(json.dumps(expected, indent=2) + "\n")
    if expected != json.loads(path.read_text()):
        raise ValueError(f"{game} manifest is stale. Review PNG changes before using --write")
    print(f"PASS {game} with {len(ROSTER)} characters, {len(ids)} atlases and {cues} audio files")


def main(game, stages, cues):
    try:
        check(game, stages, cues)
    except (ValueError, KeyError, OSError) as exc:
        sys.exit(f"FAIL {exc}")
