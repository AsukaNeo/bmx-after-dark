#!/usr/bin/env python3
"""make_release.py - build BMX After Dark's downloadable zip. Run from bmx-after-dark/.

  py -3 tools/make_release.py --version 0.9.0-beta [--xbe <default.xbe>]...
                              [--skip-build] [--allow-dirty]

Release builds can only be made on a machine with the game: the code inside
bmx_after_dark.exe is lifted from the player's own default.xbe (src/recomp/gen,
never committed), so no CI can build it. Build from clean worktrees of the
tag (this folder and ../xboxrecomp at v0.19.0 with patches/ applied), with
src/recomp/gen copied in. This script:

  1. configures build-release/ with -DBAD_RELEASE=ON (no search of this
     machine's game folders; see CMakeLists.txt) and builds it;
  2. assembles dist/BMXAfterDark-<version>/ from an allow-list: the game, the
     setup, a short player README, a default bmxafterdark.ini, the licences;
  3. zips it, then checks the zip holds exactly the allow-list, no game files,
     and no piece of any --xbe (the games' own programs) inside either exe.

Nothing is published: upload the zip yourself (a GitHub release).
Adapted from Aggro Royale's make_release.py.
"""
import argparse
import glob
import hashlib
import os
import re
import shutil
import subprocess
import sys
import zipfile

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
TOOLKIT = os.path.abspath(os.path.join(ROOT, "..", "xboxrecomp"))
BUILD = os.path.join(ROOT, "build-release")
DIST = os.path.join(ROOT, "dist")

# The Shader setting: the presets in assets/shaders, and the librashader build
# that runs them. That build is made by hand once per version and isn't kept in
# this repository; the hash stops any other zip from shipping by accident.
LIBRASHADER_ZIP = os.environ.get("LIBRASHADER_ZIP") or os.path.join(
    ROOT, "..", "..", "librashader-build", "out",
    "librashader-x86_64-windows-d3d11-v0.12.0-asukaneo1.zip")
LIBRASHADER_SHA256 = "a47c8a3be8677cedb4722360d680ca2c2fb6cf90df713a7b6dc06ba689e9c50d"
# AMD's headers, which the FSR preset includes: the one place .h may ship.
SHADER_HEADERS = ("shaders/edge-smoothing/fsr/shaders/ffx_a.h",
                  "shaders/edge-smoothing/fsr/shaders/ffx_fsr1.h")


def librashader_dir():
    """Unpacks the pinned librashader zip under build-release/."""
    if not os.path.isfile(LIBRASHADER_ZIP):
        sys.exit("missing %s (set LIBRASHADER_ZIP)" % LIBRASHADER_ZIP)
    got = hashlib.sha256(open(LIBRASHADER_ZIP, "rb").read()).hexdigest()
    if got != LIBRASHADER_SHA256:
        sys.exit("%s is not the pinned build: sha256 %s" % (LIBRASHADER_ZIP, got))
    out = os.path.join(BUILD, "librashader")
    with zipfile.ZipFile(LIBRASHADER_ZIP) as z:
        z.extractall(out)
    return out


def shader_files():
    """Published name -> source for everything in assets/shaders."""
    root = os.path.join(ROOT, "assets", "shaders")
    files = {}
    for d, _, names in os.walk(root):
        for n in names:
            src = os.path.join(d, n)
            files["shaders/" + os.path.relpath(src, root).replace(os.sep, "/")] = src
    return files


DEFAULT_INI = """; BMX After Dark settings. F10 (or Back+Start on a controller) opens the
; settings menu, which changes these and can save them.
[display]
; renderer: vulkan (the default; Direct3D 11 if Vulkan won't start), gpu
; (Direct3D 11) or software. render_scale (1-8, x 640x480)
; and widescreen (1 = wider view; aspect 16:9, 16:10 or 21:9) take effect
; at the next start.
renderer=vulkan
render_scale=2
widescreen=1
aspect=16:9
fov=0
vsync=1
filter=sharp
scale=fit
; mode: windowed, borderless or fullscreen. monitor: \\\\.\\DISPLAY2 and so on,
; empty for the primary. resolution: WxH for fullscreen, or desktop.
mode=windowed
monitor=
resolution=desktop
window_scale=2
fps_counter=0
; pause_on_focus_loss: 1 stops the game and its sound in the background.
pause_on_focus_loss=0
; anisotropy: 0 (the game's own) or 2-16. sharpen: 0 (off) to 100. fxaa: 0 or 1.
anisotropy=0
sharpen=0
fxaa=0
; frame_gen: off, blend or motion -- extra frames up to your display's refresh rate.
frame_gen=off

[input]
rumble=1
deadzone=0

[game]
; skip_intros: 1 skips the Z-Axis logo and the intro movie.
skip_intros=0
; unlock_movies: every movie in Extras > Movies from the start.
unlock_movies=1
; unlock_modes: every special mode in Extras > Special Modes, switched off.
unlock_modes=1
; topless_rider: the topless create-a-rider top (Rider Editor, female,
; Shirts > Almost Nude, change colour), switched on once.
topless_rider=1
; unlock_all: 1 = every level, rider, bike and movie from a fresh career.
unlock_all=0
"""


