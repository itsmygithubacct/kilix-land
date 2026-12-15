#!/usr/bin/env python3
"""Verify the shipped arcade assets and their generation records."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "cabinet"))
from bank import main

if __name__ == "__main__":
    main("boxing", ["switchyard", "pier", "sunspire", "orbit"], 33)
