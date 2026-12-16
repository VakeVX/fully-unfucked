#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Fully Unfucked: finds and cleans up the duplicated "Fully Catered" story mission (build 1.0.2.1 story saves).

  unfuck.py check PATH [PATH ...]     read-only: says whether a save has the duplicate, and what to do
  unfuck.py tidy  SAVE --out DIR      optional, after the in-game fix: tidies the mission list (writes a copy)

PATH can be a save folder (SARCnnnn~...), its vN folder, its data file "0", or a folder of saves.
Saves are read with Save Garage's engine (GPL-3.0) and the keys file Save Garage uses; neither is included here.
Nothing here is sent anywhere, and "check" never writes.
"""
import argparse
import glob
import json
import os
import re
import shutil
import sys

__version__ = "1.0.0"

# Story-flow nodes and content name hashes for Chapter 4 "Fully Catered" (build 1.0.2.1).
FC_NODES = {
    0xD9573744: "Fully Catered (variant after Close Surveillance, content a28a5f4d)",
    0xBF3459D5: "Fully Catered (variant after Delivery Method, content af46f8c6)",
    0x8DBD397B: "Fully Catered (third variant, content 36e707dc)",
}
PASS_NODE = 0xD9573744          # the variant whose live pass was confirmed in game
JOIN_NODE = 0x7D3C5DB2          # where the variants join; finished once Fully Catered is done
TEAM_BUILDING = 0x23DCA5C3
FC_CONTENT = {"a28a5f4d": 0xD9573744, "af46f8c6": 0xBF3459D5, "36e707dc": 0x8DBD397B}

# Save blocks (script save block name hashes) and the keys read from them.
BLK_FLOW, BLK_COMP, BLK_DISC = 0xD9851844, 0x5299E475, 0x940E954D
FLOW_VERSION, FLOW_ID = 4099, 0x5B5EEFFE
DISC_SEEN, DISC_DONE = 256, 384     # mission list entry: on offer / done

TESTED_SAVE_GARAGE = "d0767100bb1b1a8817f36f81c9ddcfd7abe74407"


class Fail(Exception):
    pass


# ---------------------------------------------------------------- codec (Save Garage)

def load_codec(sg_dir, keys_file):
    eng = os.path.join(sg_dir or "", "engine")
    if not os.path.isfile(os.path.join(eng, "xboxsave.py")):
        raise Fail("Save Garage not found: give --save-garage (the folder that has engine/xboxsave.py) "
                   "or set SAVE_GARAGE")
    if not keys_file or not os.path.isfile(keys_file):
        raise Fail("keys not found: give --keys (the keys file Save Garage uses, see its README) or set SAVE_KEYS")
    sys.path.insert(0, eng)
    try:
        import xboxsave as X
        import money
    except ImportError as e:
        raise Fail("cannot load Save Garage's engine (%s); install its requirements.txt" % e)
    for mod, names in ((X, ("parse_keys", "decode", "encode", "check_jsav", "save_game_header")),
                       (money, ("_load", "_sec", "_rebuild"))):
        missing = [n for n in names if not hasattr(mod, n)]
        if missing:
            raise Fail("this Save Garage version lacks %s; tested with commit %s"
                       % (", ".join(missing), TESTED_SAVE_GARAGE[:12]))
    with open(keys_file, "rb") as f:
        keys = X.parse_keys(f.read())   # Save Garage checks the keys' fingerprint
    return X, money, keys


class Save:
    def __init__(self, codec, data_file):
        self.X, self.money, self.keys = codec
        self.path = data_file
        with open(data_file, "rb") as f:
            self.raw = f.read()
        self.jsav, _ = self.X.decode(self.raw, self.keys)
        self.ents, self.secs, self.gaps, self.head, self.tail = self.money._load(self.jsav)

    @property
    def title(self):
        return self.raw[0x28:0x128].decode("utf-16le", "replace").split("\0")[0]

    def index(self, block):
        return self.money._sec(self.ents, block)

    def block(self, block):
        o = json.loads(self.secs[self.index(block)])
        w = list(list(o.values())[0].values())[0]
        return w.get("$0x45a134ec", w)

    def state(self):
        fl = self.block(BLK_FLOW)["$0xb1c573d9"]
        hdr = fl["$0x34a340f1"]
        if hdr["$0x53149a19"] != FLOW_VERSION or hdr["$0xe30a73b2"] & 0xFFFFFFFF != FLOW_ID:
            raise Fail("unexpected story flow header: is this a build 1.0.2.1 story save?")
        active = {e["$0xe30a73b2"] & 0xFFFFFFFF for e in fl["$0xaabfe8db"]}
        finished = {e["$0xe30a73b2"] & 0xFFFFFFFF for e in fl["$0xe528edb8"]}
        disc = {e["$0xacec22be"]["$data"][2:]: e["$0x56df0684"] for e in self.block(BLK_DISC)["$0xe7c7e525"]}
        comp = {e["$0xea0ddfb4"]["$data"][2:]: e["$0x56a4ee91"] for e in self.block(BLK_COMP)["$0x7ed0c5af"]}
        return active, finished, disc, comp

    def encode(self, secs):
        new = self.money._rebuild(self.head, self.ents, secs, self.gaps, self.tail, 0)
        self.X.check_jsav(new)
        out = self.X.encode(new, self.raw, self.keys)
        back, _ = self.X.decode(out, self.keys)
        if back != new:
            raise Fail("re-encoded save does not read back the same; nothing written")
        return out, self.X.save_game_header(out)


# ---------------------------------------------------------------- diagnosis (pure, unit-tested)

NOT_REACHED, SINGLE, DUPLICATE, DUPLICATE_UNTESTED, DONE = "not-reached", "single", "duplicate", \
    "duplicate-untested", "done"


def classify(active, finished, disc, comp):
    """Returns (verdict, details) from the flow's active/finished node sets and the list/completion maps."""
    live = sorted(n for n in FC_NODES if n in active)
    done = JOIN_NODE in finished or any(c in comp for c in FC_CONTENT)
    info = {"active_variants": live, "done": done,
            "list": {c: disc[c] for c in FC_CONTENT if c in disc},
            "completions": [c for c in FC_CONTENT if c in comp],
            "team_building_on_offer": TEAM_BUILDING in active}
    if len(live) >= 2:
        return (DUPLICATE if PASS_NODE in live else DUPLICATE_UNTESTED), info
    if len(live) == 1:
        return SINGLE, info
    if done:
        info["tidy"] = tidy_plan(active, disc, comp)
        return DONE, info
    return NOT_REACHED, info


