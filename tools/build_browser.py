#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Build the BB37 browser player: this repository's own firmware as WebAssembly, and the page that plays it.

    python3 tools/build_browser.py --build-number 871 --binaryen DIR --out build/browser
    node tests/browser_player.mjs build/browser/player

Needs clang and wasm-ld (LLVM 18 or newer) and Binaryen's wasm-opt (`npm install binaryen` in DIR). The sources are
copied to OUT/stage and prepared there as board/build.py prepares them for the instrument; the headers in web/device
then take the place of the ones that touch the chip. No firmware file is changed. OUT/player is the finished page.
"""
import argparse
import base64
import hashlib
import importlib.util
import json
from pathlib import Path
import re
import shutil
import subprocess
import sys

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
SMK = not (ROOT / "board/fm1_board.inc").exists()
ASM = re.compile(r'__asm__\s+volatile\s*\(\s*"(?:csync|ssync|cli|csync\\n\\tsti)"[^;]*\);')
UNITS = ["synth/telegram101.c", "synth/presets.c", "synth/fx101.c", "synth/store101.c", "synth/catalog101.c",
         "synth/midi101.c", "synth/clock101.c", "synth/clockout101.c", "synth/miditrs101.c", "synth/scope101.c",
         "synth/perform101.c", "dillo/layer303.c", "dillo/phrase303.c", "vendor/bb/bb_core.c", "vendor/bb/bb_dillo.c",
         "vendor/bb/x0x/bass303.c", "conductor/launch.c", "conductor/mixer.c", "drums/layer808.c",
         "vendor/bb/x0x/drum808.c", "pi32/runtime.c"]


def sha(data):
    return hashlib.sha256(data).hexdigest()


def once(text, old, new):
    if text.count(old) != 1:
        raise SystemExit(f"Expected this once, found it {text.count(old)} times: {old}")
    return text.replace(old, new)


def firmware_builder():
    sys.path.insert(0, str(ROOT / "board"))
    spec = importlib.util.spec_from_file_location("board_build", ROOT / "board/build.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def stage(out, builder):
    board, chip, hal = out / "stage/board", out / "stage/chip/src", out / "stage/chip/hal"
    shutil.copytree(ROOT / "board", board, ignore=shutil.ignore_patterns("vendor", "__pycache__"))
    for part in ("synth", "dillo", "conductor", "drums", "vendor", "pi32", "tools/model-headers", "web/device"):
        shutil.copytree(ROOT / part, out / "stage" / part)
    shutil.copytree(ROOT / "board/vendor/firmware/stub", board / "vendor/firmware/stub")
    for part in (hal, chip):
        shutil.copytree(ROOT / "board/vendor/firmware" / part.name, part)
    usb = builder.stage_usb_identity(builder.stage_usb_tx(builder.stage_clock((chip / "usb.c").read_text())))
    usb = once(usb, "static USB_COLD void ep0_service(void)",
               '#include "board/usb_diag.inc"\n\nstatic USB_COLD void ep0_service(void)')
    (chip / "usb.c").write_text(usb)
    (chip / "ota.c").write_text(builder.stage_ota((chip / "ota.c").read_text()))
    (chip / "elite_ota_loader.inc").write_text(builder.loader_header(bytes(48)))   # no updates here: no loader
    keys = hal / ("smk_input.h" if SMK else "fm1_input.h")
    text = keys.read_text()
    text = once(text, "static void fm1_input_tick(void)\n{", "static void fm1_input_tick(void);\nstatic void fm1_input_scan_chip(void)\n{")
    keys.write_text(text)
    shutil.copytree(ROOT / "web/device", hal, dirs_exist_ok=True)
    main = board / "main.c"
    main.write_text(once(main.read_text(), "    for (;;) {\n        update_clock();",
                         "    for (;;) {\n        web_yield();\n        update_clock();"))
    for file in [*board.iterdir(), *chip.iterdir(), *hal.iterdir()]:
        text = file.read_text() if file.suffix in (".c", ".h", ".inc") else ""
        if "__asm__" in text:
            file.write_text(ASM.sub("((void)0);", text))
    builder.font_header(ROOT / "board/vendor/font/ter-u16n.bdf", chip / "font.inc")
    banks = [ROOT / "build/synth-presets/factory_synth_phrases.inc", ROOT / "build/band-presets/factory_band_presets.inc"]
    if SMK:
        banks.append(ROOT / "build/percussion-727/percussion_flash.inc")
    for bank in banks:
        manifest = json.loads(bank.with_suffix(".json").read_text()) if bank.with_suffix(".json").exists() else None
        if manifest and sha(bank.read_bytes()) != manifest["include_sha256"]:
            raise SystemExit(f"{bank.name} does not match its manifest")
        shutil.copyfile(bank, chip / bank.name)


def percussion():
    """The Elite's 727 recordings: the bytes, and where the firmware's own directory has them in flash."""
    plan = json.loads((ROOT / "build/percussion-727/plan.json").read_text())
    layer = json.loads((ROOT / "assets/layer727/layer727.json").read_text())
    banks = {name: (ROOT / "assets/layer727" / name).read_bytes() for name in ("compas727.bin", "hanan-cumbia.bin")}
    for name, data in banks.items():
        if sha(data) != plan["bank_sha256"][name]:
            raise SystemExit(f"{name} is not the bank the plan was made for")
    data, places = b"", []
    for clip, source in zip(plan["clips"], layer["clips"], strict=True):
        found = [bank[source["offset"]:source["offset"] + clip["bytes"]] for bank in banks.values()]
        found = [part for part in found if sha(part) == clip["sha256"]]
        if not found:
            raise SystemExit(f"No recording matches {clip['name']}")
        places.append([clip["offset"], len(data), clip["bytes"]])
        data += found[0]
    return data, places


def build(args):
    out = args.out.resolve()
    for part in ("stage", "player"):
        if (out / part).exists():
            shutil.rmtree(out / part)
    out.mkdir(parents=True, exist_ok=True)
    builder = firmware_builder()
    stage(out, builder)
    model = "elite" if SMK else "fm1"
    product = f"{builder.SMK_MODELS[model]['identity']}_{builder.firmware_version(args.build_number) if SMK else builder.firmware_version(args.build_number, model)}"
    flags = ["--target=wasm32", "-std=gnu11", "-ffreestanding", "-fno-builtin", "-fno-common", "-ffunction-sections",
             "-fdata-sections", "-ffp-contract=off", "-O2", "-w", f"-DELITE_BUILD={args.build_number}",
             f'-DFELUCCA_ID="{product}"', "-DELITE_SYNTH_PRESETS=1", "-DELITE_BAND_PRESETS=1", "-DELITE_DILLO=1",
             "-DBASS303_CTRL=1", "-DELITE_DRUMS808=1", "-DCONDUCTOR_DRY_STRIDE=1", "-DELITE_SINGLE_808=1",
             f"-I{out / 'stage'}", f"-I{out / 'stage/board'}", f"-I{out / 'stage/chip/hal'}", f"-I{out / 'stage/chip/src'}",
             *(f"-I{out / 'stage' / part}" for part in ("tools/model-headers", "vendor/bb", "vendor/bb/x0x", "vendor/smk37"))]
    units = [out / "stage" / unit for unit in ["web/device/bb37_web.c", *UNITS]]
    if SMK:
        flags += ["-DBOARD_SMK37=1", "-DELITE_MODEL_NUMBER=0", f'-DSMK_MODEL="{builder.SMK_MODELS[model]["identity"]}"',
                  f'-DELITE_USB_PRODUCT="{builder.SMK_MODELS[model]["identity"]}"', "-DFL_UID=1", "-DELITE_PERCUSSION_727=1"]
        units.append(out / "stage/drums/layer727.c")
    else:
        flags += ["-DBOARD_FM1=1", '-DELITE_USB_PRODUCT="FM-1"']
    objects, running = [], []
    for unit in units:
        obj = out / "stage" / (unit.stem + ".o")
        objects.append(obj)
        running.append((unit, subprocess.Popen([args.clang, *flags, "-c", str(unit), "-o", str(obj)])))
    for unit, process in running:
        if process.wait():
            raise SystemExit(f"{unit.name} did not compile")
    linked, wasm = out / "stage/linked.wasm", out / "stage/bb37.wasm"
    # The first megabyte is left empty: the few chip registers the firmware still writes to fall there.
    subprocess.run([args.wasm_ld, "--no-entry", "--gc-sections", "--strip-all", "--global-base=1048576",
                    "-z", "stack-size=524288", "--initial-memory=34603008", "--max-memory=34603008",
                    *map(str, objects), "-o", str(linked)], check=True)
    subprocess.run([str(args.binaryen / "node_modules/.bin/wasm-opt"), str(linked), "-O2", "--asyncify",
                    "--pass-arg=asyncify-imports@env.web_yield", "--pass-arg=asyncify-ignore-indirect",
                    "--enable-bulk-memory", "--enable-sign-ext", "--enable-mutable-globals", "-o", str(wasm)], check=True)
    player(args, out / "player", wasm.read_bytes(), product)


def player(args, out, wasm, product):
    """The page as a folder for the site, and with --one-file as a page that opens by itself."""
    source = ROOT / "web/player"
    out.mkdir()
    files = {"bb37.wasm": wasm}
    config = {"model": "smk37" if SMK else "fm1", "build": args.build_number, "preview": args.preview}
    if SMK:
        files["recordings.bin"], places = percussion()
        config["flash"] = {"file": "recordings.bin", "places": places}
    for name in ("engine.js", "worklet.js"):
        files[name] = (source / name).read_bytes()
    page = (source / "index.html").read_text()

    def configured(text, settings):
        # "<" is escaped so that no text in here can end the script element
        return once(text, 'id="config">{}<', 'id="config">' + json.dumps(settings).replace("<", "\\u003c") + "<")

    files["index.html"] = configured(page, config).encode()
    commit = subprocess.run(["git", "-C", str(ROOT), "rev-parse", "HEAD"], capture_output=True, text=True, check=True).stdout.strip()
    info = {"product": product, "model": config["model"], "build": args.build_number, "preview": args.preview, "commit": commit,
            "files": {name: sha(data) for name, data in sorted(files.items())}}
    files["build-info.json"] = (json.dumps(info, indent=2) + "\n").encode()
    for name, data in files.items():
        (out / name).write_bytes(data)
        print(f"{out / name} {len(data)} B")
    if args.one_file:
        engine, worklet = files["engine.js"].decode().replace("export class", "class"), files["worklet.js"].decode()
        line = 'import { Session } from "./engine.js";\n'
        config["worklet"] = once(worklet, line, engine)
        config["data"] = {name: base64.b64encode(files[name]).decode() for name in ("bb37.wasm", "recordings.bin") if name in files}
        page = once(page, line, engine)
        for name in re.findall(r'"/fonts/taylor-rushing/([^"]+)"', page):
            font = args.fonts and args.fonts / name
            page = once(page, f'"/fonts/taylor-rushing/{name}"',
                        f'"data:font/{font.suffix[1:]};base64,{base64.b64encode(font.read_bytes()).decode()}"' if font else '"data:,"')
        args.one_file.parent.mkdir(parents=True, exist_ok=True)
        args.one_file.write_text(configured(page, config))
        print(f"{args.one_file} {args.one_file.stat().st_size} B")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--build-number", type=int, required=True)
    parser.add_argument("--binaryen", type=Path, required=True, help="where `npm install binaryen` was run")
    parser.add_argument("--out", type=Path, default=ROOT / "build/browser")
    parser.add_argument("--preview", action="store_true", help="mark the page as a build that is not released")
    parser.add_argument("--one-file", type=Path, help="also write the whole player as this one HTML file")
    parser.add_argument("--fonts", type=Path, help="the site's fonts/taylor-rushing, to put in that file")
    parser.add_argument("--clang", default="clang")
    parser.add_argument("--wasm-ld", default="wasm-ld")
    build(parser.parse_args())