def runtime_dlls():
    """Published name -> source: Microsoft's Visual C++ runtime, beside the exe.

    The exe imports it and a clean Windows has none, so without these the game
    does not start there. They can't be linked in: the Vulkan SDK's glslang is
    built for the DLL runtime. From Build Tools' redistributable folder."""
    roots = [os.environ.get("ProgramFiles(x86)", ""), os.environ.get("ProgramFiles", "")]
    found = []
    for r in filter(None, roots):
        found += glob.glob(os.path.join(r, "Microsoft Visual Studio", "*", "*", "VC", "Redist",
                                        "MSVC", "*", "x64", "Microsoft.VC*.CRT"))
    if not found:
        sys.exit("no Visual C++ redistributable folder found (Build Tools' VC\\Redist)")
    newest = max(found, key=lambda p: [int(n) for n in
                                       os.path.basename(os.path.dirname(os.path.dirname(p))).split(".")
                                       if n.isdigit()])
    return {n: os.path.join(newest, n)
            for n in ("msvcp140.dll", "vcruntime140.dll", "vcruntime140_1.dll")}


# Published name -> source. Nothing else may be in the zip.
def allow_list(game_exe, setup_exe):
    lib = librashader_dir()
    return {
        "bmx_after_dark.exe": game_exe,
        "bad_setup.exe": setup_exe,
        "README.txt": None,                     # generated
        **runtime_dlls(),
        # No vulkan.pipelist: its vertex shaders are translated from the game's own
        # vertex programs. Each player's PC builds its own in shadercache.
        # Which PS2 (PCSX2) HD pack image replaces each texture: hashes and file
        # names only, no images; the player brings the packs (texture_packs.cpp).
        "texture_maps.txt": os.path.join(ROOT, "assets", "texture_maps.txt"),
        # The HUD and menu textures HUD upscaling redraws: keys only, no images.
        "hud_textures.txt": os.path.join(ROOT, "assets", "hud_textures.txt"),
        "bmxafterdark.ini": None,               # generated
        "licenses/BMXAfterDark-LICENSE.txt": os.path.join(ROOT, "LICENSE"),
        "licenses/BMXAfterDark-NOTICE.txt": os.path.join(ROOT, "NOTICE"),
        "licenses/xboxrecomp-LICENSE.txt": os.path.join(TOOLKIT, "LICENSE"),
        "licenses/xboxrecomp-NOTICE.txt": os.path.join(TOOLKIT, "NOTICE"),
        "licenses/LGPL-2.1.txt": os.path.join(TOOLKIT, "LICENSES", "LGPL-2.1.txt"),
        # glslang is linked in for the Vulkan renderer (xboxrecomp NOTICE).
        "licenses/glslang-LICENSE.txt": os.path.join(ROOT, "licenses", "glslang-LICENSE.txt"),
        "librashader.dll": os.path.join(lib, "librashader.dll"),
        "licenses/librashader-LICENSE.txt": os.path.join(lib, "LICENSE.md"),
        "licenses/librashader-SOURCE.txt": os.path.join(lib, "SOURCE.txt"),
        "licenses/librashader-THIRDPARTY.txt": os.path.join(lib, "THIRDPARTY.txt"),
        **shader_files(),
    }


FORBIDDEN_EXT = (".xbe", ".iso", ".xiso", ".wma", ".xmv", ".bik", ".wav", ".bmp",
                 ".png", ".log", ".c", ".h", ".pdb", ".json", ".zal", ".geo", ".txr",
                 ".dat", ".ins", ".zit", ".pipelist")


def run(cmd):
    print(">", " ".join(cmd))
    subprocess.run(cmd, cwd=ROOT, check=True)