def tidy_plan(active, disc, comp):
    """What 'tidy' would change in the mission list of a save where Fully Catered is done."""
    plan = []
    for c, node in FC_CONTENT.items():
        if c not in disc:
            continue
        if c in comp and disc[c] == DISC_SEEN:
            plan.append(("mark-done", c))
        elif c not in comp and node not in active:
            plan.append(("remove", c))
    return plan


# ---------------------------------------------------------------- commands

def find_data_files(path):
    """Save data files ('0') under PATH, newest vN per save folder."""
    if os.path.isfile(path):
        return [path]
    if os.path.isfile(os.path.join(path, "0")):
        return [os.path.join(path, "0")]
    out = []
    saves = set(glob.glob(os.path.join(glob.escape(path), "**", "SARC*"), recursive=True))
    if os.path.basename(os.path.normpath(path)).startswith("SARC"):
        saves.add(path)
    for save in sorted(saves):
        vs = [v for v in glob.glob(os.path.join(save, "v*", "0"))]
        vs.sort(key=lambda p: int(re.sub(r"\D", "", os.path.basename(os.path.dirname(p))) or 0))
        if vs:
            out.append(vs[-1])
    if not out and os.path.basename(os.path.normpath(path)).startswith("SARC"):
        raise Fail("%s has no vN/0 file" % path)
    return out


def save_name(data_file):
    parts = os.path.normpath(data_file).split(os.sep)
    for p in reversed(parts):
        if p.startswith("SARC"):
            return p.split("~")[0]
    return data_file


ADVICE = {
    DUPLICATE: "DUPLICATE: two Fully Catered variants are active at once. This is the bug.\n"
               "    Fix it in game with ViceHook: load this save, stay in free roam (do NOT start the mission),\n"
               "    then run  flow pass D9573744  and save to a NEW slot. See README, 'The fix'.",
    DUPLICATE_UNTESTED: "DUPLICATE (untested combination): several Fully Catered variants are active, but not the\n"
                        "    one this fix was tested on. Please open an issue with this output; don't pass blindly.",
    SINGLE: "OK: exactly one Fully Catered variant is active. Nothing to fix; play the mission.",
    DONE: "OK: Fully Catered is done in this save.",
    NOT_REACHED: "OK: this save has not reached Fully Catered (or the flow moved past it differently).",
}


