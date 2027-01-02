#!/usr/bin/env python3
"""Builds an upscaled texture pack for the levels of a game folder, all in one go (Linux and WSL, x86-64 and ARM64).

1. Checks all that the work needs, shows what is missing and asks before it installs it: OpenLara (next to this script,
   else the build of src/platform/sdl2, built when there is none) and its libraries, ffmpeg and Real-ESRGAN.
2. Writes the original texture tiles of every level to <game folder>/texture/original/ (OL_DUMP_TEXTURES=1, drawn in
   software without a window).
3. Upscales them with Real-ESRGAN into <game folder>/texture/, where OpenLara takes them in place of the original tiles.
   Other pictures there (LARA_HEAD.png) stay as they are. Started again after a stop, it goes on where it was.

Real-ESRGAN:
  WSL (x86-64)    realesrgan-ncnn-vulkan.exe, on the GPU of Windows
  Linux x86-64    realesrgan-ncnn-vulkan, on the GPU
  other (ARM64)   there is no such program: its models run in the ncnn package of Python, on the GPU or the CPU
What it downloads goes to ~/.local/share/openlara/.
"""
import argparse
import hashlib
import os
import platform
import re
import shlex
import shutil
import signal
import subprocess
import sys
import tempfile
import time
import urllib.request
import zipfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
DATA = Path(os.environ.get("XDG_DATA_HOME") or Path.home() / ".local/share") / "openlara"
ESRGAN_DIR = DATA / "realesrgan"
VENV = DATA / "ncnn"
NCNN = "ncnn==1.0.20261020"

# the builds with the models in them, https://github.com/xinntao/Real-ESRGAN/releases/tag/v0.2.5.0
RELEASE = "https://github.com/xinntao/Real-ESRGAN/releases/download/v0.2.5.0/"
ZIP_WINDOWS = ("realesrgan-ncnn-vulkan-20220424-windows.zip",
               "abc02804e17982a3be33675e4d471e91ea374e65b70167abc09e31acb412802d")
ZIP_LINUX = ("realesrgan-ncnn-vulkan-20220424-ubuntu.zip",
             "e5aa6eb131234b87c0c51f82b89390f5e3e642b7b70f2b9bbe95b6a285a40c96")

# the packages of each package manager by what they give
PACKAGES = {
    "apt-get": {
        "build": "clang libsdl2-dev libgl-dev libgles-dev libegl-dev libasound2-dev libudev-dev",
        "ffmpeg": "ffmpeg", "vulkan": "libvulkan1", "gomp": "libgomp1", "icd": "mesa-vulkan-drivers",
        "venv": "python3-venv"},
    "dnf": {
        "build": "clang 'pkgconfig(sdl2)' libglvnd-devel alsa-lib-devel systemd-devel",
        "ffmpeg": "ffmpeg-free", "vulkan": "vulkan-loader", "gomp": "libgomp", "icd": "mesa-vulkan-drivers",
        "venv": "python3-pip"},
    "zypper": {
        "build": "clang 'pkgconfig(sdl2)' Mesa-libGL-devel Mesa-libGLESv2-devel Mesa-libEGL-devel alsa-devel systemd-devel",
        "ffmpeg": "ffmpeg", "vulkan": "libvulkan1", "gomp": "libgomp1", "icd": "libvulkan_lvp libvulkan_radeon",
        "venv": "python3-pip"},
    "pacman": {
        "build": "clang sdl2-compat libglvnd alsa-lib systemd-libs",
        "ffmpeg": "ffmpeg", "vulkan": "vulkan-icd-loader", "gomp": "libgomp", "icd": "vulkan-swrast vulkan-radeon",
        "venv": "python"},
}
INSTALL = {
    "apt-get": "{s}apt-get update && {s}apt-get install -y",
    "dnf": "{s}dnf install -y",
    "zypper": "{s}zypper --non-interactive install",
    "pacman": "{s}pacman -Syu --needed --noconfirm",  # Arch installs on an up to date system
}
NAMES = {
    "build": "the compiler and the libraries to build OpenLara", "ffmpeg": "ffmpeg", "vulkan": "the Vulkan loader",
    "gomp": "libgomp", "icd": "the Vulkan drivers", "venv": "the venv module of Python",
}