def probes_of(path):
    """The XBE's header and windows of varied bytes from across it."""
    data = open(path, "rb").read()
    probes = [data[:256]]
    for start in range(len(data) // 8, len(data), len(data) // 8):
        for o in range(start, min(start + 65536, len(data) - 128), 64):
            if len(set(data[o:o + 128])) >= 32:     # padding is in any exe
                probes.append(data[o:o + 128])
                break
    return probes


def verify(zip_path, names, exes, xbes):
    problems = []
    # Every Visual C++ runtime DLL an exe names has to be in the zip.
    for exe in exes:
        for dll in set(re.findall(rb"(?:msvcp|vcruntime|concrt|vcomp)[0-9a-z_]*\.dll",
                                  open(exe, "rb").read().lower())):
            if dll.decode() not in names:
                problems.append("%s needs %s, which the zip lacks" % (os.path.basename(exe), dll.decode()))
    with zipfile.ZipFile(zip_path) as z:
        listed = [i.filename for i in z.infolist() if not i.is_dir()]
    root = listed[0].split("/", 1)[0] + "/" if listed else ""
    rel = sorted(n[len(root):] for n in listed)
    if rel != sorted(names):
        problems.append("zip contents differ from the allow-list: %s" %
                        sorted(set(rel) ^ set(names)))
    for n in rel:
        if n.lower().endswith(FORBIDDEN_EXT) and n not in SHADER_HEADERS:
            problems.append("forbidden file type in zip: " + n)
    if not xbes:
        problems.append("no --xbe given: the exes were not checked for game code")
    for xbe in xbes:
        probes = probes_of(xbe)
        for exe in exes:
            data = open(exe, "rb").read()
            hits = sum(1 for p in probes if p and p in data)
            print("%s vs %s: %d of %d probes found" % (os.path.basename(exe), xbe, hits, len(probes)))
            if hits:
                problems.append("%d probes from %s found inside %s" % (hits, xbe, exe))
    for exe in exes:
        data = open(exe, "rb").read().lower()
        for marker in (ROOT, TOOLKIT):
            if marker.lower().encode() in data:
                print("warning: %s contains a path from this machine (%s)" % (exe, marker))
    return problems


def uncommitted(repo, paths):
    try:
        out = subprocess.run(["git", "status", "--short", "--"] + paths, cwd=repo,
                             capture_output=True, text=True, check=True)
        return out.stdout.splitlines()
    except (OSError, subprocess.CalledProcessError):
        return ["(could not run git in %s)" % repo]


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--version", required=True)
    ap.add_argument("--xbe", action="append", default=[],
                    help="a game's default.xbe to check the exes against (repeat)")
    ap.add_argument("--skip-build", action="store_true")
    ap.add_argument("--allow-dirty", action="store_true",
                    help="test build: allow uncommitted source changes")
    args = ap.parse_args()
    version = args.version

    dirty = ["bmx-after-dark: " + l for l in uncommitted(ROOT, ["src", "CMakeLists.txt", "patches", "seeds"])]
    if dirty:
        print("uncommitted source changes:\n  " + "\n  ".join(dirty))
        if not args.allow_dirty:
            sys.exit("commit them first, or pass --allow-dirty for a test build "
                     "that must not be published")
        version += "-dirty"

    if not args.skip_build:
        run(["cmake", "-S", ".", "-B", BUILD, "-A", "x64", "-DBAD_RELEASE=ON",
             "-DBAD_VERSION=" + version])
        run(["cmake", "--build", BUILD, "--config", "Release",
             "--target", "bmx_after_dark", "bad_setup", "--", "-m"])
    game = os.path.join(BUILD, "Release", "bmx_after_dark.exe")
    setup = os.path.join(BUILD, "Release", "bad_setup.exe")
    for exe in (game, setup):
        if not os.path.isfile(exe):
            sys.exit("no release exe at %s; build it first" % exe)

    name = "BMXAfterDark-%s" % version
    stage = os.path.join(DIST, name)
    if os.path.isdir(stage):
        shutil.rmtree(stage)
    os.makedirs(os.path.join(stage, "licenses"))
    files = allow_list(game, setup)
    for dest, src in files.items():
        if src:
            if not os.path.isfile(src):
                sys.exit("missing %s (for %s)" % (src, dest))
            out = os.path.join(stage, *dest.split("/"))
            os.makedirs(os.path.dirname(out), exist_ok=True)
            shutil.copyfile(src, out)
    readme = open(os.path.join(ROOT, "tools", "release_readme.txt"), encoding="utf-8").read()
    with open(os.path.join(stage, "README.txt"), "w", encoding="utf-8", newline="\r\n") as f:
        f.write(readme.replace("{version}", version))
    with open(os.path.join(stage, "bmxafterdark.ini"), "w", encoding="utf-8", newline="\r\n") as f:
        f.write(DEFAULT_INI)

    zip_path = os.path.join(DIST, name + "-windows-x64.zip")
    if os.path.exists(zip_path):
        os.remove(zip_path)
    with zipfile.ZipFile(zip_path, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for dest in files:
            z.write(os.path.join(stage, *dest.split("/")), name + "/" + dest)

    problems = verify(zip_path, list(files), (game, setup), args.xbe)
    if problems:
        for p in problems:
            print("PROBLEM:", p)
        sys.exit("the zip failed its checks; do not publish it")
    digest = hashlib.sha256(open(zip_path, "rb").read()).hexdigest()
    with open(os.path.join(DIST, "SHA256SUMS.txt"), "a", encoding="utf-8") as f:
        f.write("%s  %s\n" % (digest, os.path.basename(zip_path)))
    print("ok: %s (%.1f MB) sha256 %s" % (zip_path, os.path.getsize(zip_path) / 1048576.0, digest))


if __name__ == "__main__":
    main()
