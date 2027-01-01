#!/usr/bin/env python3
"""launcher.py -- recomplauncher.json, and what it says of Setup and of the game (port/README.md, "For a launcher")

    python3 port/tests/launcher.py [--write] [--schema=FILE]    the file by itself: the settings are those of port/sys/settings.c, the discs and programs exist.
                                                                --write: puts the settings into it. --schema: also against the launcher's own description (wants jsonschema)
    python3 port/tests/launcher.py run DOWNLOAD DISC            Setup does what the launcher is told: builds, sees that it is built, says what is wrong with a file, starts the game.
                                                                DOWNLOAD: the folder of an unpacked one, for the system that this runs on
"""
import json
import os
import re
import shutil
import signal
import subprocess
import sys
import tempfile
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SETTINGS = ROOT / "port/sys/settings.c"
FILE = ROOT / "recomplauncher.json"
PAGES = {"SCREEN": "Screen", "FILTERS": "Filters", "SOUND": "Sound", "CONTROLLER": "Controller", "MAP": "Map", "SETTINGS": "Settings"}
ANDROID = {"touch", "touchsize", "touchtransparency"}           # and the page of the second screen, which PAGES leaves out
OWN_DISCS = {"language"}                                        # offers only the languages of the discs that are there, which no launcher knows
NUMBERS = {"ZOOM_USUAL": 2, "COLOUR_MIDDLE": 5, "VOLUME_FULL": 10, "COLOURS_ORIGINAL": 0}
AT_START = {"windowFull": 1}                                    # sys/main.c: a game that Setup has built begins with the whole screen


def first_value(name):
    if name in AT_START:
        return AT_START[name]
    for file in sorted((ROOT / "port").glob("*/*.c")):
        for line in file.read_text().splitlines():
            line = line.split("//")[0]
            if re.match(r"(volatile )?int\b[^(]*\b%s\b" % name, line):
                value = re.search(r"\b%s\s*=\s*(\w+)" % name, line)
                return 0 if not value else int(value[1]) if value[1].isdigit() else NUMBERS[value[1]]
    raise SystemExit(f"launcher: no {name} in the source")


def settings():
    text = SETTINGS.read_text()
    lists = {name: re.findall(r'\{ "([^"]+)", "([^"]+)"', body) for name, body in re.findall(r"choice_t (\w+)\[\] = \{(.*?)\n?\};", text, re.S)}
    rows = re.findall(r'\{ \.name = "(\w+)", \.page = PAGE_(\w+),(?: \.heading = "([^"]+)",)? \.label = "([^"]+)", \.value = &(\w+), (.*?)\n\s*\.help = \{ "([^"]*)", "([^"]*)" \}', text, re.S)
    made = []
    for name, page, _, label, variable, rest, *help_lines in rows:
        if page not in PAGES or name in ANDROID | OWN_DISCS:
            continue
        row = {"id": name, "label": label, "help": " ".join(help_lines).strip().replace("#", "Square (the button for tools)"), "group": PAGES[page]}
        value = first_value(variable)
        choices = re.search(r"\.choices = (\w+)", rest)
        if choices:
            words = lists[choices[1]]
            row["choices"] = [{"label": said, "set": {name: word}} for word, said in words]
            row["defaults"] = {name: words[value][0]}
        else:
            middle = 5 if "COLOUR_ROW" in rest else 0
            row["slider"] = {"key": name, "min": -middle, "max": 10 - middle, "step": 1, "format": "%d"}
            row["defaults"] = {name: str(value - middle)}
        made.append(row)
    return made


def show(value, depth=0):
    """As json.dumps with an indent, but what fits on a line stays on one."""
    line = json.dumps(value, ensure_ascii=False)
    if not isinstance(value, (dict, list)) or len(line) + 2 * depth <= 130 and depth:
        return line
    inner = "  " * (depth + 1)
    if isinstance(value, dict):
        parts = [f"{json.dumps(k)}: {show(v, depth + 1)}" for k, v in value.items()]
    else:
        parts = [show(v, depth + 1) for v in value]
    return ("{}" if isinstance(value, dict) else "[]")[0] + "\n" + inner + (",\n" + inner).join(parts) + "\n" + "  " * depth + ("}" if isinstance(value, dict) else "]")


