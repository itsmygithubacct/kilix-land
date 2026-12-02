#!/usr/bin/env python3
"""Rebuild the README screenshots from `make test`'s headless renders.

    make test && python3 tools/make_docs_screens.py

Every image is a real frame from the game's own renderer; this script only
converts and tiles them.
"""

import sys
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
BUILD = ROOT / "build"
DOCS = ROOT / "docs"
GAP = 8
GAP_COLOR = (12, 16, 28)


def frame(relative):
    path = BUILD / relative
    if not path.exists():
        sys.exit(f"missing {path}: run `make test` first")
    return Image.open(path).convert("RGB")


def grid(images, columns, cell=None):
    if cell:
        images = [image.resize(cell, Image.LANCZOS) for image in images]
    width, height = images[0].size
    rows = (len(images) + columns - 1) // columns
    sheet = Image.new("RGB", (columns * width + (columns - 1) * GAP,
                              rows * height + (rows - 1) * GAP), GAP_COLOR)
    for index, image in enumerate(images):
        sheet.paste(image, ((index % columns) * (width + GAP),
                            (index // columns) * (height + GAP)))
    return sheet


def save(image, name):
    DOCS.mkdir(exist_ok=True)
    image.save(DOCS / name, optimize=True)
    print("wrote", DOCS / name)


def main():
    app = "app-render-test/"
    save(frame(app + "title.ppm"), "title.png")
    save(frame(app + "crew-select.ppm"), "cast-menu.png")
    save(frame(app + "room.ppm"), "room.png")
    save(frame("preview.ppm"), "dialogue.png")
    save(frame(app + "trial-champion.ppm"), "trial.png")
    save(grid([frame(app + "results.ppm"), frame(app + "records.ppm")], 2),
         "results-and-records.png")
    save(grid([frame(app + name + ".ppm")
               for name in ("pause", "settings", "help-1", "attract-fight")],
              2, (480, 270)), "menus.png")
    casts = []
    for cast in ("legend", "chumrunner", "fantasy", "pleb-bound"):
        casts.append(frame(f"cast-preview/{cast}-room.ppm"))
        casts.append(frame(f"cast-preview/{cast}-dialogue.ppm"))
    save(grid(casts, 2, (480, 270)), "casts.png")
    save(grid([frame("conservatory-preview/door.ppm"),
               frame("conservatory-preview/plant.ppm")], 2),
         "conservatory.png")
    return 0


if __name__ == "__main__":
    sys.exit(main())
