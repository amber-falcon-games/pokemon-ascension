#!/usr/bin/env python3
"""Pokémon Ascension talent tree editor (F048): a local web app.

  python3 tools/ascension/talent_editor/server.py [--port 8765] [--no-browser]
  (or ./scripts/talent_editor.sh)

Serves the editor at http://127.0.0.1:PORT/ (this machine only). Reads the repo's game sources,
reads and writes data/ascension/talent_editor.json and, on Save mapping, regenerates
data/ascension/talent_trees.json and src/data/ascension/talent_trees.h. It never commits to Git.
"""
import argparse
import copy
import io
import json
import mimetypes
import os
import sys
import threading
import time
import traceback
import webbrowser
from contextlib import redirect_stdout
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import unquote, urlparse

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import model as M          # noqa: E402
import autopop             # noqa: E402
import independent         # noqa: E402
import playtest            # noqa: E402
import sprites             # noqa: E402
from gamedata import tt    # noqa: E402

STATIC = os.path.join(HERE, "static")
GRAPHICS = os.path.join(tt.ROOT, "graphics")
LOCK = threading.Lock()
WATCHED = [M.EDITOR_JSON, tt.JSON_OUT]


class State:
    model = None

    @classmethod
    def get(cls):
        if cls.model is None:
            cls.model = M.Model()
        return cls.model


def token():
    return M.file_token(WATCHED)


def species_view(model, data, sp):
    g = model.game
    if sp not in g.pool:
        raise KeyError(sp)
    mapped = sp in data["species"]
    work = data
    if not mapped:   # an unreviewed draft: the projection of the shared branches
        work = copy.deepcopy(data)
        work["species"][sp] = model.project(work, sp)
    resolved = model.resolve(work, sp)
    issues = model.validate_species(work, sp, resolved)
    try:
        compiled = model.compile_species(work, sp, resolved)
        compile_error = None
    except M.CompileError as e:
        compiled, compile_error = None, str(e)
    members, need, missing = model.family_status(data, g.family_of[sp])
    card = g.species_card(sp)
    card["current_tree"] = g.trees.get(sp)
    return {"card": card, "mapping": work["species"][sp], "saved": mapped, "resolved": resolved,
            "issues": issues, "compiled": compiled, "compile_error": compile_error,
            "coverage": model.coverage(work, sp), "eggs": model.egg_view(work, sp),
            "family": {"members": members, "need": need, "missing": missing,
                       "labels": {s: g.label(s) for s in members}}}