def say(text):
    print(text, flush=True)


def fail(text, code=1):
    print(text, file=sys.stderr, flush=True)
    sys.exit(code)


def output(cmd, **options):
    """The exit code and all the output of a command (127 when it can't start)."""
    try:
        p = subprocess.run([str(c) for c in cmd], stdin=options.pop("stdin", subprocess.DEVNULL),
                           stdout=subprocess.PIPE, stderr=subprocess.STDOUT, **options)
        return p.returncode, p.stdout.decode(errors="replace")
    except OSError as e:
        return 127, str(e)


def is_wsl():
    try:
        return "microsoft" in Path("/proc/version").read_text().lower() and bool(shutil.which("wslpath"))
    except OSError:
        return False


def has_library(name):
    return name + " " in output(["ldconfig", "-p"])[1]


def has_gpu():
    return any(Path("/dev/dri").glob("renderD*"))


def has_vulkan_driver():
    return bool(os.environ.get("VK_ICD_FILENAMES") or os.environ.get("VK_DRIVER_FILES") or
                any(f for d in ("/usr/share", "/etc") for f in Path(d, "vulkan/icd.d").glob("*.json")))


class Game:
    """OpenLara and the scripts that build it."""

    def __init__(self):
        sdl = HERE.parent / "platform/sdl2"
        self.dir = HERE if (HERE / "OpenLara").is_file() or not sdl.is_dir() else sdl
        self.bin = self.dir / "OpenLara"
        self.deps = self.dir / "install-deps.sh"
        self.missing = not os.access(self.bin, os.X_OK)
        if self.missing and not (self.dir / "main.cpp").is_file():
            fail("OpenLara is not next to this script: put both in one folder.")

    @staticmethod
    def can_build():
        if not all(shutil.which(c) for c in ("clang++", "sdl2-config", "strip")):
            return False
        flags = shlex.split(output(["sdl2-config", "--cflags", "--libs"])[1])
        headers = ("SDL2/SDL.h", "GL/gl.h", "GLES3/gl3.h", "EGL/egl.h", "alsa/asoundlib.h", "libudev.h")
        code = "".join("#include <%s>\n" % h for h in headers) + "int main(int, char**) { return 0; }\n"
        p = subprocess.run(["clang++", "-x", "c++", "-"] + flags +
                           ["-lGL", "-lGLESv2", "-lEGL", "-lasound", "-ludev", "-o", "/dev/null"],
                           input=code.encode(), stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        return p.returncode == 0

    def missing_libraries(self):
        if not self.deps.is_file():
            return ""
        code, text = output(["sh", self.deps, "--check"])
        if code >= 2:
            fail(text, 2)
        found = re.search(r"^Missing: *(.*)$", text, re.M)
        return found.group(1).strip() if code and found else ""

    def build(self):
        say("build OpenLara (a minute or so)")
        code, text = output(["bash", "./build.sh"], cwd=self.dir)
        if code or not self.bin.is_file():
            fail("\n".join(text.splitlines()[-30:]) + "\nthe build of OpenLara failed")

    def install_libraries(self):
        if self.deps.is_file() and subprocess.call(["sh", str(self.deps), "--yes"]):
            fail("the libraries of OpenLara are missing")


class Upscaler:
    """Real-ESRGAN: a program (self.exe), or its models in the ncnn package of Python (self.exe is None)."""

    def __init__(self, choice, model):
        self.wsl = is_wsl()
        self.model = model
        self.exe = None
        self.zip = None          # what to download
        self.make_venv = False
        x64 = platform.machine() in ("x86_64", "AMD64")

        if choice == "auto":
            self.exe = self.find()
            if not self.exe and x64:
                self.zip = ZIP_WINDOWS if self.wsl else ZIP_LINUX
                self.exe = ESRGAN_DIR / ("realesrgan-ncnn-vulkan" + (".exe" if self.wsl else ""))
        elif choice != "ncnn":
            path = choice if os.path.isfile(choice) else shutil.which(choice)
            if not path:
                fail("no such upscaler: " + choice)
            self.exe = Path(path).resolve()

        if self.exe:
            self.models = self.exe.resolve().parent / "models"
            if self.windows and not self.wsl:
                fail("%s is for Windows, it runs from WSL only" % self.exe)
        else:
            self.python = VENV / "bin/python"
            self.make_venv = output([self.python, "-c", "import ncnn, numpy, PIL"])[0] != 0
            self.models = next((d for d in (ESRGAN_DIR / "models", Path.home() / "tools/realesrgan/models")
                                if self.has_model(d)), None)
            if not self.models:
                self.models = ESRGAN_DIR / "models"
                self.zip = ZIP_LINUX

    windows = property(lambda self: bool(self.exe) and self.exe.suffix.lower() == ".exe")

    def find(self):
        names = ["realesrgan-ncnn-vulkan"]
        if self.wsl:  # Vulkan has no GPU inside of WSL
            names.insert(0, "realesrgan-ncnn-vulkan.exe")
        for name in names:
            for path in (shutil.which(name), ESRGAN_DIR / name, Path.home() / "tools/realesrgan" / name):
                if path and os.access(path, os.X_OK) and os.path.isfile(path):
                    return Path(path)
        return None

    def has_model(self, folder):
        return all((folder / (self.model + e)).is_file() for e in (".param", ".bin"))

    def needs(self):
        """The packages it needs."""
        if self.windows:
            return []
        needs = []
        if self.exe or has_gpu():  # the ncnn package goes without a GPU
            if not has_library("libvulkan.so.1"):
                needs.append("vulkan")
            if not has_vulkan_driver():
                needs.append("icd")
        if self.exe and not has_library("libgomp.so.1"):
            needs.append("gomp")
        if self.make_venv and output([sys.executable, "-c", "import venv, ensurepip"])[0]:
            needs.append("venv")
        if self.wsl or not has_gpu():
            say("note: there is no GPU for Real-ESRGAN here, the CPU takes from ten seconds to minutes for each tile")
        return needs

    def steps(self):
        steps = []
        if self.make_venv:
            steps.append("install %s, numpy and pillow (Python, no root) to %s" % (NCNN, VENV))
        if self.zip:
            steps.append("download Real-ESRGAN (45 MB) to %s" % ESRGAN_DIR)
        return steps

    def install(self, tmp):
        if self.zip:
            name, sha256 = self.zip
            say("download " + RELEASE + name)
            file = tmp / name
            try:
                with urllib.request.urlopen(RELEASE + name, timeout=60) as src, open(file, "wb") as dst:
                    shutil.copyfileobj(src, dst)
            except OSError as e:
                fail("the download failed: %s" % e)
            if hashlib.sha256(file.read_bytes()).hexdigest() != sha256:
                fail("the download is damaged (SHA-256), nothing installed")
            with zipfile.ZipFile(file) as z:
                z.extractall(ESRGAN_DIR)
            if self.exe:
                self.exe.chmod(0o755)  # the zip has no such flag
        if self.make_venv:
            say("install " + NCNN)
            if subprocess.call([sys.executable, "-m", "venv", "--clear", str(VENV)]) or \
               subprocess.call([str(self.python), "-m", "pip", "install", "-q", "--disable-pip-version-check",
                                "--only-binary=:all:", NCNN, "numpy", "pillow"]):
                fail("the ncnn package of Python can't be installed (Python %s, %s)" %
                     (platform.python_version(), platform.machine()))

    def test(self):
        """Does it start at all (the libraries, the Vulkan driver of Windows, WSL allowed to run Windows programs)?"""
        if self.exe:
            text = output([self.exe, "-h"])[1]  # the help exits with an error
            if "model-name" not in text:
                fail("%s\n%s does not start" % (text, self.exe))
        else:
            code, text = output([self.python, "-c", "import ncnn, numpy, PIL"])
            if code:
                fail("%s\nthe ncnn package of Python does not start" % text)
        if self.models.is_dir() and not self.has_model(self.models):
            fail("no model %s in %s" % (self.model, self.models))

    def os_path(self, path):
        return output(["wslpath", "-w", path])[1].strip() if self.windows else str(path)

    def command(self, src, dst, cpu):
        if self.exe:
            return [str(self.exe), "-i", self.os_path(src), "-o", self.os_path(dst), "-n", self.model, "-s", "4",
                    "-f", "png"]
        return [str(self.python), str(Path(__file__).resolve()), "--worker", str(src), str(dst),
                str(self.models / self.model), "cpu" if cpu else "gpu"]


# ---- the models in the ncnn package of Python (this script started again by the Python of VENV) ----

def worker(src, dst, model, device):
    import ncnn
    import numpy as np
    from PIL import Image

    def load(gpu):
        net = ncnn.Net()
        net.opt.use_vulkan_compute = gpu is not None
        if gpu is not None:
            net.set_vulkan_device(gpu)
        if net.load_param(model + ".param") or net.load_model(model + ".bin"):
            sys.exit("can't load " + model)
        return net

    gpu = None
    if device == "gpu":
        for i in range(ncnn.get_gpu_count()):
            if ncnn.get_gpu_info(i).type() != 3:  # 3: a CPU that plays a GPU, slower than the CPU itself
                gpu = i
                break
    net = load(gpu)
    print("Real-ESRGAN runs on the " + ("CPU" if gpu is None else "GPU (%s)" % ncnn.get_gpu_info(gpu).device_name()),
          flush=True)

    # a whole tile at once takes over 1 GB, a small machine gets it in parts
    memory = re.search(r"MemAvailable: *(\d+)", Path("/proc/meminfo").read_text())
    part = 256 if memory and int(memory.group(1)) > 4 << 20 else 128
    PAD = 10  # as realesrgan-ncnn-vulkan

    def upscale(rgb):
        h, w = rgb.shape[:2]
        padded = np.pad(rgb, ((PAD, PAD), (PAD, PAD), (0, 0)), "edge").astype(np.float32) / 255
        out = np.zeros((h * 4, w * 4, 3), np.uint8)
        for y in range(0, h, part):
            for x in range(0, w, part):
                ph, pw = min(part, h - y), min(part, w - x)
                # a Mat doesn't keep the memory of its array: piece has to live until the picture is done
                piece = np.ascontiguousarray(padded[y:y + ph + PAD * 2, x:x + pw + PAD * 2].transpose(2, 0, 1))
                ex = net.create_extractor()
                ex.input("data", ncnn.Mat(piece))
                code, res = ex.extract("output")
                if code:
                    return None
                res = np.array(res)[:, PAD * 4:(PAD + ph) * 4, PAD * 4:(PAD + pw) * 4].transpose(1, 2, 0)
                if not np.isfinite(res).all():
                    return None
                out[y * 4:(y + ph) * 4, x * 4:(x + pw) * 4] = (res * 255 + 0.5).clip(0, 255).astype(np.uint8)
        # a broken driver gives a black or scrambled picture: the colors of blocks of 8x8 texels (the dither of the
        # original evens out in them) must be the ones of the original
        blocks = out.reshape(h // 8, 32, w // 8, 32, 3).mean((1, 3))
        original = rgb.reshape(h // 8, 8, w // 8, 8, 3).mean((1, 3))
        difference = np.abs(blocks - original).mean()
        print("difference %.1f" % difference, flush=True)
        return out if difference < 12 else None

    for file in sorted(Path(src).glob("*.png")):
        image = Image.open(file).convert("RGBA")
        rgb = np.asarray(image)[:, :, :3]
        out = upscale(rgb)
        if out is None and gpu is not None:
            print("the GPU gives a wrong picture, on with the CPU", flush=True)
            gpu = None
            net = load(None)
            out = upscale(rgb)
        if out is None:
            sys.exit("can't upscale " + file.name)
        alpha = image.getchannel("A").resize((image.width * 4, image.height * 4), Image.BICUBIC)
        result = Image.fromarray(out)
        result.putalpha(alpha)
        part_file = Path(dst) / (file.name + ".part")
        result.save(part_file, "PNG", compress_level=1)
        part_file.replace(Path(dst) / file.name)


# ---- the work ----

def find_levels(game):
    """The levels of data and cuts (TR3), DATA on some discs."""
    folders = [d for d in sorted(game.iterdir()) if d.is_dir() and d.name.lower() in ("data", "cuts")]
    return [f.relative_to(game) for d in folders for f in sorted(d.iterdir())
            if f.is_file() and f.suffix.lower() in (".phd", ".tr2", ".tr4")]


def export(binary, game, levels, tmp):
    """Writes the original tiles: their files, and the levels that failed."""
    home = tmp / "home"  # the settings and saves of the user stay out of it
    home.mkdir()
    # a folder with the levels alone: the game would load the old pack too, and fail on a broken tile of it
    stage = tmp / "game"
    stage.mkdir()
    for folder in {level.parts[0] for level in levels}:
        (stage / folder).symlink_to(game / folder)
    originals = game / "texture/original"
    originals.mkdir(parents=True, exist_ok=True)
    # The tiles are made by the CPU: the software renderer is enough, and under WSL the game would take the GPU
    # through D3D12
    env = dict(os.environ, HOME=str(home), OL_DUMP_TEXTURES="1", SDL_AUDIODRIVER="dummy", GALLIUM_DRIVER="llvmpipe",
               LIBGL_ALWAYS_SOFTWARE="1")
    env.setdefault("XAUTHORITY", str(Path.home() / ".Xauthority"))
    drivers = ["offscreen", None]  # an SDL without the offscreen driver: with a window
    tiles, failed = [], []
    for n, level in enumerate(levels, 1):
        say("export %s (%d/%d)" % (level, n, len(levels)))
        for driver in list(drivers):
            e = dict(env, SDL_VIDEODRIVER=driver) if driver else env
            try:
                code, text = output([binary, "-l", level], cwd=stage, env=e, timeout=300)
            except subprocess.TimeoutExpired:
                code, text = 1, "no end after 5 minutes"
            found = re.findall(r"^save (texture/original/.*\.png)$", text, re.M)
            if code == 0 and found:
                drivers = [driver]
                for f in found:
                    tiles.append(originals / Path(f).name)
                    shutil.copyfile(stage / f, tiles[-1])
                break
        else:
            say("\n".join(text.splitlines()[-15:]))
            say("no tiles from %s" % level)
            failed.append(str(level))
    return tiles, failed


def is_whole(png):
    """Is it there to its end (a stop may cut the last one)?"""
    try:
        with open(png, "rb") as f:
            f.seek(-12, os.SEEK_END)
            return f.read()[4:8] == b"IEND"
    except OSError:
        return False


def upscale(upscaler, tiles, work, tmp, cpu):
    """Upscales the tiles x4 into work/out, the ones there from an earlier run stay."""
    out, src, keep = work / "out", work / "in", work / "original"
    shutil.rmtree(src, ignore_errors=True)
    for d in (out, src, keep):
        d.mkdir(parents=True, exist_ok=True)
    todo = []
    for tile in tiles:
        old = keep / tile.name
        if is_whole(out / tile.name) and old.is_file() and old.read_bytes() == tile.read_bytes():
            continue
        (out / tile.name).unlink() if (out / tile.name).exists() else None
        shutil.copyfile(tile, old)
        shutil.copyfile(tile, src / tile.name)
        todo.append(out / tile.name)
    if len(todo) < len(tiles):
        say("%d of %d tiles are there from the last run" % (len(tiles) - len(todo), len(tiles)))
    if not todo:
        return
    say("upscale %d tiles x4 with %s" % (len(todo), upscaler.model))

    log = tmp / "upscaler.log"
    start = time.time()
    with open(log, "wb") as f:
        p = subprocess.Popen(upscaler.command(src, out, cpu), stdin=subprocess.DEVNULL, stdout=f,
                             stderr=subprocess.STDOUT)
    shown = None
    try:
        while True:
            running = p.poll() is None
            done = sum(t.exists() for t in todo)
            if done != shown and (sys.stdout.isatty() or not running):
                left = ", %d min left" % ((time.time() - start) / done * (len(todo) - done) / 60 + 1) if 0 < done < len(todo) else ""
                print("\r  %d/%d%s      " % (done, len(todo), left), end="", flush=True)
                shown = done
            if not running:
                break
            time.sleep(0.5)
    finally:
        print(flush=True)
        if p.poll() is None:
            p.terminate()
            p.wait()
    missing = [t.name for t in todo if not is_whole(t)]  # its exit code doesn't tell
    text = log.read_text(errors="replace")
    for line in re.findall(r"^(?:Real-ESRGAN runs|the GPU gives).*$", text, re.M):
        say("  " + line)
    if missing:
        say("\n".join([l for l in re.split(r"[\r\n]+", text) if l and not re.match(r"^[\d.]+%$", l)][-15:]))
        fail("the upscaler made no %s%s. The pack is as it was" %
             (missing[0], " and %d more" % (len(missing) - 1) if len(missing) > 1 else ""))


def finish_tiles(tiles, work, texture, scale, fmt):
    """Turns the x4 tiles into the ones of the pack and, when all are done, moves them over."""
    done = work / "done"
    shutil.rmtree(done, ignore_errors=True)
    done.mkdir()
    convert = scale != 4 or fmt == "jpg"
    if convert:
        say("to x%d %s" % (scale, fmt))
    made = []
    for tile in tiles:
        src = work / "out" / tile.name
        dst = done / (tile.stem + "." + fmt)
        if convert:
            size = 256 * scale
            code, text = output(["ffmpeg", "-nostdin", "-loglevel", "error", "-y", "-i", src, "-vf",
                                 "scale=%d:%d:flags=lanczos" % (size, size)] +
                                (["-q:v", "3"] if fmt == "jpg" else ["-pix_fmt", "rgba"]) + [dst])
            if code:
                fail("%s\nffmpeg failed on %s. The pack is as it was" % (text, src.name))
        else:
            shutil.copyfile(src, dst)
        made.append(dst)
    for f in made:
        os.replace(f, texture / f.name)
        # the tile of an older pack, the game would take the PNG of the two
        other = texture / (f.stem + (".png" if fmt == "jpg" else ".jpg"))
        if other.exists():
            other.unlink()
    shutil.rmtree(work)


def main():
    if sys.argv[1:2] == ["--worker"]:
        return worker(*sys.argv[2:])

    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("game", nargs="?", type=Path, help="the game folder, with data/ in it")
    parser.add_argument("--check", action="store_true",
                        help="only check: exit 0 when all is there, 1 when something is missing, 2 when the system can't do it")
    parser.add_argument("-y", "--yes", action="store_true", help="install what is missing without asking")
    parser.add_argument("--originals", action="store_true", help="only write the original tiles, no upscaling")
    parser.add_argument("--scale", type=int, choices=(2, 4), default=4,
                        help="4 (default) or 2 (the x4 result scaled down, a quarter of the texture memory)")
    parser.add_argument("--format", choices=("jpg", "png"), default="jpg",
                        help="jpg (default, about a tenth of the size, the cut-outs come from the original tiles) or png")
    parser.add_argument("--model", default="realesrgan-x4plus", help="realesrgan-x4plus (default) or realesrgan-x4plus-anime")
    parser.add_argument("--upscaler", default="auto",
                        help="auto (default), ncnn (the package of Python) or the path of realesrgan-ncnn-vulkan")
    parser.add_argument("--cpu", action="store_true", help="keep the ncnn package of Python off the GPU")
    args = parser.parse_args()

    if platform.system() != "Linux":
        fail("This script is for Linux and WSL, this system is %s." % platform.system(), 2)
    os.environ["PATH"] = os.environ.get("PATH", "") + ":/usr/sbin:/sbin"  # ldconfig

    if not args.check:  # the folder first, before any download
        if not args.game:
            parser.error("the game folder is missing")
        if not args.game.is_dir():
            fail("no such folder: %s" % args.game)
        game_dir = args.game.resolve()
        levels = find_levels(game_dir)
        if not levels:
            fail("no levels (.PHD, .TR2, .TR4) in the data folder of %s" % game_dir)
        texture = game_dir / "texture"
        try:
            texture.mkdir(exist_ok=True)
        except OSError as e:
            fail(str(e))
        if not os.access(texture, os.W_OK):
            fail("can't write to %s" % texture)

    # what is missing
    game = Game()
    upscaler = None if args.originals else Upscaler(args.upscaler, args.model)
    needs, todo = [], []
    if game.missing and not game.can_build():
        needs.append("build")
    if upscaler:
        needs += upscaler.needs()
        if (args.scale != 4 or args.format == "jpg") and not shutil.which("ffmpeg"):
            needs.append("ffmpeg")
    todo += ["install " + NAMES[n] for n in needs]
    libraries = game.missing_libraries()
    if libraries:
        todo.append("install the libraries of OpenLara (%s)" % libraries)
    if game.missing:
        todo.append("build %s" % game.bin)
    if upscaler:
        todo += upscaler.steps()

    command = None
    manager = next((m for m in PACKAGES if shutil.which(m)), None)
    if needs and manager:
        sudo = "sudo " if os.getuid() and shutil.which("sudo") else ""
        command = INSTALL[manager].format(s=sudo) + "".join(" " + PACKAGES[manager][n] for n in needs)
    if todo:
        say("Missing, to do:")
        for t in todo:
            say("  - " + t)
        if command:
            say("Install command: " + command)
        if args.check:
            sys.exit(1)
        if needs and not manager:
            fail("No known package manager (apt, dnf, zypper, pacman): install the above, then start again.")
        if not args.yes:
            try:
                answer = input("Do it now? [y/N] ")
            except EOFError:
                answer = ""
            if answer.strip().lower() not in ("y", "yes"):
                fail("Nothing installed.")

    with tempfile.TemporaryDirectory(prefix="openlara-") as tmp:
        tmp = Path(tmp)
        if command and subprocess.call(command, shell=True):
            fail("the packages were not installed")
        if game.missing:
            game.build()
        if libraries or game.missing:
            game.install_libraries()
        if upscaler:
            upscaler.install(tmp)
            upscaler.test()
        if args.check:
            say("All that the texture pack needs is there%s." %
                (" (upscaler: %s)" % (upscaler.exe or "ncnn of Python") if upscaler else ""))
            return

        tiles, failed = export(game.bin, game_dir, levels, tmp)
        if not tiles:
            fail("no level gave its tiles, see the messages above")
        if upscaler:
            work = texture / (".pack-" + args.model)
            upscale(upscaler, tiles, work, tmp, args.cpu)
            finish_tiles(tiles, work, texture, args.scale, args.format)
            say("the texture pack is in %s" % texture)
        else:
            say("the original tiles are in %s" % (texture / "original"))
        if failed:
            fail("without these levels: " + " ".join(failed))


if __name__ == "__main__":
    signal.signal(signal.SIGTERM, lambda *_: sys.exit(143))
    try:
        main()
    except KeyboardInterrupt:
        fail("stopped", 130)