def check_file(options):
    told = json.loads(FILE.read_text())
    right = settings()
    if "--write" in options:
        told["settings"] = right
        FILE.write_text(show(told) + "\n")
    wrong = []
    if told.get("settings") != right:
        wrong.append("the settings are not those of port/sys/settings.c: port/tests/launcher.py --write")
    packing = (ROOT / "port/setup/make-setup.sh").read_text()
    for program in told["start"]["program"] + told["prepare"]["program"]:
        if f'/{program.split("/")[-1]}"' not in packing and not program.endswith(".app"):
            wrong.append(f"make-setup.sh makes no {program}")
    serials = told["inputs"][0]["check"]["ids"]
    discs = (ROOT / "port/sys/anydisc.c").read_text() + (ROOT / "port/README.md").read_text() + (ROOT / "README.md").read_text()
    wrong += [f"{serial} is not a disc of ours" for serial in serials if serial not in discs]
    if len(serials) != 6 or len(told["inputs"][0]["dumps"]) != 6:
        wrong.append("there are six discs")
    for option in options:
        if option.startswith("--schema="):
            import jsonschema
            rules = json.loads(Path(option[9:]).read_text())
            wrong += [f"{'/'.join(map(str, e.absolute_path))}: {e.message}" for e in jsonschema.validators.validator_for(rules)(rules).iter_errors(told)]
            print("compared with the launcher's schema")
    for line in wrong:
        print("WRONG", line)
    print(f"recomplauncher.json: {len(right)} settings, {len(serials)} discs; {len(wrong)} wrong")
    return bool(wrong)


# ===== Setup as the launcher starts it =====

def program(download, names):
    """As the launcher chooses: the first one for this system."""
    for name in names:
        path = Path(download).resolve() / name
        if path.exists() and (path.suffix == ".exe") == (os.name == "nt"):
            return str(path / "Contents/MacOS/holmcross-setup" if path.suffix == ".app" else path)
    raise SystemExit(f"launcher: no program for this system in {download}")


def end_tree(process):
    if os.name == "nt":
        subprocess.run(["taskkill", "/F", "/T", "/PID", str(process.pid)], stdout=subprocess.DEVNULL, check=False)
    else:
        os.killpg(process.pid, signal.SIGKILL)
    process.wait()


def players_folder():
    """On Windows a program does not find the player's folder in a variable, so the real one is compared."""
    folder = Path.home() / "Saved Games/Wild Arms"
    return sorted((str(p), p.stat().st_mtime) for p in folder.rglob("*")) if os.name == "nt" else []