def copy_preview(model, data, sp, src):
    """F062 (D114), F070: sp takes a copy of src's tree as a starting point: its own copies of src's
    branches (only the moves src has on them), with src's levels, rules and choices.
    Lists each move whose level differs from sp's own learnset, each move sp cannot learn, and sp's
    level-up moves the copy leaves out."""
    g = model.game
    if sp not in g.pool or src not in g.pool:
        raise KeyError(src if sp in g.pool else sp)
    work = data
    if src not in data["species"]:
        work = copy.deepcopy(data)
        work["species"][src] = model.project(work, src)
    work = copy.deepcopy(work)
    taken = set(work["branches"])
    own_branches = {}
    for i in range(len(work["species"][src].get("branches", []))):   # sp's own copies (F070)
        if work["species"][src]["branches"][i].get("branch") not in work["branches"]:
            continue
        br, mp = independent.materialize(model, work, src, i)
        root = model.branch_root(br) or "fork"
        nid = independent.fresh_id(sp, root, taken)
        own_branches[nid] = br
        mp["branch"] = nid
        work["species"][src]["branches"][i] = mp
    work["branches"].update(own_branches)
    smap = work["species"][src]
    own = data["species"].get(sp, {})   # its abilities stay its own (an empty list is a choice too)
    mapping = {"branches": [], "decisions": copy.deepcopy(smap.get("decisions", {})),
               "abilities": copy.deepcopy(own["abilities"] if "abilities" in own else g.trees.get(sp, {}).get("abilities", []))}
    levels, moves = [], {}
    for rb in model.resolve(work, src):
        m = next(x for x in smap["branches"] if x["branch"] == rb["branch"])
        nodes = {nid: dict(ov) for nid, ov in m.get("nodes", {}).items()}
        for n in rb["nodes"]:
            moves[n["move"]] = True
            if n["state"] != "included":
                continue
            nodes.setdefault(n["id"], {})["level"] = n["level"]
            own = g.pool[sp]["own_levels"].get(n["move"])
            if own is not None and own != n["level"]:
                levels.append({"branch": rb["branch"], "node": n["id"], "move": n["move"], "name": model.mname(n["move"]),
                               "copied": n["level"], "own": own})
        mapping["branches"].append({"branch": rb["branch"], "root": m.get("root"), "skip": list(m.get("skip", [])),
                                    "eligible": list(m.get("eligible", [])), "nodes": nodes})
    work2 = copy.deepcopy(data)
    work2["species"][sp] = mapping
    for bid, br in work["branches"].items():
        work2["branches"].setdefault(bid, br)
    unlearnable = sorted({model.mname(n["move"]) for rb in model.resolve(work2, sp) for n in rb["nodes"]
                          if n["move"] in moves and not g.can_learn(sp, n["move"])})
    extra = sorted(model.mname(mv) for mv in g.pool[sp]["levelup"] if mv not in moves)
    return {"mapping": mapping, "branches": own_branches, "levels": levels, "unlearnable": unlearnable, "extra": extra,
            "from": g.label(src), "to": g.label(sp)}


def merge(data, changes):
    out = copy.deepcopy(data)
    changes = M.strip_editor_roles(copy.deepcopy(changes))   # F071: drafts made before roles went
    for bid, br in (changes.get("branches") or {}).items():
        if br is None:
            out["branches"].pop(bid, None)
        else:
            out["branches"][bid] = M.assign_slots(copy.deepcopy(br))
    for sp, m in (changes.get("species") or {}).items():
        if m is None:
            out["species"].pop(sp, None)
        else:
            m = dict(m)
            m.pop("imported", None)   # saved in the editor: reviewed
            out["species"][sp] = m
    return out


def impact(model, before, after, bid):
    """Which species and forms a shared-branch change affects, and how their compiled trees change."""
    g, rows = model.game, []
    for sp in sorted(set(after["species"]) | set(before["species"])):
        uses = any(m.get("branch") == bid for d in (before, after) for m in d["species"].get(sp, {}).get("branches", []))
        if not uses:
            continue
        def tree(d):
            try:
                return model.compile_species(d, sp) if sp in d["species"] else None
            except M.CompileError as e:
                return {"error": str(e)}
        a, b = tree(before), tree(after)
        followers = [s for s in g.families[g.family_of[sp]] if s in g.followers and g.parent(s) == sp]
        rows.append({"id": sp, "label": g.label(sp), "changed": a != b, "followers": [g.label(s) for s in followers]})
    return rows


