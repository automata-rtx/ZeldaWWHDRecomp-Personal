"""Build a local-only Windows SDK from an uncommitted decomp worktree.

Run from the repository root after the three runtime builds. Does not create
a git object, an uploadable archive, a game install or a copy of game data.
The content-addressed source pin is deliberately local and has no remote URL.
"""
import argparse
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools" / key) for key in ("release", "installer")]
import package
import decomp_setup as setup


def sources(repo):
    files = subprocess.check_output(["git", "-C", str(repo), "ls-files", "-z",
                                     "--cached", "--others", "--exclude-standard",
                                     "--", *setup.SOURCE_PATHS])
    for rel in files.decode().strip("\0").split("\0"):
        src = repo / rel
        if src.is_file() and not src.is_symlink():
            data = src.read_bytes()
            if b"\0" not in data:
                data = data.replace(b"\r\n", b"\n")
            yield rel, data


def main():
    os.chdir(ROOT)
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--fresh", action="store_true",
                        help="Stage an SDK in a new, explicitly named WWHD_DEV directory")
    args = parser.parse_args()
    dev = Path(os.environ.get("WWHD_DEV") or ROOT.parent / "WWHD-upstream").resolve()
    tc = Path(os.environ.get("WWHD_TC", ROOT.parent / "wwhd-toolchain"))
    if args.fresh:
        if not os.environ.get("WWHD_DEV") or dev.exists():
            sys.exit("--fresh requires WWHD_DEV pointing to a new directory")
    elif not (dev / "data/install.json").is_file():
        sys.exit("An existing dev install is required")
    version = "local-hybrid-" + subprocess.check_output(
        ["git", "rev-parse", "--short", "HEAD"], text=True).strip()
    source = ROOT / "decomp"
    entries = [(rel, hashlib.sha256(data).hexdigest()) for rel, data in sources(source)]
    digest = setup.digest_entries(entries)
    rev = digest[:40]
    dest = Path(setup.cache_dir(str(dev / "data"), rev))
    if not dest.exists():
        if args.fresh:
            dev.mkdir(exist_ok=False)
        dest.parent.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(dir=dest.parent) as temp:
            stage = Path(temp) / "source"
            for rel, data in sources(source):
                out = stage / rel
                out.parent.mkdir(parents=True, exist_ok=True)
                out.write_bytes(data)
            if setup.tree_digest(str(stage)) != digest:
                sys.exit("Decomp files changed during staging")
            stage.rename(dest)
    if setup.tree_digest(str(dest)) != digest:
        sys.exit("Local source digest mismatch")

    def local_pin(ddir):
        if not source.samefile(ddir):
            sys.exit("Unexpected decomp source directory")
        return dict(revision=rev, tree_sha256=digest, url="", download_bytes=0), len(entries)

    package.decomp_source_pin = local_pin
    with tempfile.TemporaryDirectory(dir=ROOT / "build") as out:
        sys.argv[1:] = ["--build", "build/rel", "--platform", "windows-x86_64",
                       "--version", version, "--out", out, "--no-zip",
                       "--toolchain", "llvm-mingw-20260922", "--setup-gui", "build/rel/wwhd-setup.exe",
                       "--decomp-build", "build/rel-decomp", "--decomp-fast-build", "build/rel-decomp-fast",
                       "--windows-python", str(tc / "dl/python-embed.zip"),
                       "--runtime-file", "build/rel/SDL3.dll",
                       "--runtime-file", "build/rel/libusb-1.0.dll"]
        package.main()
        built = Path(out) / ("WindWakerHD-" + version + "-windows-x86_64")
        if not (built / "sdk/manifest.json").is_file() or (built / "data").exists():
            sys.exit("Unexpected package layout")
        shutil.copytree(built, dev, dirs_exist_ok=True)
    print("Local SDK ready for setup", rev)


if __name__ == "__main__":
    main()
