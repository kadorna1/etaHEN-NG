#!/usr/bin/env python3
"""Record the last upstream commit time of each downloadable cheat file.

GitHub ZIP entry timestamps all describe the archive commit. Git history is
needed to order files from different repositories by their own submission.
The manifest contains metadata only; cheat files remain at their owners' repos.
"""

from __future__ import annotations

import argparse
import re
import subprocess
import tempfile
from pathlib import Path


SOURCES = (
    (0, "etaHEN/PS5_Cheats", "etahen"),
    (1, "GoldHEN/GoldHEN_Cheat_Repository", "goldhen"),
    (2, "TeeKay87/HEN-Cheats-Collection", "teekay"),
    (3, "spfi970/PS5_etaHEN_Cheat_Repository", "spfi"),
    (4, "Shambhala222/PS5_Cheats", "shambhala222"),
    (5, "kylin-core/kylin-core-cheats", "kylin"),
)
ROOT = Path(__file__).resolve().parent.parent
DEST = ROOT / "cheat-manifests"
TITLE_RE = re.compile(r"^(?:CUSA|PPSA)[0-9]+_")


def git(repo: Path, *args: str) -> str:
    return subprocess.check_output(
        ["git", f"--git-dir={repo}", *args], text=True
    ).strip()


def source_key(source: int, path: str) -> str | None:
    parts = path.split("/")
    if source == 2:
        if len(parts) != 3 or parts[0] != "cheats":
            return None
        parts = parts[1:]
    elif source == 5:
        if len(parts) != 4 or parts[0] != "titles":
            return None
        _, title, version, basename = parts
        if basename != f"{title}_{version}.json":
            return None
        parts = ["json", basename]
    elif len(parts) != 2:
        return None

    folder, basename = parts
    if source == 3:
        if folder != "mc4" or not basename.endswith(".rar"):
            return None
        hash_value = 2166136261
        for byte in path.encode("utf-8"):
            hash_value = ((hash_value ^ byte) * 16777619) & 0xFFFFFFFF
        return f"spfi{hash_value:08x}"

    allowed = {0: ("json", "mc4", "shn"),
               1: ("json", "mc4", "shn"),
               2: ("json", "mc4", "shn"),
               4: ("mc4",), 5: ("json",)}
    if folder not in allowed.get(source, ()) or not TITLE_RE.match(basename):
        return None
    extension = "." + folder
    if not basename.endswith(extension):
        return None
    suffix = {0: "etahen", 1: "goldhen", 2: "teekay",
              4: "shambhala222", 5: "kylin"}[source]
    return f"{folder}/{basename[:-len(extension)]}_{suffix}{extension}"


def build_source(source: int, remote: str, name: str, clone_root: Path) -> None:
    repo = clone_root / f"{name}.git"
    if repo.exists():
        subprocess.run(["git", f"--git-dir={repo}", "fetch", "--filter=blob:none",
                        "origin", "+HEAD:refs/heads/source"], check=True)
        revision = git(repo, "rev-parse", "refs/heads/source")
    else:
        subprocess.run(["git", "clone", "--bare", "--filter=blob:none",
                        "--single-branch", f"https://github.com/{remote}.git",
                        str(repo)], check=True)
        revision = git(repo, "rev-parse", "HEAD")

    current = set(git(repo, "ls-tree", "-r", "--name-only", revision).splitlines())
    wanted = {path: source_key(source, path) for path in current}
    wanted = {path: key for path, key in wanted.items() if key}
    timestamps: dict[str, int] = {}

    process = subprocess.Popen(
        ["git", f"--git-dir={repo}", "log", "--format=@%ct", "--name-only",
         "--diff-filter=AM", "--no-renames", revision],
        stdout=subprocess.PIPE, text=True, bufsize=1,
    )
    assert process.stdout is not None
    timestamp = 0
    for line in process.stdout:
        line = line.rstrip("\n")
        if line.startswith("@"):
            timestamp = int(line[1:])
        elif line in wanted and timestamp > timestamps.get(line, 0):
            timestamps[line] = timestamp
    if process.wait() != 0:
        raise RuntimeError(f"Could not read history for {remote}")
    for path in wanted.keys() - timestamps.keys():
        timestamps[path] = int(git(repo, "log", "-1", "--format=%ct",
                                   revision, "--", path))

    entries: dict[str, int] = {}
    for path, key in wanted.items():
        entries[key] = max(entries.get(key, 0), timestamps[path])
    path_filter = {2: "cheats", 3: "mc4", 4: "mc4", 5: "titles"}.get(source)
    source_revision = (git(repo, "log", "-1", "--format=%H", revision,
                           "--", path_filter) if path_filter else revision)
    lines = [f"# source={source}", f"# repository={remote}",
             f"# commit={source_revision}"]
    lines.extend(f"{key}\t{stamp}" for key, stamp in sorted(entries.items()))
    DEST.mkdir(exist_ok=True)
    (DEST / f"{source}.tsv").write_text("\n".join(lines) + "\n")
    print(f"{remote}: {len(entries)} resources at {source_revision[:12]}")


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--clone-root", type=Path)
    args = parser.parse_args()
    if args.clone_root:
        args.clone_root.mkdir(parents=True, exist_ok=True)
        for source, remote, name in SOURCES:
            build_source(source, remote, name, args.clone_root)
    else:
        with tempfile.TemporaryDirectory(prefix="etahen-cheat-history-") as tmp:
            for source, remote, name in SOURCES:
                build_source(source, remote, name, Path(tmp))


if __name__ == "__main__":
    main()