def run(download, disc):
    place = Path(tempfile.mkdtemp(prefix="launcher tést "))             # with a space and an accent, as a player's folders have them
    install, data = place / "install", place / "install/recompdata"
    data.mkdir(parents=True)
    (install / ".recomplauncher-tmp").mkdir()
    home = place / "home"
    home.mkdir()
    environment = {**os.environ, "RECOMPLAUNCHER": "1", "RECOMPLAUNCHER_DATA": str(data), "TMPDIR": str(install / ".recomplauncher-tmp"), "HOME": str(home), "LC_ALL": "C.UTF-8"}
    environment.pop("XDG_DATA_HOME", None)
    environment.pop("WILDARMS_DATA", None)
    told = json.loads((Path(download) / FILE.name).read_text())
    builder, player = program(download, told["prepare"]["program"]), program(download, told["start"]["program"])
    wrong = 0
    before = players_folder()

    def fill(words, copy):
        return [w.replace("{data}", str(data)).replace("{input:game}", str(copy)) for w in words if copy or "{input:" not in w]

    def prepare(copy, seconds=900):
        done = subprocess.run([builder, *fill(told["prepare"]["args"], copy)], cwd=Path(builder).parent, env=environment, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                              stderr=subprocess.STDOUT, timeout=seconds, encoding="utf-8")
        lines = done.stdout.splitlines()
        return done.returncode, lines, [float(line.split()[1]) for line in lines if line.startswith("progress ")]

    def expect(what, good, seen=""):
        nonlocal wrong
        wrong += not good
        print(("good " if good else "WRONG ") + what + ("" if good else f": {seen}"), flush=True)

    image = place / "my disc.bin"
    (os.link if os.name == "nt" else os.symlink)(Path(disc).resolve(), image)
    sheet = place / "my disc.cue"
    sheet.write_text(f'FILE "{image.name}" BINARY\n  TRACK 01 MODE2/2352\n    INDEX 01 00:00:00\n')
    packed = place / "packed.bin"
    packed.write_bytes(b"PK\3\4" + bytes(5000))

    code, lines, _ = prepare(packed)
    expect("a wrong file", code and any(line.startswith("wrong-input game ") and len(line) > 30 for line in lines), (code, lines))
    code, lines, _ = prepare(place / "gone.bin")
    expect("no such file", code and any(line.startswith("wrong-input game ") for line in lines), (code, lines))
    code, lines, _ = prepare(None)
    expect("no copy yet", code and any(line.startswith("wrong-input game ") for line in lines), (code, lines))

    # the launcher's "Cancel" ends all of it at once
    half = subprocess.Popen([builder, *fill(told["prepare"]["args"], image)], cwd=Path(builder).parent, env=environment, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                            text=True, start_new_session=True)
    for line in half.stdout:
        if line.startswith("progress ") and float(line.split()[1]) > 0.2:
            break
    end_tree(half)
    done = Path(fill(told["prepare"]["done"], None)[0])
    expect("ended half way", not done.exists())

    began = time.time()
    code, lines, numbers = prepare(image)
    expect(f"built, in {time.time() - began:.0f} s", not code and numbers == sorted(numbers) and numbers[-1] == 1 and len(set(numbers)) > 20 and done.exists(), (code, lines[-12:]))
    expect("nothing is left of the building", sorted(p.name for p in done.parent.iterdir() if p.name.startswith("setup-")) == ["setup-files.txt", "setup-log.txt"],
           sorted(os.listdir(done.parent)))
    began = time.time()
    for what, copy in (("the same file", image), ("no file", None), ("its .cue", sheet)):
        code, lines, numbers = prepare(copy)
        expect(f"already built, with {what}", not code and len({n for n in numbers if 0 < n < 1}) < 2 and numbers[-1] == 1, (code, lines))
    print(f"     {(time.time() - began) / 3:.1f} s each")

    # every setting at its last value, as the launcher writes them
    file = data / "settings.txt"
    last = [row["choices"][-1]["set"] if "choices" in row else {row["slider"]["key"]: str(row["slider"]["max"])} for row in told["settings"]]
    file.write_text("".join(f"{key} = {value}\n" for row in last for key, value in row.items()))
    words = [player, *fill(told["start"]["args"], image), "--window", "--frames=400"]
    quiet = {**environment, "SDL_VIDEODRIVER": "dummy", "SDL_AUDIODRIVER": "dummy"}
    game = subprocess.run(words, cwd=Path(player).parent, env=quiet, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=120, encoding="utf-8")
    written = sorted(p.relative_to(data).as_posix() for p in data.rglob("*") if p.is_file() and p.relative_to(data).parts[0] != "game")
    expect("the game plays, with options of its own", not game.returncode and "logs/log.log" in written, (game.returncode, game.stdout[-1500:], written))
    print("     it wrote", *written)
    log = (data / "logs/log.log").read_text(errors="replace") if "logs/log.log" in written else ""
    expect(f"it takes all {len(last)} settings", "cannot be" not in log and "no option" not in log and "settings.txt" in written, [line for line in log.splitlines() if "settings:" in line])
    # when the launcher ends what it has started, the game is gone too
    plays = subprocess.Popen(words[:-1], cwd=Path(player).parent, env=quiet, stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    time.sleep(5)
    going = plays.poll() is None
    plays.kill()
    plays.wait()
    time.sleep(1)
    ours = next(p for p in done.parent.rglob("*") if p.name in ("Holmcross.exe", "Holmcross", "wild-arms") and p.is_file())
    try:
        ours.open("r+b").close()                                        # not while it runs
        ended = True
    except OSError:
        ended = False
    expect("the game plays on, and ends with it", going and ended, (going, ended))
    outside = [str(p.relative_to(place)) for p in place.rglob("*") if p.is_file() and install not in p.parents and p not in (image, sheet, packed)]
    outside += players_folder() if players_folder() != before else []
    expect("nothing outside the launcher's folder", not outside, outside)

    app = done.parent / "Holmcross.app/Contents/MacOS"                   # a Mac's program is in a folder
    changed = next(p for p in (app if app.exists() else done.parent).iterdir() if p.is_file() and not p.name.startswith("setup-") and p.suffix not in (".txt", ".sh"))
    with changed.open("ab") as file:
        file.write(b"x")
    code, lines, numbers = prepare(image)
    expect(f"a damaged {changed.name} is built again", not code and len(set(numbers)) > 20, (code, lines[-5:]))
    shutil.rmtree(place, ignore_errors=True)
    print("wrong:", wrong)
    return bool(wrong)


if __name__ == "__main__":
    words = sys.argv[1:]
    sys.exit(run(words[1], words[2]) if words[:1] == ["run"] else check_file(words))
