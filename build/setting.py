"""Read one pinned setting for the shell builders."""
from pathlib import Path
import sys
import tomllib

CONFIG = Path(__file__).resolve().parents[1] / "config"


def settings():
    return {key: value for name in ("versions", "hardware")
            for key, value in tomllib.loads((CONFIG / (name + ".toml")).read_text()).items()}


if __name__ == "__main__":
    section, key = sys.argv[1].split(".")
    print(settings()[section][key])