def save(model, changes, base_token):
    with LOCK:
        if base_token != token():
            return 409, {"error": "The talent files changed on disk since you opened them (another editor, a Git checkout or a hand edit). Reload to see the current data; your drafts are kept."}
        data = M.load_data()
        changes = copy.deepcopy(changes)
        independent.isolate(data, changes)   # F070: a save changes only the saved Pokémon's own branches
        new = merge(data, changes)
        issues = []
        for bid in (changes.get("branches") or {}):
            if new["branches"].get(bid):
                issues += model.validate_branch(bid, new["branches"][bid])
        for sp in (changes.get("species") or {}):
            if sp in new["species"]:
                issues += model.validate_species(new, sp)
        # Saving a shared branch must not break another Pokémon that uses it.
        touched = set(changes.get("branches") or {})
        for sp, spec in new["species"].items():
            if sp not in (changes.get("species") or {}) and any(m.get("branch") in touched for m in spec.get("branches", [])):
                issues += [dict(i, text=f"{model.game.label(sp)}: {i['text']}") for i in model.validate_species(new, sp)]
        errors = [i for i in issues if i["level"] == "error"]
        if errors:
            return 422, {"error": "Not saved: fix the conflicts first.", "issues": errors}
        g = model.game
        fams = {g.family_of[sp] for sp in (changes.get("species") or {}) if sp in g.family_of}
        fams |= {g.family_of[sp] for sp, spec in new["species"].items()
                 if sp in g.family_of and any(m.get("branch") in touched for m in spec.get("branches", []))}
        # F070: an evolution with a pre-evolution in another family (Solarush from Zebstrika) is
        # recompiled too, so its slots stay paired with the changed pre-evolution.
        fams |= {g.family_of[evo] for evo, pres in g.pres.items() if evo in g.family_of
                 and any(g.family_of.get(p) in fams for p in pres)}
        carried = model.carry_parent_slots(new, fams)   # an evolution keeps its pre-evolution's new branches
        trees, report = model.compile_all(new, only=fams)
        report["carried"] = carried + report.get("carried", [])
        build = os.path.join(tt.ROOT, "build", "talent-editor")
        os.makedirs(build, exist_ok=True)
        cand = os.path.join(build, "talent_trees.candidate.json")
        tt.write_json(trees, cand)
        buf = io.StringIO()
        with redirect_stdout(buf):
            ok = tt.check(cand)
        if not ok:
            return 422, {"error": "Not saved: the game's tree check failed.", "check": buf.getvalue(), "report": report}
        header = os.path.join(build, "talent_trees.candidate.h")
        with redirect_stdout(io.StringIO()):
            tt.compile_header(cand, header)
        files = [(M.EDITOR_JSON, M.dump_data(new)), (tt.JSON_OUT, open(cand).read()), (tt.H_OUT, open(header).read())]
        M.atomic_write_many(files)
        model.game.trees = tt.strip_roles(json.load(open(tt.JSON_OUT)))["species"]
        return 200, {"token": token(), "report": report, "warnings": [i for i in issues if i["level"] == "warning"]}


