#!/usr/bin/env python3
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "cabinet"))
from bank import main

if __name__ == "__main__":
    main("fighter", ["hearthmarket", "nullmarket", "emberlight", "mapleloop"], 24)
