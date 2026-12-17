"""Refresh build provenance independently of ESP-IDF's CMake cache."""
from pathlib import Path
import subprocess

Import("env")


def git(*args):
    return subprocess.check_output(
        ["git", "--no-optional-locks", *args], cwd=env.subst("$PROJECT_DIR"),
        stderr=subprocess.DEVNULL, timeout=10
    ).strip()


try:
    revision = git("rev-parse", "--short=12", "HEAD").decode("ascii")
    state = "modified" if git("status", "--porcelain", "-uall") else "clean"
except (OSError, subprocess.SubprocessError):
    revision = state = "unknown"

header = Path(env.subst("$BUILD_DIR")) / "config" / "bca_build.h"
header.parent.mkdir(parents=True, exist_ok=True)
content = f'#define BCA_SOURCE "base={revision} tree={state}"\n'
if not header.exists() or header.read_text() != content:
    header.write_text(content)