class Handler(BaseHTTPRequestHandler):
    server_version = "AscensionTalentEditor/1"

    def log_message(self, fmt, *args):
        if os.environ.get("TALENT_EDITOR_VERBOSE"):
            super().log_message(fmt, *args)

    def send_json(self, code, obj):
        body = json.dumps(obj).encode()
        self.send_response(code)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(body)

    def send_file(self, path):
        if not os.path.isfile(path):
            return self.send_json(404, {"error": "not found"})
        body = open(path, "rb").read()
        self.send_response(200)
        self.send_header("Content-Type", mimetypes.guess_type(path)[0] or "application/octet-stream")
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-cache")
        self.end_headers()
        self.wfile.write(body)

    def send_png(self, body):
        if body is None:
            return self.send_json(404, {"error": "no sprite"})
        self.send_response(200)
        self.send_header("Content-Type", "image/png")
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "max-age=3600")
        self.end_headers()
        self.wfile.write(body)

    def body(self):
        n = int(self.headers.get("Content-Length") or 0)
        return json.loads(self.rfile.read(n) or b"{}")

    def do_GET(self):
        try:
            self.route_get(urlparse(self.path).path)
        except Exception as e:   # report, never crash the server
            traceback.print_exc()
            self.send_json(500, {"error": f"{type(e).__name__}: {e}"})

    def do_POST(self):
        try:
            self.route_post(urlparse(self.path).path, self.body())
        except Exception as e:
            traceback.print_exc()
            self.send_json(500, {"error": f"{type(e).__name__}: {e}"})

    def route_get(self, path):
        model = State.get()
        if path in ("/", "/index.html"):
            return self.send_file(os.path.join(STATIC, "index.html"))
        if path.startswith("/static/"):
            p = os.path.normpath(os.path.join(STATIC, unquote(path[8:])))
            return self.send_file(p) if p.startswith(STATIC) else self.send_json(403, {})
        if path.startswith("/gfx/"):   # the game's own graphics (icons, sprites, type badges)
            p = os.path.normpath(os.path.join(tt.ROOT, unquote(path[5:])))
            return self.send_file(p) if p.startswith(GRAPHICS) and p.endswith(".png") else self.send_json(403, {})
        if path.startswith("/sprite/"):   # the game's sprites with their palettes and transparency
            kind, name = path.split("/")[2:4]
            return self.send_png(sprites.sprite(model.game, kind, unquote(name).replace(".png", "")))
        if path == "/api/meta":
            meta = model.game.summary()
            meta["config"] = playtest.load_config()
            return self.send_json(200, meta)
        if path == "/api/state":
            data = M.load_data()
            return self.send_json(200, {"data": data, "token": token(), "dashboard": model.dashboard(data)})
        if path.startswith("/api/species/"):
            data = M.load_data()
            return self.send_json(200, species_view(model, data, path.rsplit("/", 1)[1]))
        if path.startswith("/api/playtest/"):
            return self.send_json(200, playtest.job_status(path.rsplit("/", 1)[1]))
        return self.send_json(404, {"error": "not found"})

    def route_post(self, path, req):
        model = State.get()
        if path == "/api/preview":   # live preview of a draft (nothing written)
            data = merge(M.load_data(), req.get("changes", {}))
            return self.send_json(200, species_view(model, data, req["species"]))
        if path == "/api/copy-preview":   # F062: a relative's tree as a starting point (nothing written)
            data = merge(M.load_data(), req.get("changes", {}))
            return self.send_json(200, copy_preview(model, data, req["species"], req["from"]))
        if path == "/api/dashboard":
            data = merge(M.load_data(), req.get("changes", {}))
            return self.send_json(200, model.dashboard(data))
        if path == "/api/impact":
            before = M.load_data()
            after = merge(before, req.get("changes", {}))
            rows = []
            for bid in (req.get("changes", {}).get("branches") or {}):
                rows += [dict(r, branch=bid) for r in impact(model, before, after, bid)]
            return self.send_json(200, {"rows": rows})
        if path == "/api/save":
            code, out = save(model, req.get("changes", {}), req.get("token"))
            return self.send_json(code, out)
        if path == "/api/reset-preview":
            data = M.load_data()
            sp = req["species"]
            if sp not in data["species"]:
                return self.send_json(200, {"saved": False, "summary": "Nothing saved for this Pokémon."})
            cov = model.coverage(data, sp)
            return self.send_json(200, {"saved": True, "mapping": data["species"][sp], "coverage": cov,
                                        "summary": f"Removes {model.game.label(sp)}'s saved mapping ({len(data['species'][sp].get('branches', []))} branch mappings, {len(data['species'][sp].get('decisions', {}))} decisions). Other Pokémon stay as they are. Its family is no longer fully mapped, so the game keeps the family's previous trees until it is saved again."})
        if path == "/api/autopopulate":
            data = merge(M.load_data(), req.get("changes", {}))
            return self.send_json(200, autopop.propose(model, data, req["species"]))
        if path == "/api/config":
            return self.send_json(200, playtest.save_config(req))
        if path == "/api/playtest":
            return self.send_json(200, playtest.start(model, req))
        if path == "/api/reload":
            State.model = None
            State.get()
            return self.send_json(200, {"ok": True})
        return self.send_json(404, {"error": "not found"})


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--port", type=int, default=8765)
    ap.add_argument("--no-browser", action="store_true")
    a = ap.parse_args()
    t = time.time()
    State.get()
    srv = ThreadingHTTPServer(("127.0.0.1", a.port), Handler)
    url = f"http://127.0.0.1:{a.port}/"
    print(f"Talent editor ready in {time.time() - t:.1f}s: {url}  (Ctrl+C to stop)", flush=True)
    if not a.no_browser:
        threading.Timer(0.5, lambda: webbrowser.open(url)).start()
    try:
        srv.serve_forever()
    except KeyboardInterrupt:
        print("\nStopped.")


if __name__ == "__main__":
    main()