def cmd_check(args, codec):
    files = []
    for p in args.paths:
        files += find_data_files(p)
    if not files:
        raise Fail("no saves found under " + ", ".join(args.paths))
    worst = 0
    for f in files:
        try:
            s = Save(codec, f)
            verdict, info = classify(*s.state())
        except Fail:
            raise
        except Exception as e:  # one unreadable save must not hide the others
            print("%-9s  cannot read: %s" % (save_name(f), e))
            worst = max(worst, 1)
            continue
        print("%-9s  %s" % (save_name(f), s.title))
        if args.verbose or verdict != NOT_REACHED:
            for n in info["active_variants"]:
                print("    active: %08X  %s" % (n, FC_NODES[n]))
            if info["list"]:
                print("    mission list: " + ", ".join("%s=%d" % kv for kv in info["list"].items()))
        print("    " + ADVICE[verdict])
        if verdict == DONE:
            if info["tidy"]:
                print("    The mission list still has leftover entries; 'tidy' can clean them (optional).")
            if info["team_building_on_offer"]:
                print("    Next: Team Building is on offer.")
        if verdict in (DUPLICATE, DUPLICATE_UNTESTED):
            worst = 2
    return worst


def cmd_tidy(args, codec):
    files = find_data_files(args.save)
    if len(files) != 1:
        raise Fail("give exactly one save folder to tidy (found %d)" % len(files))
    src = files[0]
    s = Save(codec, src)
    active, finished, disc, comp = s.state()
    verdict, info = classify(active, finished, disc, comp)
    if verdict != DONE:
        raise Fail("tidy only works on a save where Fully Catered is already done (this one: %s)" % verdict)
    plan = info["tidy"]
    if not plan:
        print("Nothing to tidy: the mission list is already clean.")
        return 0
    j = s.index(BLK_DISC)
    text = s.secs[j]
    for action, c in plan:
        entry = b'{"$0xacec22be":{"$data":"0x%s"},"$0x56df0684":%d}' % (c.encode(), disc[c])
        if text.count(entry) != 1:
            raise Fail("unexpected mission list layout for %s; nothing written" % c)
        if action == "mark-done":
            text = text.replace(entry, entry.replace(b":%d}" % DISC_SEEN, b":%d}" % DISC_DONE))
        else:
            text = _drop_item(text, entry)
            text = _drop_item(text, b'{"$data":"0x%s"}' % c.encode(), every=True)
            if c.encode() in text:
                raise Fail("could not remove every list entry for %s; nothing written" % c)
        print("  %s %s" % ("mark as done:" if action == "mark-done" else "remove:      ", c))
    json.loads(text)
    secs = list(s.secs)
    secs[j] = text
    blob0, blob1 = s.encode(secs)

    vdir = os.path.dirname(src)
    out_dir = os.path.join(args.out, os.path.basename(os.path.dirname(vdir)), os.path.basename(vdir))
    if os.path.abspath(out_dir) == os.path.abspath(vdir):
        raise Fail("--out must not be the save's own folder")
    os.makedirs(out_dir, exist_ok=True)
    for name in os.listdir(vdir):
        if name not in ("0", "1") and os.path.isfile(os.path.join(vdir, name)):
            shutil.copy2(os.path.join(vdir, name), out_dir)
    with open(os.path.join(out_dir, "0"), "wb") as f:
        f.write(blob0)
    with open(os.path.join(out_dir, "1"), "wb") as f:
        f.write(blob1)
    print("Written: %s  (copy its files 0 and 1 over the save's; keep a backup)" % out_dir)
    return 0


def _drop_item(text, item, every=False):
    """Removes ITEM from the JSON array it is in, with its comma."""
    n = 0
    for pat in (b"," + item, item + b",", item):
        while pat in text:
            text = text.replace(pat, b"", 1)
            n += 1
            if not every:
                return text
    if not n:
        raise Fail("list entry not found; nothing written")
    return text


def main(argv=None):
    ap = argparse.ArgumentParser(prog="unfuck", description=__doc__.split("\n")[0])
    ap.add_argument("--version", action="version", version="%(prog)s " + __version__)
    ap.add_argument("--save-garage", default=os.environ.get("SAVE_GARAGE"),
                    help="Save Garage folder (has engine/xboxsave.py); or env SAVE_GARAGE")
    ap.add_argument("--keys", default=os.environ.get("SAVE_KEYS"),
                    help="the keys file Save Garage uses (see its README); or env SAVE_KEYS")
    sub = ap.add_subparsers(dest="cmd", required=True)
    c = sub.add_parser("check", help="read-only diagnosis")
    c.add_argument("paths", nargs="+")
    c.add_argument("-v", "--verbose", action="store_true", help="details for every save")
    t = sub.add_parser("tidy", help="after the in-game fix: clean leftover mission list entries (writes a copy)")
    t.add_argument("save")
    t.add_argument("--out", required=True, help="folder for the tidied copy")
    args = ap.parse_args(argv)
    try:
        codec = load_codec(args.save_garage, args.keys)
        return cmd_check(args, codec) if args.cmd == "check" else cmd_tidy(args, codec)
    except Fail as e:
        print("unfuck: " + str(e), file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
