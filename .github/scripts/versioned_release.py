"""Prepare and verify the three public, versioned game downloads."""
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import sys

ROOT = Path("dist")
MARKER = re.compile(r"<!-- BEGIN LATEST DOWNLOADS -->.*?<!-- END LATEST DOWNLOADS -->", re.S)
LEGACY_NAMES = {"zombiearcade.cia", "zombiearcade.3dsx", "zombiearcade-windows.zip"}
VERSIONED_NAME = re.compile(r"zombiearcade-v[0-9]+(?:\.[0-9]+)*(?:\.cia|\.3dsx|-windows\.zip)")


def metadata():
    current = json.loads(Path("assets/legacy_history.json").read_text(encoding="utf-8"))["entries"][-1]
    version = f"{float(current['version']):.1f}"
    return version, current["title"].title().replace("'S", "'s"), current["desc"]


def names(version):
    stem = f"zombiearcade-v{version}"
    return {
        "zombiearcade.cia": f"{stem}.cia",
        "zombiearcade.3dsx": f"{stem}.3dsx",
        "zombiearcade-windows.zip": f"{stem}-windows.zip",
    }


def release_url(repo, name):
    return f"https://github.com/{repo}/releases/download/latest/{name}"


def download_table(repo, version, title):
    n = names(version)
    return "\n".join([
        "<!-- BEGIN LATEST DOWNLOADS -->",
        f"**Current release: v{version} — {title}**",
        "",
        "| Platform | Direct download | How to play |",
        "| --- | --- | --- |",
        f"| **Nintendo 3DS — HOME Menu** | **[Download CIA — v{version}]({release_url(repo, n['zombiearcade.cia'])})** | Install on a compatible, already-modded 3DS. |",
        f"| **Nintendo 3DS — Homebrew Launcher** | **[Download 3DSX — v{version}]({release_url(repo, n['zombiearcade.3dsx'])})** | Use the Homebrew Launcher. |",
        f"| **Windows PC (64-bit)** | **[Download Windows ZIP — v{version}]({release_url(repo, n['zombiearcade-windows.zip'])})** | Extract the entire ZIP, then open ZombieArcade.exe. |",
        "<!-- END LATEST DOWNLOADS -->",
    ])


def prepare(repo, version, title, desc):
    n = names(version)
    for original, stamped in n.items():
        (ROOT / original).rename(ROOT / stamped)
    assert {p.name for p in ROOT.iterdir()} == set(n.values()), "Unexpected staged files"
    release_title = f"Zombie Arcade v{version} — {title}"
    with open(os.environ["GITHUB_OUTPUT"], "a", encoding="utf-8") as out:
        print(f"title={release_title}", file=out)
    table = download_table(repo, version, title).splitlines()
    Path("release-notes.md").write_text(
        f"## {release_title}\n\n{desc}\n\n### Choose your platform\n\n"
        + "\n".join(table[1:-1])
        + "\n\nBoth platforms are built and tested from the same source commit. "
        "Only the current version is distributed for play. Bookmark the release page for future updates.\n\n"
        f"Source commit: `{os.environ['GITHUB_SHA']}`\n",
        encoding="utf-8",
    )


def api(path):
    return json.loads(subprocess.check_output(["gh", "api", path], text=True))


def verify_and_prune(repo, version):
    expected = set(names(version).values())
    endpoint = f"repos/{repo}/releases/tags/latest"
    assets = {a["name"]: a for a in api(endpoint)["assets"]}
    for name in expected:
        data = (ROOT / name).read_bytes()
        a = assets[name]
        assert a["state"] == "uploaded" and a["size"] == len(data), name
        if a.get("digest"):
            assert a["digest"] == "sha256:" + hashlib.sha256(data).hexdigest(), name

    # Remove only prior game builds, and only after all three new assets pass.
    # Do not delete other assets that may be added for a different purpose.
    for name, a in assets.items():
        if name not in expected and (name in LEGACY_NAMES or VERSIONED_NAME.fullmatch(name)):
            subprocess.run(
                ["gh", "api", "--method", "DELETE", f"repos/{repo}/releases/assets/{a['id']}", "--silent"],
                check=True,
            )

    remaining = {a["name"] for a in api(endpoint)["assets"]}
    assert remaining == expected, f"Unexpected public assets: {remaining - expected}"
    print(f"Verified exactly three v{version} release assets.")


def refresh_readme(repo, version, title):
    path = Path("README.md")
    old = path.read_text(encoding="utf-8")
    new, count = MARKER.subn(lambda _: download_table(repo, version, title), old)
    assert count == 1, "Expected exactly one managed download table"
    path.write_text(new, encoding="utf-8")


if __name__ == "__main__":
    repo = os.environ["GITHUB_REPOSITORY"]
    version, title, desc = metadata()
    command = sys.argv[1]
    if command == "prepare":
        prepare(repo, version, title, desc)
    elif command == "verify-and-prune":
        verify_and_prune(repo, version)
    elif command == "readme":
        refresh_readme(repo, version, title)
    else:
        raise SystemExit(f"Unknown command: {command}")
