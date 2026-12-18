// Pokémon Ascension talent tree editor (F048). Plain JS, no build step.
"use strict";

const ROLES = ["Assault", "Defense", "Tactics"];
const TILE_MIN_W = 84, TILE_W = 132, TILE_H = 44, LANE_GAP = 18, LVL_W = 64, PAD = 16;
const S = {
  meta: null, data: null, token: null, dash: null,
  drafts: loadDrafts(), undo: [], redo: [],
  sp: null, view: null, sel: null, stage: null, insp: null, pending: false, issuesOpen: false, hideMapped: localStorage.getItem("ascHideMapped") === "1", learnQ: "", learnClosed: {}, leftOpen: ["moves", "abil", "eggs"].includes(localStorage.getItem("ascLeftOpen")) ? localStorage.getItem("ascLeftOpen") : "moves",
  zoom: 1, allLevels: false, hideCompleted: true, search: "", limit: 150,
};

// ------------------------------------------------------------------------------- utilities
const $ = (s, r = document) => r.querySelector(s);
const esc = (s) => String(s ?? "").replace(/[&<>"']/g, (c) => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[c]));
const clone = (o) => (o === undefined ? undefined : JSON.parse(JSON.stringify(o)));
const mv = (m) => (S.meta.moves[m] ? S.meta.moves[m].name : m.replace(/^MOVE_/, "").replace(/_/g, " "));
const nid = (m) => m.replace(/^MOVE_/, "").toLowerCase();
const typeImg = (t) => `/sprite/type/${t === "Fighting" ? "fight" : t.toLowerCase()}.png`;
const iconStyle = (sp) => `background-image:url('/sprite/icon/${sp}.png')`;

async function api(path, body) {
  const r = await fetch(path, body === undefined ? {} : { method: "POST", headers: { "Content-Type": "application/json" }, body: JSON.stringify(body) });
  const j = await r.json().catch(() => ({ error: `HTTP ${r.status}` }));
  if (!r.ok) { const e = new Error(j.error || `HTTP ${r.status}`); e.status = r.status; e.body = j; throw e; }
  return j;
}
function toast(text, kind = "") {
  const t = document.createElement("div");
  t.className = "toast " + kind; t.textContent = text;
  $("#toasts").appendChild(t);
  setTimeout(() => t.remove(), kind === "err" ? 7000 : 3500);
}
// Move details for the inspector: power, accuracy, PP, priority, energy cost and side effects.
function moveStats(info) {
  const cell = (k, v) => `<div class="ms"><div class="k">${k}</div><div class="v">${v}</div></div>`;
  const pri = info.priority ? (info.priority > 0 ? "+" : "") + info.priority : "0";
  const fx = (info.effects || []).map((e) => `<span class="fx">${e.chance && e.chance < 100 ? e.chance + "% " : ""}${esc(e.effect)}${e.self ? " (user)" : ""}</span>`).join("");
  return `<div class="mstats">${cell("Power", info.power > 1 ? info.power : "—")}${cell("Accuracy", info.accuracy ? info.accuracy + "%" : "—")}${cell("PP", info.pp || "—")}${cell("Priority", pri)}${cell("Energy", (info.energy ?? "—") + (info.energy != null ? "%" : ""))}</div>`
    + (fx ? `<div class="fxs"><span class="k">Effects</span>${fx}</div>` : "")
    + (info.healing ? `<div class="hint">Healing move: costs no energy.</div>` : "");
}
// The role affinity a node of this level needs (D039 tiers): the playtest defaults to "played to its level".
function affForLevel(l) { return l <= 15 ? 0 : l <= 30 ? 40 : l <= 45 ? 100 : 180; }
// Owner request (2026-12-18): show every move's role gate. Role points (or the older per-move "affinity",
// D085-1) replace the default: the level tier in the branch's role plus mastery pips by its place on the branch.
const PIPS = [0, 1, 3, 5], MAX_PIPS = 7;   // Ascension_PipsForNode: 7 past the table
// The game step a move is on: the compiled branch's first node that has it (a fork's options share one
// step, at the fork's level). Falls back to counting the branch's moves when it does not compile.
function stepOf(rb, n) {
  const cb = S.view.compiled && (S.view.compiled.branches || []).find((b) => b.name === rb.name);
  const i = cb ? cb.nodes.findIndex((x) => (x.moves || []).includes(n.move)) : -1;
  if (i >= 0) return { index: i, level: cb.nodes[i].level };
  const on = rb.nodes.filter((x) => x.state === "included").sort((a, b) => a.level - b.level);
  return { index: Math.max(0, on.findIndex((x) => x.id === n.id)), level: n.level };
}
function gateOf(rb, n, defaultOnly = false) {
  if (!defaultOnly && n.points != null && n.role) return { role: n.role, points: +n.points, pips: 0, set: true };
  if (!defaultOnly && n.affinity != null) return { role: rb.role, points: +n.affinity, pips: 0, set: true };
  const st = stepOf(rb, n);
  return { role: rb.role, points: affForLevel(st.level), pips: st.index < PIPS.length ? PIPS[st.index] : MAX_PIPS, step: st.index, set: false };
}
function gateText(g) {
  return g.points || g.pips ? `${{ Assault: "Asl", Defense: "Def", Tactics: "Tac" }[g.role] || g.role} ${g.points}${g.pips ? ` +${g.pips}\u25c6` : ""}` : "";
}
function modal(html, buttons = [{ label: "Close", value: null }]) {
  return new Promise((resolve) => {
    $("#modalCard").innerHTML = html + `<div class="modal-actions">${buttons.map((b, i) =>
      `<button class="btn ${b.cls || ""}" data-i="${i}">${esc(b.label)}</button>`).join("")}</div>`;
    $("#modal").classList.remove("hidden");
    $("#modalCard").querySelectorAll(".modal-actions button").forEach((el) => el.onclick = () => {
      const b = buttons[+el.dataset.i];
      const v = typeof b.value === "function" ? b.value() : b.value;
      if (v === false && typeof b.value === "function") return;   // a check failed: keep the dialog open
      $("#modal").classList.add("hidden");
      resolve(v);
    });
  });
}
function loadDrafts() {
  try { return JSON.parse(localStorage.getItem("ascTalentDrafts")) || { branches: {}, species: {} }; }
  catch { return { branches: {}, species: {} }; }
}
function persist() { localStorage.setItem("ascTalentDrafts", JSON.stringify(S.drafts)); }
function hasDraft(sp) { return sp in S.drafts.species; }

// --------------------------------------------------------------------------------- drafts
function branchDef(bid) { return bid in S.drafts.branches ? S.drafts.branches[bid] : S.data.branches[bid]; }
function editableBranch(bid) {
  if (!(bid in S.drafts.branches)) S.drafts.branches[bid] = clone(S.data.branches[bid]);
  return S.drafts.branches[bid];
}
function currentMapping() { return hasDraft(S.sp) ? S.drafts.species[S.sp] : S.view.mapping; }
function mappingFor(bid) { return currentMapping().branches.find((m) => m.branch === bid); }
function snapshot() { return JSON.stringify(S.drafts); }
function edit(fn, opts = {}) {
  const before = snapshot();
  if (!hasDraft(S.sp)) S.drafts.species[S.sp] = clone(S.view.mapping);
  const m = S.drafts.species[S.sp];
  for (const b of m.branches) { b.skip ??= []; b.eligible ??= []; b.nodes ??= {}; }
  m.decisions ??= {}; m.abilities ??= [];
  const res = fn(m);
  if (res === false) { S.drafts = JSON.parse(before); return; }
  S.undo.push(before); S.redo = [];
  persist();
  if (!opts.quiet) refreshPreview();
}
function undo() {
  if (!S.undo.length) return;
  S.redo.push(snapshot()); S.drafts = JSON.parse(S.undo.pop()); persist(); refreshPreview();
}
function redo() {
  if (!S.redo.length) return;
  S.undo.push(snapshot()); S.drafts = JSON.parse(S.redo.pop()); persist(); refreshPreview();
}
// Changes the server should apply for this species: its mapping and the shared branches it uses
// (plus branches deleted in the draft).
function changesFor(sp) {
  const out = { branches: {}, species: {} };
  if (hasDraft(sp)) {
    out.species[sp] = S.drafts.species[sp];
    const used = new Set(S.drafts.species[sp].branches.map((b) => b.branch));
    for (const [bid, b] of Object.entries(S.drafts.branches)) if (used.has(bid) || b === null) out.branches[bid] = b;
  }
  return out;
}
// Stable JSON (sorted keys) so key order does not count as a change.
function stableJSON(v) { return JSON.stringify(v, (k, x) => (x && typeof x === "object" && !Array.isArray(x) ? Object.fromEntries(Object.keys(x).sort().map((key) => [key, x[key]])) : x)); }
// Whether Save mapping would change anything for this species. An unreviewed or imported mapping
// always can: saving marks it reviewed.
function hasUnsaved(sp) {
  const saved = S.data.species[sp];
  if (!saved || saved.imported) return true;
  if (!hasDraft(sp)) return false;
  const ch = changesFor(sp);
  if (stableJSON(ch.species[sp]) !== stableJSON(saved)) return true;
  return Object.entries(ch.branches).some(([bid, b]) => stableJSON(b) !== stableJSON(S.data.branches[bid] ?? null));
}
function allChanges() { return { branches: S.drafts.branches, species: S.drafts.species }; }

// ---------------------------------------------------------------------------------- boot
async function boot() {
  S.meta = await api("/api/meta");
  await loadState();
  window.addEventListener("hashchange", route);
  let rz = null;
  window.addEventListener("resize", () => { clearTimeout(rz); rz = setTimeout(() => { if (S.sp && S.view && $("#scroller")) renderEditor(); }, 150); });
  // Drag feedback: track the pointer for edge scrolling and the floating arrow, and always clean up.
  document.addEventListener("dragover", (e) => { if (DRAG.kind) { DRAG.x = e.clientX; DRAG.y = e.clientY; } });
  document.addEventListener("dragend", dragEnd, true);
  document.addEventListener("drop", () => { if (DRAG.kind) dragEnd(); }, true);
  document.addEventListener("keydown", (e) => {
    if ((e.metaKey || e.ctrlKey) && e.key.toLowerCase() === "z" && S.sp && !/INPUT|SELECT/.test(e.target.tagName)) {
      e.preventDefault(); e.shiftKey ? redo() : undo();
    }
    if (e.key === "Escape" && $("#nameMenu") && !$("#nameMenu").hidden) { $("#nameMenu").hidden = true; return; }
    if (e.key === "Escape" && S.issuesOpen && S.sp) { S.issuesOpen = false; paintStatus(); return; }
    if (e.key === "Escape" && (S.sel || S.insp) && S.sp && $("#modal").classList.contains("hidden") && !/INPUT|SELECT|TEXTAREA/.test(e.target.tagName)) deselect();
  });
  // Clicking anywhere in the editor that is not a tile or a control clears the selection.
  $("#app").addEventListener("click", (e) => {
    if (!location.hash.startsWith("#/p/") || !document.contains(e.target)) return;
    if (S.issuesOpen && !e.target.closest(".status-wrap")) { S.issuesOpen = false; paintStatus(); }
    if (!e.target.closest(".namepick") && $("#nameMenu")) $("#nameMenu").hidden = true;
    if (!S.sel && !S.insp) return;
    if (e.target.closest(".tile, [data-plus], [data-handle], .panel, button, input, select, textarea, a, label, summary, [data-move], .lane")) return;
    deselect();
  });
  route();
}
function deselect() { S.sel = null; S.insp = null; S.stage = null; renderEditor(); }
async function loadState() {
  const st = await api("/api/state");
  S.data = st.data; S.token = st.token; S.dash = st.dashboard;
  $("#sideFoot").innerHTML = `${S.dash.pokemon_total} Pokémon in scope · data/ascension/talent_editor.json`;
}
function route() {
  const h = location.hash.replace(/^#/, "") || "/";
  $("#app").classList.toggle("fit", h.startsWith("/p/"));
  document.querySelectorAll("nav a").forEach((a) => a.classList.toggle("on",
    (h === "/" && a.dataset.nav === "dashboard") || (h.startsWith("/p") && a.dataset.nav === "pokemon") || (h.startsWith("/branches") && a.dataset.nav === "branches")));
  if (h.startsWith("/p/")) return openSpecies(decodeURIComponent(h.slice(3)));
  if (h === "/p") { const next = nextUnfinished(); if (next) location.hash = "#/p/" + next; return; }
  if (h.startsWith("/branches")) return renderBranches();
  S.sp = null;
  renderDashboard();
}

// ------------------------------------------------------------------------------ dashboard
const ICON_SVG = {
  bolt: `<svg viewBox="0 0 24 24"><path d="M13 2 4 14h7l-1 8 9-12h-7z"/></svg>`,
};
function visibleRows() {
  const q = S.search.trim().toLowerCase();
  return S.dash.rows.filter((r) => (!S.hideCompleted || r.status !== "Complete") &&
    (!q || r.label.toLowerCase().includes(q) || r.id.toLowerCase().includes(q) || r.types.some((t) => t.toLowerCase() === q)));
}
function nextUnfinished(after) {
  const rows = visibleRows().filter((r) => r.status !== "Complete");
  if (!rows.length) return null;
  if (after) { const i = rows.findIndex((r) => r.id === after); if (i >= 0 && i + 1 < rows.length) return rows[i + 1].id; }
  return rows[0].id;
}
function renderDashboard() {
  const d = S.dash;
  const drafts = Object.keys(S.drafts.species).length;
  $("#app").innerHTML = `
    <div class="row"><h1 class="grow">Mapping progress</h1>
      ${drafts ? `<span class="pill draft">${drafts} unsaved draft${drafts > 1 ? "s" : ""}</span>` : ""}
      <span class="sample">${d.pokemon_total} Pokémon · ${d.moves_total} moves in scope</span></div>
    <div class="stats">
      <div class="stat c1">${ICON_SVG.bolt}<div class="k">Moves mapped</div><div class="v" id="sMapped">${d.moves_mapped}<small>/ ${d.moves_total}</small></div></div>
      <div class="stat c2">${ICON_SVG.bolt}<div class="k">Moves unmapped</div><div class="v" id="sUnmapped">${d.moves_unmapped}</div></div>
      <div class="stat c3">${ICON_SVG.bolt}<div class="k">Pokémon complete</div><div class="v" id="sComplete">${d.pokemon_complete}<small>/ ${d.pokemon_total}</small></div></div>
      <div class="stat c4">${ICON_SVG.bolt}<div class="k">Pokémon remaining</div><div class="v" id="sRemaining">${d.pokemon_remaining}</div></div>
    </div>
    <div class="card list">
      <div class="row"><h2>Pokémon</h2>
        <label class="search" style="margin-left:18px"><svg viewBox="0 0 24 24"><circle cx="11" cy="11" r="7"/><path d="m20 20-4-4"/></svg>
          <input id="q" placeholder="Search Pokémon, forms or a type…" value="${esc(S.search)}"></label>
        <span class="grow"></span>
        <span style="font-weight:600">Hide completed</span><button class="toggle ${S.hideCompleted ? "on" : ""}" id="hideDone" aria-label="Hide completed"></button>
        <button class="btn primary" id="nextMon">Next Pokémon →</button></div>
      <table class="mons"><thead><tr><th>Pokémon</th><th>Status</th><th>Coverage <span class="muted" style="text-transform:none;letter-spacing:0">(tree · teach-only · excluded)</span></th><th></th></tr></thead>
      <tbody id="rows"></tbody></table>
      <div id="more" style="text-align:center;padding:12px"></div>
    </div>`;
  renderRows();
  $("#q").oninput = (e) => { S.search = e.target.value; S.limit = 150; renderRows(); };
  $("#hideDone").onclick = (e) => { S.hideCompleted = !S.hideCompleted; e.target.classList.toggle("on"); S.limit = 150; renderRows(); };
  $("#nextMon").onclick = () => { const n = nextUnfinished(); n ? (location.hash = "#/p/" + n) : toast("Every listed Pokémon is complete."); };
}
function renderRows() {
  const rows = visibleRows();
  $("#rows").innerHTML = rows.slice(0, S.limit).map((r) => {
    const pct = Math.round(r.coverage * 100), sc = r.scope || 1;
    return `<tr class="r" data-sp="${r.id}">
      <td><div class="mon"><div class="icon" style="${iconStyle(r.id)}"></div>${esc(r.label)}
        <span class="types">${r.types.map((t) => `<img class="type" src="${typeImg(t)}" alt="${t}" title="${t}">`).join("")}</span>
        ${hasDraft(r.id) ? `<span class="pill draft">Draft</span>` : ""}</div></td>
      <td><span class="pill st-${r.status.replace(" ", "-")}">${r.status}</span></td>
      <td><div class="cov"><b>${pct}%</b><div class="bar"><i class="t" style="width:${100 * r.tree / sc}%"></i><i class="h" style="width:${100 * r.teach / sc}%"></i><i class="x" style="width:${100 * r.exclude / sc}%"></i></div>
        <span class="muted small">${r.tree} · ${r.teach} · ${r.exclude} of ${r.scope}</span></div></td>
      <td style="text-align:right"><button class="btn sm outline-blue">Open →</button></td></tr>`;
  }).join("") || `<tr><td colspan="4" class="muted" style="padding:30px;text-align:center">Nothing to show${S.hideCompleted ? " (completed Pokémon are hidden)" : ""}.</td></tr>`;
  $("#more").innerHTML = rows.length > S.limit ? `<button class="btn" id="moreBtn">Show more (${rows.length - S.limit} left)</button>` : `<span class="muted small">${rows.length} shown</span>`;
  if ($("#moreBtn")) $("#moreBtn").onclick = () => { S.limit += 300; renderRows(); };
  $("#rows").onclick = (e) => { const tr = e.target.closest("tr[data-sp]"); if (tr) location.hash = "#/p/" + tr.dataset.sp; };
}

// -------------------------------------------------------------------------------- species
async function openSpecies(sp) {
  if (S.sp !== sp) { S.sel = null; S.stage = null; }
  S.sp = sp;
  if (!S.view || S.view.card.id !== sp) $("#app").innerHTML = `<div class="loading">Loading ${esc(sp)}…</div>`;
  await refreshPreview();
}
let previewSeq = 0;
async function refreshPreview() {
  if (!S.sp) return;
  const seq = ++previewSeq;
  S.pending = true; paintStatus();
  try {
    const v = await api("/api/preview", { species: S.sp, changes: allChanges() });
    if (seq !== previewSeq) return;
    S.view = v; S.pending = false;
    renderEditor();
  } catch (e) { if (seq === previewSeq) { S.pending = false; paintStatus(); } toast(e.message, "err"); }
}
// Conflict status badge (top right): checking spinner, green check or warning triangle.
function statusHTML() {
  const is = S.view.issues, errors = is.filter((i) => i.level === "error").length, warns = is.length - errors;
  let cls, icon, text;
  if (S.pending) { cls = "busy"; icon = `<span class="spin"></span>`; text = "Checking…"; }
  else if (errors) { cls = "bad"; icon = `<svg viewBox="0 0 24 24"><path d="M12 3 2 20h20z"/><path d="M12 10v4M12 17v.5"/></svg>`; text = `${errors} conflict${errors === 1 ? "" : "s"}`; }
  else { cls = "ok"; icon = `<svg viewBox="0 0 24 24"><circle cx="12" cy="12" r="10"/><path d="m7.5 12.5 3 3 6-6.5"/></svg>`; text = warns ? `${warns} warning${warns === 1 ? "" : "s"}` : "No conflicts"; }
  const list = S.issuesOpen ? `<div class="issues-pop" id="issuesPop">${issuesHTML()}</div>` : "";
  return `<button class="status ${cls} ${warns && !errors && !S.pending ? "warnonly" : ""}" id="statusBtn" title="Conflicts and warnings (click for the list)">${icon}<span>${text}</span></button>${list}`;
}
function paintStatus() { const el = $("#statusWrap"); if (el && S.view) { el.innerHTML = statusHTML(); wireStatus(); } }
function wireStatus() {
  const b = $("#statusBtn"); if (!b) return;
  b.onclick = (e) => { e.stopPropagation(); S.issuesOpen = !S.issuesOpen; paintStatus(); };
  const pop = $("#issuesPop");
  if (pop) pop.onclick = (e) => {
    e.stopPropagation();
    const rm = e.target.closest("[data-rmstale]");
    if (rm) { removeStale(rm.dataset.rmstale); return; }
    const is = e.target.closest("[data-issue]"); if (is) { S.issuesOpen = false; jumpToIssue(S.view.issues[+is.dataset.issue]); }
  };
}
function statusPill() {
  if (hasDraft(S.sp)) return `<span class="pill draft">Draft</span>`;
  if (S.view.mapping && S.view.mapping.imported) return `<span class="pill imported" title="Imported from the game's current trees; Save mapping marks it reviewed">Imported</span>`;
  return S.view.saved ? `<span class="pill saved">Saved</span>` : `<span class="pill unreviewed">Unreviewed</span>`;
}
// This Pokémon's completion, as the dashboard counts it, for the draft being edited.
function editStatus() {
  const v = S.view, cov = v.coverage;
  if (cov.missing.length) return "In progress";
  if (v.issues.some((i) => i.level === "error")) return "Needs review";
  return "Complete";
}
function progressHTML() {
  const cov = S.view.coverage, sc = cov.scope || 1, pct = Math.round(100 * cov.decided / sc), st = editStatus();
  const left = cov.missing.length;
  return `<div class="edprog" title="Learnset moves decided: on the tree, teach-only or excluded">
    <b>${pct}%</b><div class="bar"><i class="t" style="width:${100 * cov.tree / sc}%"></i><i class="h" style="width:${100 * cov.teach / sc}%"></i><i class="x" style="width:${100 * cov.exclude / sc}%"></i></div>
    <span class="muted small">${cov.tree} on tree · ${cov.teach} teach · ${cov.exclude} excluded of ${cov.scope}${left ? ` · <b>${left} left</b>` : ""}${hasUnsaved(S.view.card.id) && st === "Complete" ? " · save to count it" : ""}</span></div>`;
}
// Owner request (2026-12-18): the left panel is an accordion of learnable moves, abilities and egg
// moves, with exactly one open at a time (the open one fills the panel).
function accPane(key, title, sub, n, body) {
  const open = S.leftOpen === key;
  return `<section class="acc-pane ${open ? "open" : ""} acc-${key}" data-acc="${key}">
    <button class="acc-h" data-acc-h="${key}" aria-expanded="${open}" title="${esc(sub)}"><svg viewBox="0 0 24 24" class="chev"><path d="m9 6 6 6-6 6"/></svg><span class="t">${esc(title)}</span><span class="n">${n}</span></button>
    <div class="acc-b">${body}</div></section>`;
}
// Owner request (2026-12-18): the family's evolution stages and forms are a dropdown on the name.
function namePickHTML(c, main, forms, v) {
  const mark = (r) => hasDraft(r.id) ? `<span class="dot" title="Draft"></span>` : S.data.species[r.id] ? `<span class="ok" title="Saved"></span>` : `<span class="none"></span>`;
  const item = (r) => `<button class="nm-item ${r.id === c.id ? "on" : ""}" data-sp="${r.id}">${mark(r)}<span>${esc(r.label)}</span>${r.id === c.id ? `<svg viewBox="0 0 24 24" class="tick"><path d="m5 12.5 4.5 4.5L19 7"/></svg>` : ""}</button>`;
  const title = `${c.mega ? "Mega form · " : ""}${c.follower ? "Cosmetic form: follows " + esc(c.base) + " · " : ""}family ${v.family.missing.length ? v.family.missing.length + " member(s) not yet saved" : "fully saved"}`;
  const many = main.length + forms.length > 1;
  return `<div class="namepick">
    <button class="name" id="nameBtn" title="${title}${many ? " · switch to another stage or form" : ""}" ${many ? "" : "disabled"}>${esc(c.label)}${many ? `<svg viewBox="0 0 24 24" class="caret"><path d="m6 9 6 6 6-6"/></svg>` : ""}</button>
    ${many ? `<div class="nm-menu" id="nameMenu" hidden>${main.map(item).join("")}${forms.length ? `<div class="nm-sec">Forms</div>${forms.map(item).join("")}` : ""}</div>` : ""}
  </div>`;
}
function renderEditor() {
  const v = S.view, c = v.card;
  const fam = c.relatives;
  const main = fam.filter((r) => !r.follower), forms = fam.filter((r) => r.follower);
  const scrollPos = $(".scroller") ? { t: $(".scroller").scrollTop, l: $(".scroller").scrollLeft } : null;
  const cov = v.coverage, sc = cov.scope || 1, pct = Math.round(100 * cov.decided / sc), st = editStatus();
  const others = (v.family?.members || []).filter((s) => s !== c.id);
  const nAb = (currentMapping().abilities || []).length, nEgg = v.eggs ? v.eggs.list.length : 0;
  // Owner's layout (2026-12-18): one compact header row, the pool with abilities and egg moves on the
  // left, the tree as large as possible, the inspector on the right.
  $("#app").innerHTML = `
    <div class="ed-head compact">
      <div class="hero"><div style="background-image:url('/sprite/front/${c.id}.png')"></div></div>
      ${namePickHTML(c, main, forms, v)}
      ${hasDraft(c.id) ? statusPill() : ""}<span class="pill st-${st.replace(" ", "-")}" title="Completion as the dashboard counts it">${st}</span>
      <span class="types">${c.types.map((t) => `<img class="type" src="${typeImg(t)}" title="${t}" style="width:40px;height:20px">`).join("")}</span>
      <div class="edprog" title="Learnset moves decided: ${cov.tree} on tree · ${cov.teach} teach · ${cov.exclude} excluded of ${cov.scope}${cov.missing.length ? ` · ${cov.missing.length} left` : ""}${hasUnsaved(c.id) && st === "Complete" ? " · save to count it" : ""}">
        <b>${pct}%</b><div class="bar"><i class="t" style="width:${100 * cov.tree / sc}%"></i><i class="h" style="width:${100 * cov.teach / sc}%"></i><i class="x" style="width:${100 * cov.exclude / sc}%"></i></div></div>
      <span class="grow"></span>
      <button class="btn sm" id="bUndo" ${S.undo.length ? "" : "disabled"} title="Undo (⌘Z)"><svg viewBox="0 0 24 24"><path d="M9 14 4 9l5-5"/><path d="M4 9h11a5 5 0 0 1 0 10h-3"/></svg>Undo</button>
      <button class="btn sm" id="bRedo" ${S.redo.length ? "" : "disabled"} title="Redo (⇧⌘Z)"><svg viewBox="0 0 24 24"><path d="m15 14 5-5-5-5"/><path d="M20 9H9a5 5 0 0 0 0 10h3"/></svg>Redo</button>
      <select class="sel" id="copyReset" title="Copy another form's tree, reset this form, or discard the draft"><option value="">Copy / Reset</option>
        ${others.map((s) => `<option value="copy:${s}">Copy tree from ${esc(v.family.labels[s] || s)}…</option>`).join("")}
        <option value="reset" ${v.saved ? "" : "disabled"}>Reset to an unreviewed draft</option>
        <option value="discard" ${hasDraft(c.id) ? "" : "disabled"}>Discard unsaved changes</option></select>
      <button class="btn" id="bPlay" title="Playtest in mGBA"><svg viewBox="0 0 24 24"><rect x="2" y="7" width="20" height="11" rx="5"/><path d="M7 11v3M5.5 12.5h3"/><circle cx="16" cy="11.5" r=".8"/><circle cx="18" cy="13.5" r=".8"/></svg>Playtest</button>
      <button class="btn primary" id="bSave" ${hasUnsaved(c.id) ? "" : `disabled title="No changes to save"`}>Save mapping</button>
      <div class="status-wrap" id="statusWrap">${statusHTML()}</div>
    </div>
    <div class="workspace">
      <div class="card learns acc" id="learns">${accPane("moves", "Learnable moves", "Moves " + c.label + " can learn: drag onto the tree", c.pool ? new Set([...Object.keys(c.pool.levelup), ...c.pool.tm, ...c.pool.hm, ...c.pool.tutor, ...c.pool.egg]).size : 0, learnsHTML())}
        ${accPane("abil", "Abilities", "Ability nodes this Pokémon grows into", nAb, `<div class="chips" id="abil">${abilitiesHTML()}</div>`)}
        ${accPane("eggs", "Egg moves", "Moves passed on by breeding", nEgg, `<div class="chips" id="eggs">${eggsHTML()}</div>`)}
      </div>
      <div class="canvas-col">
        <div class="card canvas-card">
          <div class="toolbar">
            <h3 class="ttl">Talent tree</h3>
            <span class="grow"></span>
            <button class="btn sm" id="zOut">−</button><span class="small muted">${Math.round(S.zoom * 100)}%</span><button class="btn sm" id="zIn">+</button>
            <button class="btn sm" id="zFit" title="Back to 100% and the levels in use">Fit</button>
            <button class="btn sm" id="allLv">${S.allLevels ? "Used levels" : "All levels"}</button>
          </div>
          <div class="scroller" id="scroller">${gridHTML()}</div>
          <div class="scrollhint" title="Drag the top handle of a move up to another move to make it the next move; drag the bottom star down to a move to require it">Drag moves to place them on the tree · <span class="hdl-demo top"></span> handle up: next move · <span class="hdl-demo pre">★</span> star down: requires · drag a tile to change its level or role · ⌘ + wheel to zoom</div>
        </div>
      </div>
      <div class="card panel">
        <div class="pbody" id="pbody">${inspectorHTML()}</div>
        <div class="pfoot"><span class="muted small">Fill the tree from the learnset</span>
          <button class="btn outline-blue" id="bAuto">✦ Auto-populate</button></div>
      </div>
    </div>`;
  if (scrollPos) { $("#scroller").scrollTop = scrollPos.t; $("#scroller").scrollLeft = scrollPos.l; }
  else scrollToContent();
  wireEditor();
  if (S.flash && !S.pending) { const f = S.flash; S.flash = null; requestAnimationFrame(() => playFlash(f)); }
}

// ------------------------------------------------------------------------------------ grid
// Lay the grid out, then narrow the tiles (down to a readable minimum) until it fits the visible width.
function layout() {
  const sc = $("#scroller");
  const avail = (sc && sc.clientWidth) || Math.max(600, window.innerWidth - 250 - 330 - 120);
  let L = layoutWith(null);
  for (let tw = L.tw - 6; L.width > avail && tw >= TILE_MIN_W; tw -= 6) L = layoutWith(tw);
  return L;
}
// Joins (D097): a node marked join follows a fork, whichever option was taken. Its sources are the
// last move of each option; a start fork (several roots) has the roots as its options.
function nodeIn(rb, id) { return rb.nodes.find((x) => x.id === id); }
function plainKids(rb, id) { return rb.nodes.filter((x) => x.parent === id && !x.join).sort((a, b) => a.slot - b.slot || a.level - b.level || a.id.localeCompare(b.id)); }
function startRoots(rb) { return rb.nodes.filter((x) => !x.parent && !x.join).sort((a, b) => a.slot - b.slot || a.id.localeCompare(b.id)); }
function chainEnd(rb, n) { let k; while ((k = plainKids(rb, n.id)).length === 1) n = k[0]; return n; }
function joinSources(rb, j) {
  let c = nodeIn(rb, j.parent);
  while (c && !c.join) {
    const p = c.parent ? nodeIn(rb, c.parent) : null;
    const opts = p ? plainKids(rb, p.id) : startRoots(rb);
    if (opts.length > 1) return { from: p, opts, ends: opts.map((o) => chainEnd(rb, o)) };
    if (!p) return null;
    c = p;
  }
  return null;
}
function layoutWith(twFit) {
  const v = S.view;
  const lanes = [];   // {role, rb, x, w, pos: {nodeId: col}}
  let maxL = 1;
  for (const role of ROLES) {
    for (const rb of v.resolved) {
      if (rb.missing || rb.role !== role) continue;
      const kids = {};
      rb.nodes.forEach((n) => { if (n.parent && !n.join) (kids[n.parent] ??= []).push(n); });
      Object.values(kids).forEach((k) => k.sort((a, b) => a.level - b.level || a.id.localeCompare(b.id)));
      const pos = {}; let leaf = 0;
      const place = (n) => {
        const ks = kids[n.id] || [];
        if (!ks.length) { pos[n.id] = leaf++; return pos[n.id]; }
        const xs = ks.map(place); pos[n.id] = (Math.min(...xs) + Math.max(...xs)) / 2; return pos[n.id];
      };
      const root = rb.nodes.find((n) => n.id === rb.root);
      (root ? [root] : startRoots(rb)).forEach(place);
      // joins sit over the options they converge from (their own columns may overlap the options')
      for (let more = true; more;) {
        more = false;
        const groups = {};
        rb.nodes.forEach((n) => { if (n.join && !(n.id in pos) && n.parent in pos) (groups[n.parent] ??= []).push(n); });
        for (const g of Object.values(groups)) {
          g.sort((a, b) => a.slot - b.slot || a.id.localeCompare(b.id));
          const src = joinSources(rb, g[0]), xs = src ? src.ends.map((e) => pos[e.id]).filter((x) => x !== undefined) : [pos[g[0].parent]];
          const mid = (Math.min(...xs) + Math.max(...xs)) / 2, saved = leaf;
          leaf = Math.max(0, Math.round(mid - (g.length - 1) / 2));
          g.forEach(place);
          leaf = Math.max(saved, leaf); more = true;
        }
      }
      rb.nodes.forEach((n) => { if (!(n.id in pos)) pos[n.id] = leaf++; maxL = Math.max(maxL, n.level); });
      const used = new Set();   // two tiles on one row never overlap
      rb.nodes.slice().sort((a, b) => a.level - b.level).forEach((n) => {
        while (used.has(n.level + ":" + pos[n.id])) pos[n.id] += 1;
        used.add(n.level + ":" + pos[n.id]); leaf = Math.max(leaf, Math.ceil(pos[n.id] + 1));
      });
      const lv = rb.nodes.map((n) => n.level);
      lanes.push({ role, rb, cols: Math.max(1, leaf), pos, lo: Math.min(...lv, 100), hi: Math.max(...lv, 1) });
    }
  }
  const rowH = Math.round(50 * S.zoom), tw = twFit || Math.round(TILE_W * Math.min(1, Math.max(.75, S.zoom)));
  const top = S.allLevels ? 100 : Math.min(100, Math.max(30, maxL + 6));
  // columns: each role at least wide enough for its lanes, plus room to drop new branches
  // Branches share columns when their levels do not overlap, so the grid stays narrow:
  // each branch takes the leftmost columns that are free over its level range (plus a row of margin).
  const roleX = {}; let x = LVL_W;
  const colW = tw + 10;
  for (const role of ROLES) {
    const ls = lanes.filter((l) => l.role === role).sort((a, b) => b.cols - a.cols || a.lo - b.lo);
    const placed = [];
    let used = 0;
    for (const l of ls) {
      let c = 0;
      const clash = (c) => placed.some((o) => c < o.c + o.cols && o.c < c + l.cols && l.lo - 1 <= o.hi && o.lo - 1 <= l.hi);
      while (clash(c)) c++;
      l.c = c; placed.push(l); used = Math.max(used, c + l.cols);
    }
    roleX[role] = x;
    for (const l of ls) { l.x = x + PAD + l.c * colW; l.w = l.cols * colW; }
    const w = PAD + Math.max(1, used) * colW + Math.max(40, tw * .45);   // a little room to drop a new branch
    roleX[role + "W"] = w; x += w;
  }
  return { lanes, rowH, tw, top, width: x + 4, height: top * rowH + 20, roleX };
}
// Branch names over their columns; branches stacked in one column (at different levels) share a slot.
function laneStack(L) {
  const n = {}; L.lanes.forEach((l) => { const k = l.role + l.c; n[k] = (n[k] || 0) + 1; });
  return Math.max(1, ...Object.values(n));
}
function laneHeads(L, role) {
  const groups = {};
  L.lanes.filter((l) => l.role === role).forEach((l) => (groups[l.c] ??= []).push(l));
  return Object.values(groups).map((g) => {
    const left = g[0].x - L.roleX[role], w = Math.max(...g.map((l) => l.w)) - 12;
    return `<div class="lanegrp" style="left:${left}px;width:${w}px">${g.sort((a, b) => b.lo - a.lo).map((l) =>
      `<span class="lane" data-branch="${l.rb.branch}" title="Shared branch ${esc(l.rb.name)} (${esc(l.rb.branch)}) · Lv ${l.lo}–${l.hi} · click to rename or change role">${esc(l.rb.name)}</span>`).join("")}</div>`;
  }).join("");
}
function yOf(L, level) { return (L.top - level) * L.rowH + 10; }
function levelAt(L, y) { return Math.max(1, Math.min(100, Math.round(L.top - (y - 10 - L.rowH / 2) / L.rowH))); }
let LAYOUT = null;
function gridHTML() {
  const L = LAYOUT = layout(), v = S.view;
  const issuesBy = {};
  v.issues.forEach((i) => { if (i.node) issuesBy[i.branch + ":" + i.node] = issuesBy[i.branch + ":" + i.node] === "error" ? "error" : i.level; });
  let h = `<div class="colhead" style="width:${L.width}px"><div class="lvlhead"></div>${ROLES.map((r) =>
    `<div class="role ${r}" style="width:${L.roleX[r + "W"]}px"><h3>${r}</h3><div class="lanes" style="height:${laneStack(L) * 19}px">${laneHeads(L, r)}</div></div>`).join("")}</div>`;
  h += `<div class="grid ${L.tw < 112 ? "compact" : ""}" id="grid" style="width:${L.width}px;height:${L.height}px">`;
  h += `<div class="levels" style="height:${L.height}px">`;
  for (let lv = L.top; lv >= 1; lv--) h += `<div class="lvl" style="top:${yOf(L, lv)}px;height:${L.rowH}px">Lv ${lv}</div>`;
  h += `</div>`;
  for (const r of ROLES) h += `<div class="band ${r}" style="left:${L.roleX[r]}px;width:${L.roleX[r + "W"]}px"></div>`;
  for (let lv = L.top; lv >= 1; lv--) h += `<div class="rowline" style="top:${yOf(L, lv)}px"></div>`;
  h += `<div class="dropmark" id="dropmark" style="height:${L.rowH}px"></div>`;
  // edges
  const tiles = {}, byMove = {};
  for (const l of L.lanes) for (const n of l.rb.nodes) {
    const t = { x: l.x + l.pos[n.id] * (L.tw + 10), y: yOf(L, n.level) + (L.rowH - TILE_H) / 2, n, l };
    tiles[l.rb.branch + ":" + n.id] = t;
    if (n.state === "included") byMove[n.move] = t;
  }
  let svg = `<svg class="edges" width="${L.width}" height="${L.height}"><defs>
    ${ROLES.map((r) => `<marker id="ar-${r}" viewBox="0 0 10 10" refX="8" refY="5" markerWidth="7" markerHeight="7" orient="auto-start-reverse"><path d="M0 0 10 5 0 10z" fill="var(--${r.toLowerCase()}-line)" stroke="none"/></marker>`).join("")}
    <marker id="ar-pre" viewBox="0 0 10 10" refX="5" refY="5" markerWidth="8" markerHeight="8"><circle cx="5" cy="5" r="4" fill="var(--prereq)" stroke="none"/></marker></defs>`;
  // progression: parent top -> junction -> child bottom, right angles only; a fork shares one junction
  const kidsOf = {};
  for (const t of Object.values(tiles)) if (t.n.parent && !t.n.join && tiles[t.l.rb.branch + ":" + t.n.parent]) (kidsOf[t.l.rb.branch + ":" + t.n.parent] ??= []).push(t);
  const forkBadges = [], optionOf = {};
  for (const [pk, kids] of Object.entries(kidsOf)) {
    const p = tiles[pk], col = `var(--${p.l.role.toLowerCase()}-line)`;
    const x1 = p.x + L.tw / 2, y1 = p.y, lowest = Math.max(...kids.map((k) => k.y + TILE_H));
    const jy = Math.min(y1 - 6, lowest + 22);   // just under the options, where the choice is made
    const fork = kids.length > 1;
    const live = kids.filter((k) => k.n.state === "included" && p.n.state === "included");
    if (fork) {
      const xs = kids.map((k) => k.x + L.tw / 2).concat(x1);
      svg += `<path d="M${x1} ${y1} V${jy}" stroke="${col}" stroke-width="3"/>`;
      svg += `<path d="M${Math.min(...xs)} ${jy} H${Math.max(...xs)}" stroke="${col}" stroke-width="3"/>`;
      svg += `<rect x="${x1 - 6}" y="${jy - 6}" width="12" height="12" transform="rotate(45 ${x1} ${jy})" fill="#fff" stroke="${col}" stroke-width="2.5"/>`;
      kids.sort((a, b) => a.x - b.x).forEach((k, i) => optionOf[k.l.rb.branch + ":" + k.n.id] = { letter: "ABCD"[i], of: kids.length, parent: p.n });
      const real = live.length > 1;
      forkBadges.push(`<div class="forkpill ${real ? p.l.role : "muted"}" style="left:${x1}px;top:${jy}px" title="${real ? `Fork: the player picks one of ${esc(live.map((k) => mv(k.n.move)).join(", "))} to replace ${esc(mv(p.n.move))}` : `Fork in the shared branch; ${S.view.card.label} can take only ${esc(live.map((k) => mv(k.n.move)).join(", ") || "none of the options")}`}">${real ? `Choose 1 of ${live.length}` : `${live.length} of ${kids.length} for this Pokémon`}</div>`);
    }
    for (const k of kids) {
      const faded = k.n.state !== "included" || p.n.state !== "included";
      const x2 = k.x + L.tw / 2, y2 = k.y + TILE_H;
      const d = fork ? `M${x2} ${jy} V${y2 + 2}` : `M${x1} ${y1} V${jy} H${x2} V${y2 + 2}`;
      svg += `<path d="${d}" stroke="${col}" stroke-width="${faded ? 1.6 : 2.6}" ${faded ? 'stroke-dasharray="5 5" opacity=".5"' : ""} marker-end="url(#ar-${p.l.role})"/>`;
    }
  }
  // joins: the last move of each option -> one junction -> the next node(s); several = a new choice
  const joinGroups = {};
  for (const t of Object.values(tiles)) if (t.n.join && t.n.parent) (joinGroups[t.l.rb.branch + ":" + t.n.parent] ??= []).push(t);
  for (const g of Object.values(joinGroups)) {
    const rb = g[0].l.rb, src = joinSources(rb, g[0].n), col = `var(--${g[0].l.role.toLowerCase()}-line)`;
    const ends = (src ? src.ends : [nodeIn(rb, g[0].n.parent)]).map((e) => tiles[rb.branch + ":" + e.id]).filter(Boolean);
    if (!ends.length) continue;
    const top = Math.min(...ends.map((e) => e.y)), lowest = Math.max(...g.map((k) => k.y + TILE_H));
    const jy = Math.min(top - 6, lowest + 22);
    const xs = ends.concat(g).map((t) => t.x + L.tw / 2), cx = (Math.min(...g.map((k) => k.x)) + Math.max(...g.map((k) => k.x))) / 2 + L.tw / 2;
    for (const e of ends) {
      const faded = e.n.state !== "included";
      svg += `<path d="M${e.x + L.tw / 2} ${e.y} V${jy}" stroke="${col}" stroke-width="${faded ? 1.6 : 2.6}" ${faded ? 'stroke-dasharray="5 5" opacity=".5"' : ""}/>`;
    }
    svg += `<path d="M${Math.min(...xs)} ${jy} H${Math.max(...xs)}" stroke="${col}" stroke-width="3"/>`;
    svg += `<circle cx="${cx}" cy="${jy}" r="5" fill="#fff" stroke="${col}" stroke-width="2.5"><title>The options converge: whichever was taken leads on</title></circle>`;
    for (const k of g) {
      const faded = k.n.state !== "included";
      svg += `<path d="M${k.x + L.tw / 2} ${jy} V${k.y + TILE_H + 2}" stroke="${col}" stroke-width="${faded ? 1.6 : 2.6}" ${faded ? 'stroke-dasharray="5 5" opacity=".5"' : ""} marker-end="url(#ar-${g[0].l.role})"/>`;
    }
    if (g.length > 1) {
      const live = g.filter((k) => k.n.state === "included");
      g.sort((a, b) => a.x - b.x).forEach((k, i) => optionOf[rb.branch + ":" + k.n.id] = { letter: "ABCD"[i], of: g.length, parent: null });
      forkBadges.push(`<div class="forkpill ${live.length > 1 ? g[0].l.role : "muted"}" style="left:${cx}px;top:${jy}px" title="After the previous choice, the player picks one of ${esc(live.map((k) => mv(k.n.move)).join(", "))}">${live.length > 1 ? `Choose 1 of ${live.length}` : `${live.length} of ${g.length} for this Pokémon`}</div>`);
    }
  }
  // a fork at the start of a branch: the player picks one of the first moves
  for (const l of L.lanes) {
    if (l.rb.root) continue;
    const roots = startRoots(l.rb).map((n) => tiles[l.rb.branch + ":" + n.id]).filter(Boolean);
    if (roots.length < 2) continue;
    const col = `var(--${l.role.toLowerCase()}-line)`, jy = Math.max(...roots.map((r) => r.y + TILE_H)) + 22;
    const xs = roots.map((r) => r.x + L.tw / 2), cx = (Math.min(...xs) + Math.max(...xs)) / 2;
    svg += `<path d="M${Math.min(...xs)} ${jy} H${Math.max(...xs)}" stroke="${col}" stroke-width="3"/>`;
    for (const r of roots) svg += `<path d="M${r.x + L.tw / 2} ${jy} V${r.y + TILE_H + 2}" stroke="${col}" stroke-width="2.6" marker-end="url(#ar-${l.role})"/>`;
    roots.sort((a, b) => a.x - b.x).forEach((r, i) => optionOf[l.rb.branch + ":" + r.n.id] = { letter: "ABCD"[i], of: roots.length, parent: null });
    const live = roots.filter((r) => r.n.state === "included");
    forkBadges.push(`<div class="forkpill ${live.length > 1 ? l.role : "muted"}" style="left:${cx}px;top:${jy}px" title="The branch starts with a choice: ${esc(roots.map((r) => mv(r.n.move)).join(", "))}">${live.length > 1 ? `Start: choose 1 of ${live.length}` : `${live.length} of ${roots.length} for this Pokémon`}</div>`);
  }
  // prerequisites: side to side, right angles only
  const preEnds = {};   // tile key -> where each prerequisite line arrives, for its remove button
  for (const [tk, t] of Object.entries(tiles)) {
    // each line arrives at its own height, so their remove buttons never cover each other
    const drawn = (t.n.prereqs || []).filter((pm) => { const p = byMove[pm]; return p && p !== t && !(p.l.rb.branch === t.l.rb.branch && t.n.parent === p.n.id); });
    drawn.forEach((pm, i) => {
      const p = byMove[pm];
      const py = p.y + TILE_H / 2 + 6, ty = t.y + TILE_H / 2 + 4 + Math.round((i - (drawn.length - 1) / 2) * 16);
      let d;
      if (p.x + L.tw + 8 <= t.x) { const mx = Math.round((p.x + L.tw + t.x) / 2); d = `M${p.x + L.tw} ${py} H${mx} V${ty} H${t.x}`; }
      else if (t.x + L.tw + 8 <= p.x) { const mx = Math.round((t.x + L.tw + p.x) / 2); d = `M${p.x} ${py} H${mx} V${ty} H${t.x + L.tw}`; }
      else { const xr = Math.max(p.x, t.x) + L.tw + 10; d = `M${p.x + L.tw} ${py} H${xr} V${ty} H${t.x + L.tw}`; }
      (preEnds[tk] ??= []).push({ move: pm, from: p.n.move, left: p.x + L.tw + 8 <= t.x, y: ty - t.y });
      svg += `<path d="${d}" stroke="var(--prereq)" stroke-width="2" stroke-dasharray="4 4" marker-end="url(#ar-pre)" marker-start="url(#ar-pre)"/>`;
    });
  }
  h += svg + `</svg>` + forkBadges.join("");
  for (const [key, t] of Object.entries(tiles)) {
    const n = t.n, info = S.meta.moves[n.move] || {};
    const sel = S.sel === key, iss = issuesBy[key];
    const reqs = (n.prereqs || []).length + (n.points != null ? 1 : 0), opt = optionOf[key];
    h += `<div class="tile ${t.l.role} ${n.state} ${n.override ? "override" : ""} ${sel ? "sel" : ""} ${iss === "error" ? "err" : iss ? "warn" : ""} ${n.id === t.l.rb.root && n.parent ? "root-mark" : ""} ${opt ? "option" : ""}"
      data-key="${key}" draggable="true" style="left:${t.x}px;top:${t.y}px;width:${L.tw}px;height:${TILE_H}px" title="${esc(mv(n.move))} · Lv ${n.level} · ${esc(n.sources.join(", ") || "not learnable")}">
      <div class="nm">${esc(mv(n.move))}</div><div class="sub">${info.type ? `<img src="${typeImg(info.type)}">` : ""}${esc(info.category || "")}</div>
      ${n.state === "ineligible" ? `<button class="plus" data-plus="${key}" title="Allow ${esc(mv(n.move))} for this Pokémon (eligibility override)">+</button>` : ""}
      ${n.state === "included" ? `<span class="handle" draggable="true" data-handle="${key}" data-mode="progression" title="Drag up to another move: it becomes the next move after ${esc(mv(n.move))}"></span><span class="handle pre" draggable="true" data-handle="${key}" data-mode="prereq" title="Drag down to another move: ${esc(mv(n.move))} requires it">★</span>` : ""}
      ${n.parent && tiles[t.l.rb.branch + ":" + n.parent] ? `<button class="unlink up" data-unlink="${key}" title="Remove the link from ${esc(mv(nodeIn(t.l.rb, n.parent)?.move || ""))} (${esc(mv(n.move))} starts its own path)">×</button>` : ""}
      ${(preEnds[key] || []).map((e) => `<button class="unlink pre ${e.left ? "l" : "r"}" style="top:${e.y - 9}px" data-unpre="${key}|${e.move}" title="Remove: ${esc(mv(n.move))} no longer requires ${esc(mv(e.from))}">×</button>`).join("")}
      ${eggBadge(n)}${(() => { const g = gateOf(t.l.rb, n), tx = gateText(g); return tx ? `<span class="gate ${g.set ? "set" : ""}" title="${g.set ? "Role points set for this move" : "Default gate for its level"}: ${g.role} affinity ${g.points}${g.pips ? `, ${g.pips} mastery pips` : ""}">${tx}</span>` : ""; })()}${reqs ? `<span class="req" title="Requirements">${reqs} req</span>` : ""}${opt ? `<span class="opt" title="Option ${opt.letter} of ${opt.of}${opt.parent ? `: replaces ${esc(mv(opt.parent.move))} if the player picks it` : ": the player picks one"}">${opt.letter}</span>` : ""}</div>`;
  }
  return h + `</div>`;
}
function scrollToContent() {
  const sc = $("#scroller"); if (!sc || !LAYOUT) return;
  const lv = S.view.resolved.flatMap((b) => b.nodes.map((n) => n.level));
  const maxLv = lv.length ? Math.max(...lv) : 20;
  sc.scrollTop = Math.max(0, yOf(LAYOUT, maxLv) - 80);
}
function keyParts(key) { const i = key.indexOf(":"); return [key.slice(0, i), key.slice(i + 1)]; }
// Everything a move needs before it opens: its level, its gate (the staged role points if any) and,
// through the moves it requires (recursively), theirs. Shown as the most of each role.
function moveNode(move) {
  for (const rb of S.view.resolved) { if (rb.missing) continue; const n = rb.nodes.find((x) => x.state === "included" && x.move === move); if (n) return { rb, n }; }
  return null;
}
function needsOf(rb, n, st, seen = new Set()) {
  const out = { level: n.level, roles: {}, pips: [], any: [] };   // any: groups of alternatives (Match any)
  const g = st ? (st.role && st.points !== "" ? { role: st.role, points: +st.points, pips: 0 } : gateOf(rb, n, true)) : gateOf(rb, n);
  const lvl = st ? +st.level || n.level : n.level;
  out.level = lvl;
  const add = (role, pts, via) => { if (pts > 0 && (!out.roles[role] || pts > out.roles[role].points)) out.roles[role] = { points: pts, via }; };
  add(g.role, g.points, null);
  if (g.pips) out.pips.push({ branch: rb.name, pips: g.pips, via: null });
  seen.add(n.move);
  const merge = (sub) => {
    out.level = Math.max(out.level, sub.need.level);
    for (const [r, v] of Object.entries(sub.need.roles)) add(r, v.points, v.via || sub.move);
    sub.need.pips.forEach((p) => out.pips.push({ ...p, via: p.via || sub.move }));
    out.any.push(...sub.need.any);
  };
  // The moves before it on its branch: the game opens a branch's moves in order and stops at the
  // first closed gate (TalentBranchNodeG), so each one's needs count too.
  const parent = n.parent && rb.nodes.find((x) => x.id === n.parent && x.state === "included");
  if (parent && !seen.has(parent.move)) merge({ move: parent.move, need: needsOf(rb, parent, null, seen) });
  const pre = st ? st.prereqs : (n.prereqs || []), match = st ? st.match : (n.match || "all");
  const subs = pre.filter((m) => !seen.has(m)).map((m) => { const f = moveNode(m); return f && { move: m, need: needsOf(f.rb, f.n, null, seen) }; }).filter(Boolean);
  if (match === "any" && subs.length > 1) out.any.push(subs);
  else subs.forEach(merge);
  return out;
}
function needsHTML(rb, n, st) {
  const nd = needsOf(rb, n, st), ab = { Assault: "assault", Defense: "defense", Tactics: "tactics" };
  const via = (m) => m ? `<small>via ${esc(mv(m))}</small>` : "";
  const roles = ROLES.filter((r) => nd.roles[r]).map((r) => `<span class="need ${ab[r]}"><b>${nd.roles[r].points}</b> ${r}${via(nd.roles[r].via)}</span>`);
  const pips = nd.pips.map((p) => `<span class="need pip"><b>${p.pips}\u25c6</b> on ${esc(p.branch)}${via(p.via)}</span>`);
  const alt = (x) => `<b>${esc(mv(x.move))}</b> (${[`Lv ${x.need.level}`, ...ROLES.filter((r) => x.need.roles[r]).map((r) => `${r} ${x.need.roles[r].points}`)].join(", ")}${x.need.any.length ? ", plus more" : ""})`;
  const any = nd.any.map((g) => `<div class="needany">Plus one of: ${g.map(alt).join(" · ")}</div>`).join("");
  return `<div class="needs" id="needsBox"><div class="needs-h">To unlock</div><div class="needs-row"><span class="need nlvl"><b>Lv ${nd.level}</b></span>${roles.join("")}${pips.join("")}${!roles.length && !pips.length ? `<span class="need none">No role points</span>` : ""}</div>${any}</div>`;
}
function nodeByKey(key) {
  const [bid, id] = keyParts(key);
  const rb = S.view.resolved.find((b) => b.branch === bid);
  return rb && { rb, n: rb.nodes.find((x) => x.id === id) };
}
function abilitiesHTML() {
  const m = currentMapping();
  const ab = (m.abilities || []).slice().sort((a, b) => a.level - b.level);
  const name = (a) => (S.meta.abilities[a] || {}).name || a;
  // F066 (D116): its own abilities start the lines; each node shows the ability it grows from.
  const starts = [...new Set(S.view.card.abilities)].map((a, i) => `<span class="mchip start" data-abname="${a}" title="Its own ability${i === 0 ? " (first: unlinked nodes grow from it)" : " (a hatched Pokémon can inherit it)"}">${esc(name(a))}</span>`).join("");
  return `<span class="hint">Starts:</span>${starts}<span class="hint">→</span>` + ab.map((a) => {
    const i = (m.abilities || []).indexOf(a);
    return `<span class="diamond" draggable="true" data-ab="${i}" data-abname="${a.ability}" title="${esc((S.meta.abilities[a.ability] || {}).description || "")} · drag onto the ability it grows from">${a.from ? `<small class="from">${esc(name(a.from))} →</small> ` : ""}${esc(name(a.ability))} <small>Lv ${a.level} · ${a.role}</small>${a.from ? `<button class="unlink-ab" data-unfrom="${i}" title="Remove the growth line (it grows from ${esc(name(S.view.card.abilities[0]))})">×</button>` : ""}</span>`;
  }).join("")
    + `<button class="btn sm" id="addAb">+ Ability node</button><span class="hint">A node replaces the Pokémon's ability only when it grows from it; with no line it grows from ${esc(name(S.view.card.abilities[0]))}. Hatched Pokémon start with the ability they inherited.</span>`;
}

// ------------------------------------------------------------------------------- inspector
// Where the move comes from for this Pokémon in the base game (the "original attributes").
function originHTML(move) {
  const c = S.view.card, p = c.pool, lu = p.levelup[move], own = p.own_levels && p.own_levels[move];
  const rows = [];
  if (lu) rows.push(["Level-up", own != null ? `Lv ${own}` + (own !== lu.level ? ` (line learns it at Lv ${lu.level})` : "") : `Lv ${lu.level} · learned by an earlier form of the line`]);
  if (p.tm.includes(move)) rows.push(["TM", "Compatible"]);
  if (p.hm.includes(move)) rows.push(["HM", "Compatible"]);
  if (p.tutor.includes(move)) rows.push(["Move tutor", "Available"]);
  if (p.egg.includes(move)) rows.push(["Egg move", "Breeding"]);
  if (!rows.length) rows.push(["Learnset", "Not in this Pokémon's learnset"]);
  const dec = (currentMapping().decisions || {})[move];
  if (dec) rows.push(["Decision", (dec.kind === "teach" ? "Teach-only" : "Excluded") + (dec.reason ? " · " + esc(dec.reason) : "")]);
  return `<div class="sec">Original learnset</div><dl class="orig">${rows.map(([k, v]) => `<dt>${k}</dt><dd>${v}</dd>`).join("")}</dl>`;
}
function moveHeadHTML(move) {
  const info = S.meta.moves[move] || {};
  return `<h2 class="mhead">${info.type ? `<img src="${typeImg(info.type)}" title="${esc(info.type)}" style="width:40px;height:20px;image-rendering:pixelated">` : ""}${esc(mv(move))}<small class="muted">${esc(info.category || "")}</small></h2>
    ${moveStats(info)}
    <div class="desc">${esc(info.description)}</div>`;
}
// F065 (D115-3): a move node's egg flag. Absent: an egg move when the family's upstream list has it.
function eggState(n) {
  if (n.egg === "only" || n.egg === "off") return n.egg;
  if (n.egg === "also" || (S.view.eggs && S.view.eggs.upstream.includes(n.move))) return "also";
  return "";
}
function eggBadge(n) {
  const e = eggState(n);
  return e === "only" ? `<span class="egg only" title="Egg only: not learned by level, only by hatching with it">EGG ONLY</span>`
       : e === "also" ? `<span class="egg" title="Also an egg move (breeding passes it on)">EGG</span>` : "";
}
function setEgg(key, val) {
  const [bid, id] = keyParts(key), br = branchDef(bid), node = br && br.nodes[id];
  if (!node) return;
  if (val === "only" && (node.parent || Object.values(br.nodes).some((x) => x.parent === id) || Object.keys(br.nodes).length !== 1))
    return toast("Egg only moves stand alone: unlink the moves before and after it first (it becomes its own branch).", "err");
  edit(() => { const x = editableBranch(bid).nodes[id]; if (val) x.egg = val; else delete x.egg; });
  toast(val === "only" ? "Egg only: no level reaches it; hatching with it does." : "Egg flag changed.");
}
function eggsHTML() {
  const e = S.view.eggs; if (!e) return "";
  const off = new Set(currentMapping().egg_off || []);
  const name = (m) => (e.names[m] && e.names[m] !== m ? e.names[m] : mv(m));
  const on = e.list.map((m) => `<span class="mchip">${esc(name(m))}${e.upstream.includes(m) ? `<button data-eggoff="${m}" title="Not an egg move for this family">×</button>` : ""}</span>`).join("");
  const removed = e.upstream.filter((m) => !e.list.includes(m)).map((m) => `<span class="mchip struck">${esc(name(m))}${off.has(m) ? `<button data-eggon="${m}" title="Restore">↺</button>` : ""}</span>`).join("");
  return `${on || `<span class="hint">No egg moves.</span>`}${removed}<span class="hint">${e.changed ? "Changed from the game's list. " : ""}Flag a move on the tree as Egg or Egg only in the inspector.</span>`;
}
function inspectorHTML() {
  if (!S.sel && S.insp) {
    const x = S.insp, c = S.view.card, dec = (currentMapping().decisions || {})[x];
    const teachable = c.pool.tm.includes(x) || c.pool.hm.includes(x) || c.pool.tutor.includes(x) || c.pool.egg.includes(x);
    const inScope = x in c.pool.levelup;
    return `<div class="insp">${moveHeadHTML(x)}${originHTML(x)}
      <div class="sec">This Pokémon</div>
      <div class="hint" style="margin-bottom:10px">Not on the tree. Drag it from the list onto a level row (new branch) or onto a tile (next move).${inScope ? " It is in the learnset, so it needs a decision before the Pokémon is complete." : ""}</div>
      <div class="chips">${dec ? `<button class="btn sm" data-undec="${x}">Clear decision</button>` : `${teachable ? `<button class="btn sm" data-teach="${x}">Keep teach-only</button>` : ""}${inScope ? `<button class="btn sm" data-excl="${x}">Exclude…</button>` : ""}`}</div></div>`;
  }
  if (!S.sel) {
    const missing = S.view.coverage.missing;
    return `<div class="hint" style="padding:8px 0 14px">Select a move on the tree, or click one in the list, to see its details and requirements. Click empty space or press Esc to deselect.</div>
      <div class="sec">Learnset moves without a decision (${missing.length})</div>
      ${missing.length ? `<div class="chips">${missing.map((x) => `<button class="mchip todo-chip" data-inspect="${x}">${esc(mv(x))}</button>`).join("")}</div>` : `<div class="hint">✓ Every learnset move is placed, teach-only or excluded.</div>`}`;
  }
  const found = nodeByKey(S.sel);
  if (!found || !found.n) { S.sel = null; return inspectorHTML(); }
  const { rb, n } = found, info = S.meta.moves[n.move] || {};
  const st = S.stage && S.stage.key === S.sel ? S.stage : (S.stage = { key: S.sel, level: n.level, role: n.role || (n.affinity != null ? rb.role : ""), points: n.points ?? n.affinity ?? "", prereqs: [...(n.prereqs || [])], match: n.match || "all" });
  const onTree = S.view.resolved.flatMap((b) => b.nodes.filter((x) => x.state === "included" && x.move !== n.move).map((x) => x.move));
  const users = Object.entries(S.data.species).filter(([, s]) => s.branches.some((b) => b.branch === rb.branch)).map(([sp]) => sp);
  return `<div class="insp">
    ${moveHeadHTML(n.move)}
    ${originHTML(n.move)}
    <div class="sec">Requirements</div>
    <div class="src">${n.sources.map((s) => `<span class="${s.split(" ")[0]}">${esc(s)}</span>`).join("") || `<span>Not learnable</span>`}${n.override ? `<span class="Tutor">Eligibility override</span>` : ""}</div>
    <div class="hint">Shared branch <b>${esc(rb.name)}</b> (${esc(rb.role)}) · used by ${users.length} saved Pokémon · node <code>${esc(n.id)}</code>${n.state !== "included" ? ` · <b>${n.state === "skipped" ? "skipped for this Pokémon" : "this Pokémon cannot learn it"}</b>` : ""}</div>
    ${n.join ? `<div class="hint">Comes after the fork below it, whichever option the player took${(() => { const j = joinSources(rb, n); return j ? ` (${esc(j.ends.map((e) => mv(e.move)).join(" / "))})` : ""; })()}.</div>` : ""}
    <div class="field"><label>Minimum level</label><input class="num" type="number" min="1" max="100" id="iLevel" value="${st.level}"></div>
    <div class="field"><label>Egg move</label><select class="sel" id="iEgg" title="Breeding passes egg moves on (existing egg rules)">
      ${[["", S.view.eggs && S.view.eggs.upstream.includes(n.move) ? "Game default (egg move)" : "Game default (not an egg move)"], ["also", "Egg: learned at its level and an egg move"], ["only", "Egg only: only by hatching with it"], ["off", "Not an egg move"]]
        .map(([v, l]) => `<option value="${v}" ${(n.egg || "") === v ? "selected" : ""}>${l}</option>`).join("")}</select></div>
    ${(() => { const d = gateOf(rb, n, true), custom = !!st.role;
      return `<div class="field col"><label>Role points</label><div class="row rp"><select class="sel" id="iRole"><option value="">Default</option>${ROLES.map((r) => `<option ${st.role === r ? "selected" : ""}>${r}</option>`).join("")}</select>
      <button class="btn sm step" data-pstep="-5" title="5 fewer (starts a custom gate)">−</button><input class="num ${custom ? "" : "dflt"}" type="number" min="0" max="255" id="iPoints" value="${custom ? st.points : d.points}" ${custom ? "" : "disabled"} title="${custom ? "Role points for this move" : "The default gate: pick a role or use − / + to set your own"}"><button class="btn sm step" data-pstep="5" title="5 more (starts a custom gate)">+</button></div></div>
      <div class="hint" style="margin-top:-4px">${custom ? `Custom: replaces the default (${esc(d.role)} ${d.points}${d.pips ? ` + ${d.pips}\u25c6` : ""}) and needs no mastery pips. 0 removes the gate.` : `Default for Lv ${n.level}${d.step ? `, step ${d.step + 1} on its branch` : ""}${d.pips ? `, plus ${d.pips} mastery pips on this branch` : ""}. Pick a role or use − / + to set your own.`}</div>
      ${needsHTML(rb, n, st)}`; })()}
    <div class="field col"><label>Moves learned</label>
      <div class="chips" style="margin-top:8px">${st.prereqs.map((p, i) => `<span class="mchip">${esc(mv(p))}<button data-rmpre="${i}" title="Remove">×</button></span>`).join("")}
        <select class="sel" id="iAddPre" style="min-width:150px"><option value="">+ Add move</option>${[...new Set(onTree)].filter((x) => !st.prereqs.includes(x)).sort((a, b) => mv(a).localeCompare(mv(b))).map((x) => `<option value="${x}">${esc(mv(x))}</option>`).join("")}</select></div></div>
    <div class="field col"><div class="row"><label class="grow">Match</label><select class="sel" id="iMatch"><option value="all" ${st.match === "all" ? "selected" : ""}>All</option><option value="any" ${st.match === "any" ? "selected" : ""}>Any</option></select></div>
      <div class="hint" style="margin-top:6px">Previously unlocked moves count: a move still counts after its branch upgrades it.</div></div>
    <button class="btn primary" id="iApply" style="width:100%;justify-content:center;padding:13px;font-size:17px">Apply to draft</button>
    <div class="sec">This Pokémon</div>
    <div class="chips">
      ${n.state === "included" ? `<button class="btn sm" data-act="skip">Skip for this Pokémon</button>` : ""}
      ${n.state === "skipped" ? `<button class="btn sm" data-act="unskip">Restore</button>` : ""}
      ${n.state === "ineligible" ? `<button class="btn sm primary" data-act="allow">+ Allow (eligibility override)</button>` : ""}
      ${n.override ? `<button class="btn sm" data-act="disallow">Remove override</button>` : ""}
      ${n.parent && n.state === "included" ? `<button class="btn sm" data-act="root" title="This Pokémon starts the branch here">Start branch here</button>` : ""}
      ${n.id === rb.root && rb.nodes.some((x) => x.id !== n.id && !x.parent) === false && n.parent ? `<button class="btn sm" data-act="unroot">Start from the top</button>` : ""}
      <button class="btn sm" data-act="unmap" title="Remove the whole branch from this Pokémon">Unmap branch</button></div>
    <div class="sec">Shared branch (all Pokémon using it)</div>
    <div class="chips">
      ${n.join ? `<button class="btn sm" data-act="unjoin" title="Make it follow ${esc(mv(nodeIn(rb, n.parent)?.move || ""))} only, as another option">Follow one option only</button>` : n.parent && joinSources(rb, n) ? `<button class="btn sm" data-act="join" title="It follows whichever option of the fork was taken">Follow every option (join)</button>` : ""}
      ${n.parent ? `<button class="btn sm" data-act="detach" title="Make it a new root? No: moves it to start a separate path">Unlink from ${esc(mv(rb.nodes.find((x) => x.id === n.parent)?.move || ""))}</button>` : ""}
      <button class="btn sm danger" data-act="delete">Delete from branch</button>
      <button class="btn sm" data-act="rename">Rename / role…</button></div>
  </div>`;
}
function onTreeMoves() {
  return new Set(S.view.resolved.flatMap((b) => b.nodes.filter((n) => n.state === "included").map((n) => n.move)));
}
function poolItem(x, onTree, badge = "", prefix = "", extra = "", active = false) {
  const info = S.meta.moves[x] || {};
  return `<div class="pool-item ${onTree.has(x) ? "on-tree" : ""} ${active ? "active" : ""}" draggable="true" data-move="${x}" data-name="${esc(mv(x).toLowerCase())}">
    <span class="grip">⋮⋮</span>${info.type ? `<img src="${typeImg(info.type)}" title="${info.type}">` : ""}
    <span class="nm">${esc(mv(x))}${onTree.has(x) ? " ✓" : ""}</span>
    ${badge}<span class="lv" title="Power ${info.power > 1 ? info.power : "—"} · PP ${info.pp || "—"} · ${info.energy ?? "?"}% energy${(info.effects || []).map((e) => " · " + (e.chance && e.chance < 100 ? e.chance + "% " : "") + e.effect).join("")}">${prefix}${info.category ? info.category[0] : ""}${info.power > 1 ? " " + info.power : ""} · ${info.energy ?? "?"}%E</span>${extra}</div>`;
}
// Every move the Pokémon can learn today, by source: drag any of them onto the tree.
function learnsHTML() {
  const c = S.view.card, onTree = onTreeMoves(), lu = c.pool.levelup;
  const natural = Object.keys(lu).sort((a, b) => lu[a].level - lu[b].level || mv(a).localeCompare(mv(b)));
  const byName = (l) => [...l].sort((a, b) => mv(a).localeCompare(mv(b)));
  const groups = [
    ["natural", "Learns naturally", natural, (x) => "Lv " + lu[x].level + " · "],
    ["tm", "Compatible TMs", byName(c.pool.tm), () => ""],
    ["hm", "Compatible HMs", byName(c.pool.hm), () => ""],
    ["tutor", "Move tutors", byName(c.pool.tutor), () => ""],
    ["egg", "Egg moves", byName(c.pool.egg), () => ""],
  ];
  const dec = currentMapping().decisions || {}, missing = new Set(S.view.coverage.missing);
  const mapped = (x) => onTree.has(x) || !!dec[x];
  const badge = (x) => dec[x] ? `<span class="dec ${dec[x].kind}" title="${esc(dec[x].reason || "")}">${dec[x].kind === "teach" ? "Teach" : "Excl"}</span>`
    : missing.has(x) ? `<span class="todo" title="Learnset move with no decision yet: place it, keep it teach-only or exclude it"></span>` : "";
  return `<div class="lhead">
      <input id="learnQ" type="search" placeholder="Filter moves…" value="${esc(S.learnQ)}">
      <label class="tgl" title="Hide moves already on the tree, kept teach-only or excluded"><input type="checkbox" id="hideMapped" ${S.hideMapped ? "checked" : ""}><span class="sw"></span>Hide mapped</label></div>
    <div class="lbody">${groups.map(([k, label, list, pre]) => {
      const shown = S.hideMapped ? list.filter((x) => !mapped(x)) : list;
      return `<details data-grp="${k}" ${S.learnClosed[k] ? "" : "open"}><summary>${label}<span class="n">${S.hideMapped && shown.length !== list.length ? `${shown.length} of ${list.length}` : list.length}</span></summary>
      ${shown.length ? shown.map((x) => poolItem(x, onTree, badge(x), pre(x), "", S.insp === x)).join("") : `<div class="none">${list.length ? "All mapped." : "None."}</div>`}</details>`;
    }).join("")}</div>`;
}
// A move clicked in the list: on the tree, select its tile; otherwise show it in the inspector.
function inspectMove(move) {
  for (const b of S.view.resolved) {
    const n = b.nodes.find((x) => x.move === move && x.state === "included");
    if (n) { S.sel = b.branch + ":" + n.id; S.insp = null; S.stage = null; renderEditor();
      const el = document.querySelector(`.tile[data-key="${CSS.escape(S.sel)}"]`); if (el) el.scrollIntoView({ block: "center", inline: "nearest", behavior: "smooth" }); return; }
  }
  S.sel = null; S.stage = null; S.insp = move; renderEditor();
}
function filterLearns() {
  const q = S.learnQ.trim().toLowerCase();
  document.querySelectorAll("#learns .pool-item").forEach((el) => { el.style.display = !q || el.dataset.name.includes(q) ? "" : "none"; });
}
function issuesHTML() {
  const is = S.view.issues;
  if (!is.length) return `<div class="hint" style="padding:16px 0">✓ No conflicts. Checked: cycles, duplicate moves, unreachable prerequisites, decreasing level gates, fork limits, capacity, inheritance and fork choices that close later options.</div>`;
  const stale = is.filter((i) => i.code === "missing" && i.branch);
  const staleOf = (i) => i.code === "missing" && i.branch ? i.branch : ((/^branch (\S+) does not exist$/.exec(i.text) || [])[1] || "");
  const fix = (i) => staleOf(i) ? `<button class="btn sm" data-rmstale="${esc(staleOf(i))}" title="This Pokémon's mapping still lists a branch that was deleted (for example by the clean slate). Remove the link.">Remove</button>` : "";
  return (stale.length > 1 ? `<div class="issues-act"><span>${stale.length} links to deleted branches</span><button class="btn sm" data-rmstale="*">Remove all</button></div>` : "")
    + is.map((i, k) => `<div class="issue ${i.level}" data-issue="${k}" title="${i.node || i.branch ? "Show it" : ""}"><b>${i.level === "error" ? "Conflict" : "Warning"}</b><span>${esc(i.text)}</span>${fix(i)}</div>`).join("")
    + (S.view.compile_error && !stale.length ? `<div class="issue error"><b>Game</b><span>${esc(S.view.compile_error)}</span></div>` : "");
}

// ------------------------------------------------------------------------------- wiring
function wireEditor() {
  const app = $("#app");
  const nb = $("#nameBtn"), nm = $("#nameMenu");
  if (nb && nm) {
    nb.onclick = (e) => { e.stopPropagation(); nm.hidden = !nm.hidden; };
    nm.onclick = (e) => { const it = e.target.closest("[data-sp]"); if (it) { nm.hidden = true; location.hash = "#/p/" + it.dataset.sp; } };
  }
  $("#bUndo").onclick = undo; $("#bRedo").onclick = redo;
  $("#copyReset").onchange = (e) => {
    const v = e.target.value; e.target.value = "";
    if (v.startsWith("copy:")) copyTreeFrom(v.slice(5)); else if (v === "reset") resetSpecies(); else if (v === "discard") discard();
  };
  app.querySelectorAll("[data-acc-h]").forEach((h) => h.onclick = (e) => {   // exactly one open
    e.stopPropagation();
    S.leftOpen = h.dataset.accH; localStorage.setItem("ascLeftOpen", S.leftOpen);
    app.querySelectorAll(".acc-pane").forEach((p) => { const on = p.dataset.acc === S.leftOpen; p.classList.toggle("open", on); p.querySelector(".acc-h").setAttribute("aria-expanded", on); });
  });
  $("#bSave").onclick = saveMapping; $("#bPlay").onclick = playtestDialog; $("#bAuto").onclick = autoPopulate;
  wireStatus();
  $("#zIn").onclick = () => { S.zoom = Math.min(2, S.zoom + .15); renderEditor(); };
  $("#zOut").onclick = () => { S.zoom = Math.max(.5, S.zoom - .15); renderEditor(); };
  $("#allLv").onclick = () => { S.allLevels = !S.allLevels; renderEditor(); };
  $("#zFit").onclick = () => { S.zoom = 1; S.allLevels = false; renderEditor(); scrollToContent(); };
  $("#scroller").addEventListener("wheel", (e) => { if (e.metaKey || e.ctrlKey) { e.preventDefault(); S.zoom = Math.max(.5, Math.min(2, S.zoom - Math.sign(e.deltaY) * .1)); renderEditor(); } }, { passive: false });
  const grid = $("#grid");
  grid.onclick = (e) => {
    const plus = e.target.closest("[data-plus]");
    if (plus) { e.stopPropagation(); return allowNode(plus.dataset.plus); }
    const un = e.target.closest("[data-unlink]");
    if (un) { e.stopPropagation(); return unlinkParent(un.dataset.unlink); }
    const up = e.target.closest("[data-unpre]");
    if (up) { e.stopPropagation(); const i = up.dataset.unpre.indexOf("|"); return removePrereq(up.dataset.unpre.slice(0, i), up.dataset.unpre.slice(i + 1)); }
    const t = e.target.closest(".tile");
    if (t) { S.sel = t.dataset.key; S.insp = null; S.stage = null; renderEditor(); }
  };
  app.querySelectorAll(".lane").forEach((el) => el.onclick = () => renameBranch(el.dataset.branch));
  // drag and drop
  grid.addEventListener("dragstart", (e) => {
    const h = e.target.closest("[data-handle]");
    if (h) {
      e.dataTransfer.setData("text/asc-link", h.dataset.mode + "|" + h.dataset.handle); e.dataTransfer.effectAllowed = "link"; e.stopPropagation();
      e.dataTransfer.setDragImage(BLANK_IMG, 0, 0);   // the floating arrow shows the drag instead
      return dragBegin("link", h.dataset.mode, h.dataset.handle);
    }
    const t = e.target.closest(".tile");
    if (t) { e.dataTransfer.setData("text/asc-tile", t.dataset.key); e.dataTransfer.effectAllowed = "move"; dragBegin("tile", null, t.dataset.key); }
  });
  const learns = $("#learns");
  learns.addEventListener("dragstart", (e) => { const p = e.target.closest("[data-move]"); if (p) { e.dataTransfer.setData("text/asc-move", p.dataset.move); e.dataTransfer.effectAllowed = "copy"; dragBegin("move"); } });
  $("#learnQ").oninput = (e) => { S.learnQ = e.target.value; filterLearns(); };
  learns.querySelectorAll("details[data-grp]").forEach((d) => d.ontoggle = () => { S.learnClosed[d.dataset.grp] = !d.open; });
  $("#hideMapped").onchange = (e) => { S.hideMapped = e.target.checked; localStorage.setItem("ascHideMapped", S.hideMapped ? "1" : "0"); renderEditor(); };
  learns.onclick = (e) => { const it = e.target.closest("[data-move]"); if (it) inspectMove(it.dataset.move); };
  filterLearns();
  const learnScroll = S.learnScroll || 0; learns.querySelector(".lbody").scrollTop = learnScroll;
  learns.querySelector(".lbody").onscroll = (e) => { S.learnScroll = e.target.scrollTop; };
  const pbody = $("#pbody");
  pbody.addEventListener("dragstart", (e) => { const p = e.target.closest("[data-move]"); if (p) { e.dataTransfer.setData("text/asc-move", p.dataset.move); e.dataTransfer.effectAllowed = "copy"; dragBegin("move"); } });
  grid.addEventListener("dragover", (e) => {
    e.preventDefault();
    DRAG.x = e.clientX; DRAG.y = e.clientY;
    dragHover(tileAt(e.clientX, e.clientY) || e.target.closest(".tile"));
    const r = grid.getBoundingClientRect(), lv = levelAt(LAYOUT, e.clientY - r.top);
    const dm = $("#dropmark"); dm.style.display = DRAG.kind === "link" || DRAG.hover ? "none" : "block"; dm.style.top = yOf(LAYOUT, lv) + "px";
  });
  grid.addEventListener("dragleave", (e) => { if (!grid.contains(e.relatedTarget)) $("#dropmark").style.display = "none"; });
  grid.addEventListener("drop", (e) => {
    e.preventDefault(); $("#dropmark").style.display = "none"; dragEnd();
    const r = grid.getBoundingClientRect(), x = e.clientX - r.left, lv = levelAt(LAYOUT, e.clientY - r.top);
    const role = ROLES.find((ro) => x >= LAYOUT.roleX[ro] && x < LAYOUT.roleX[ro] + LAYOUT.roleX[ro + "W"]) || "Assault";
    const target = e.target.closest(".tile");
    const link = e.dataTransfer.getData("text/asc-link"), tile = e.dataTransfer.getData("text/asc-tile"), move = e.dataTransfer.getData("text/asc-move");
    if (link) {
      const [mode, src] = [link.slice(0, link.indexOf("|")), link.slice(link.indexOf("|") + 1)];
      if (!target || target.dataset.key === src) return;
      return mode === "prereq" ? connect(target.dataset.key, src, "prereq") : connect(src, target.dataset.key, "progression");
    }
    if (tile && !target) return moveTile(tile, role, lv);
    if (tile && target && tile !== target.dataset.key) return connect(target.dataset.key, tile, "progression");
    if (move) return placeMove(move, target ? target.dataset.key : null, role, lv);
  });
  // panel
  pbody.onclick = (e) => {
    const d = e.target.dataset;
    if (d.inspect) { inspectMove(d.inspect); }
    else if (d.teach) edit((m) => { m.decisions[d.teach] = { kind: "teach", reason: "Kept teach-only (TM, tutor or egg)." }; });
    else if (d.excl) excludeMove(d.excl);
    else if (d.undec) edit((m) => { delete m.decisions[d.undec]; });
    else if (d.rmpre !== undefined) { S.stage.prereqs.splice(+d.rmpre, 1); renderPanelOnly(); }
    else if (d.act) nodeAction(d.act);
    else if (d.pstep && S.stage) {   // role points stepper: starts from the default gate
      const found = nodeByKey(S.sel), base = S.stage.points === "" && found ? gateOf(found.rb, found.n, true).points : +S.stage.points;
      S.stage.points = Math.max(0, Math.min(255, base + +d.pstep));
      if (!S.stage.role && found) S.stage.role = found.rb.role;
      renderPanelOnly();
    }
    const is = e.target.closest("[data-issue]");
    if (is) jumpToIssue(S.view.issues[+is.dataset.issue]);
  };
  pbody.onchange = (e) => {
    if (e.target.id === "iEgg" && S.sel) return setEgg(S.sel, e.target.value);   // F065
    if (!S.stage) return;
    if (e.target.id === "iAddPre" && e.target.value) { S.stage.prereqs.push(e.target.value); renderPanelOnly(); }
    if (e.target.id === "iMatch") { S.stage.match = e.target.value; renderPanelOnly(); }
    if (e.target.id === "iRole") {   // a role starts a custom gate from the default; Default drops it
      const found = nodeByKey(S.sel);
      S.stage.role = e.target.value;
      if (!S.stage.role) S.stage.points = "";
      else if (S.stage.points === "" && found) S.stage.points = gateOf(found.rb, found.n, true).points;
      renderPanelOnly();
    }
    if (e.target.id === "iPoints" || e.target.id === "iLevel") refreshNeeds();
  };
  pbody.oninput = (e) => {
    if (!S.stage) return;
    if (e.target.id === "iLevel") S.stage.level = +e.target.value;
    if (e.target.id === "iPoints") S.stage.points = e.target.value === "" ? "" : +e.target.value;
  };
  if ($("#iApply")) $("#iApply").onclick = applyStage;
  $("#abil").onclick = (e) => {
    if (e.target.id === "addAb") return abilityDialog();
    const x = e.target.closest("[data-unfrom]");   // F066: remove a growth line
    if (x) return edit((mm) => { delete mm.abilities[+x.dataset.unfrom].from; });
    const d = e.target.closest("[data-ab]"); if (d) abilityDialog(+d.dataset.ab);
  };
  // F066 (D116): drag an ability node onto the ability it grows from to draw its growth line.
  $("#abil").ondragstart = (e) => { const d = e.target.closest("[data-ab]"); if (d) e.dataTransfer.setData("text/asc-ab", d.dataset.ab); };
  $("#abil").ondragover = (e) => { if (e.target.closest("[data-abname]")) e.preventDefault(); };
  $("#abil").ondrop = (e) => {
    const t = e.target.closest("[data-abname]"), src = e.dataTransfer.getData("text/asc-ab");
    if (!t || src === "") return;
    e.preventDefault();
    const m = currentMapping(), a = m.abilities[+src], from = t.dataset.abname;
    if (!a || from === a.ability) return;
    const earlier = m.abilities.filter((b) => b.level < a.level).map((b) => b.ability);
    if (!S.view.card.abilities.includes(from) && !earlier.includes(from)) return toast("It can only grow from one of its own abilities or an earlier ability node.", "err");
    edit((mm) => { mm.abilities[+src].from = from; });
    toast(`${(S.meta.abilities[a.ability] || {}).name || a.ability} grows from ${(S.meta.abilities[from] || {}).name || from}.`);
  };
  $("#eggs").onclick = (e) => {   // F065: the family's egg moves
    const off = e.target.closest("[data-eggoff]"), on = e.target.closest("[data-eggon]");
    if (off) edit((mm) => { mm.egg_off = [...new Set([...(mm.egg_off || []), off.dataset.eggoff])]; });
    if (on) edit((mm) => { mm.egg_off = (mm.egg_off || []).filter((x) => x !== on.dataset.eggon); if (!mm.egg_off.length) delete mm.egg_off; });
  };
}
// Refresh only the "To unlock" box: re-rendering the whole inspector on a field's change (which fires
// on blur) would replace the button being clicked, such as Apply to draft.
function refreshNeeds() {
  const box = $("#needsBox"), found = S.sel && nodeByKey(S.sel);
  if (box && found && found.n && S.stage) box.outerHTML = needsHTML(found.rb, found.n, S.stage);
}
function renderPanelOnly() { $("#pbody").innerHTML = inspectorHTML(); if ($("#iApply")) $("#iApply").onclick = applyStage; }
// A conflict takes you to its move, or to its branch's lane; a link to a deleted branch has nothing
// to show, so it offers to remove the link.
function jumpToIssue(i) {
  const gone = i.code === "missing" && i.branch ? i.branch : (/^branch (\S+) does not exist$/.exec(i.text) || [])[1];
  if (gone) { S.issuesOpen = true; paintStatus(); return toast(`${gone} was deleted; use Remove to drop the link.`); }
  if (i.node) {
    S.sel = i.branch + ":" + i.node; S.insp = null; S.stage = null; renderEditor();
    const el = document.querySelector(`.tile[data-key="${CSS.escape(S.sel)}"]`);
    if (el) { el.scrollIntoView({ block: "center", inline: "center", behavior: "smooth" }); flashEl(el); }
    return;
  }
  const lane = i.branch && document.querySelector(`.lane[data-branch="${CSS.escape(i.branch)}"]`);
  if (lane) { lane.scrollIntoView({ block: "nearest", inline: "center", behavior: "smooth" }); flashEl(lane); return; }
  toast(i.text);
}
function flashEl(el) { el.classList.remove("jumped"); void el.offsetWidth; el.classList.add("jumped"); setTimeout(() => el.classList.remove("jumped"), 1800); }
function removeStale(bid) {
  const gone = new Set(bid === "*" ? S.view.issues.filter((i) => i.code === "missing" && i.branch).map((i) => i.branch) : [bid]);
  if (!gone.size) return;
  edit((m) => { m.branches = m.branches.filter((b) => !gone.has(b.branch)); });
  toast(`Removed ${gone.size} link${gone.size === 1 ? "" : "s"} to deleted branches.`);
}

// ------------------------------------------------------------------------- drag feedback
// While dragging: the view scrolls when the pointer nears (or passes) the top or bottom edge of the
// level grid, with a bar saying how many moves are out of sight that way; a link drag draws a faded
// arrow from its handle to the pointer, snapping onto the move under it; that move is highlighted
// (green: drop here, red: not here). After a link is made both moves pulse and the link flashes.
const DRAG = { kind: null, mode: null, src: null, x: 0, y: 0, raf: 0, hover: null };
const BLANK_IMG = Object.assign(new Image(), { src: "data:image/gif;base64,R0lGODlhAQABAIAAAAAAAP///yH5BAEAAAAALAAAAAABAAEAAAIBRAA7" });
// Edge scrolling speed in pixels per second (so 120 Hz screens scroll no faster): it starts slow
// at the edge and eases up the deeper the pointer goes.
const EDGE = 70, EDGE_OUT = 140, SCROLL_MIN = 60, SCROLL_MAX = 520;
function dragBegin(kind, mode = null, src = null) {
  Object.assign(DRAG, { kind, mode, src, hover: null, x: -1, y: -1, t: 0, ax: 0, ay: 0 });
  const sc = $("#scroller"); if (!sc) return;
  if (src) tileEl(src)?.classList.add("drag-src");
  for (const side of ["top", "bottom"]) if (!document.querySelector(`.edgezone.${side}`)) document.body.insertAdjacentHTML("beforeend", `<div class="edgezone ${side}"></div>`);
  cancelAnimationFrame(DRAG.raf); DRAG.raf = requestAnimationFrame(dragTick);
}
function dragEnd() {
  cancelAnimationFrame(DRAG.raf); Object.assign(DRAG, { kind: null, raf: 0, hover: null });
  document.querySelectorAll(".tile.drop-ok, .tile.drop-no, .tile.drag-src").forEach((t) => t.classList.remove("drop-ok", "drop-no", "drag-src"));
  document.querySelectorAll("#ghostLink, .edgezone").forEach((el) => el.remove());
}
function tileAt(x, y) { return document.elementFromPoint(x, y)?.closest("#grid .tile") || null; }
function tileEl(key) { return key ? document.querySelector(`.tile[data-key="${CSS.escape(key)}"]`) : null; }
// Whether the dragged thing can be dropped on this tile.
function dropAllowed(t) {
  if (!t || !DRAG.kind) return false;
  if (DRAG.kind === "move") return true;
  if (t.dataset.key === DRAG.src) return false;
  if (DRAG.kind === "link") return !linkProblem(DRAG.src, t.dataset.key, DRAG.mode);
  return true;
}
function dragHover(t) {
  if (t === DRAG.hover) return;
  DRAG.hover?.classList.remove("drop-ok", "drop-no");
  DRAG.hover = t;
  if (t && DRAG.kind && t.dataset.key !== DRAG.src) t.classList.add(dropAllowed(t) ? "drop-ok" : "drop-no");
  if (DRAG.kind === "link") drawGhost();
}
function edgeSpeed(depth) {   // depth 0..1 into the edge zone (beyond 1 = past the edge)
  const f = Math.min(1, Math.max(0, depth));
  return SCROLL_MIN + (SCROLL_MAX - SCROLL_MIN) * f * f;
}
function dragTick(now) {
  if (!DRAG.kind) return;
  const dt = DRAG.t ? Math.min(0.05, (now - DRAG.t) / 1000) : 1 / 60; DRAG.t = now;
  const sc = $("#scroller");
  if (sc && DRAG.x >= 0) {
    const r = sc.getBoundingClientRect(), top = r.top + (sc.querySelector(".colhead")?.offsetHeight || 0);   // below the role headings
    let vy = 0, vx = 0;
    if (DRAG.x >= r.left && DRAG.x <= r.right) {
      if (DRAG.y < top + EDGE && DRAG.y > r.top - EDGE_OUT) vy = -edgeSpeed((top + EDGE - DRAG.y) / (EDGE * 1.5));
      else if (DRAG.y > r.bottom - EDGE && DRAG.y < r.bottom + EDGE_OUT) vy = edgeSpeed((DRAG.y - (r.bottom - EDGE)) / (EDGE * 1.5));
    }
    if (DRAG.y >= r.top && DRAG.y <= r.bottom) {
      if (DRAG.x < r.left + EDGE / 2 && DRAG.x > r.left) vx = -edgeSpeed((r.left + EDGE / 2 - DRAG.x) / EDGE);
      else if (DRAG.x > r.right - EDGE / 2 && DRAG.x < r.right) vx = edgeSpeed((DRAG.x - (r.right - EDGE / 2)) / EDGE);
    }
    // Whole pixels only (browsers drop fractional scroll steps), carrying the remainder.
    DRAG.ay = vy ? DRAG.ay + vy * dt : 0; DRAG.ax = vx ? DRAG.ax + vx * dt : 0;
    const sy = Math.trunc(DRAG.ay), sx = Math.trunc(DRAG.ax);
    if (sy) { sc.scrollTop += sy; DRAG.ay -= sy; }
    if (sx) { sc.scrollLeft += sx; DRAG.ax -= sx; }
    dragHover(tileAt(DRAG.x, DRAG.y));   // also while scrolling under a still pointer
    paintEdgeZones(sc, r, vy);
    if (DRAG.kind === "link") drawGhost();
  }
  DRAG.raf = requestAnimationFrame(dragTick);
}
// The bars over the top and bottom of the grid: how many moves are out of sight that way.
function paintEdgeZones(sc, r, vy) {
  const grid = $("#grid"); if (!grid) return;
  const gTop = grid.offsetTop, viewTop = sc.scrollTop + (sc.querySelector(".colhead")?.offsetHeight || 0), viewBot = sc.scrollTop + sc.clientHeight;
  let above = 0, below = 0;
  grid.querySelectorAll(".tile").forEach((t) => {
    const y = gTop + t.offsetTop;
    if (y + t.offsetHeight / 2 < viewTop) above++; else if (y + t.offsetHeight / 2 > viewBot) below++;
  });
  const canUp = sc.scrollTop > 0, canDown = sc.scrollTop + sc.clientHeight < sc.scrollHeight - 1;
  const zones = { top: [canUp, above, "▲", "above", vy < 0], bottom: [canDown, below, "▼", "below", vy > 0] };
  for (const [side, [can, n, arrow, word, hot]] of Object.entries(zones)) {
    const z = document.querySelector(`.edgezone.${side}`); if (!z) continue;
    z.classList.toggle("on", can); z.classList.toggle("hot", hot);
    const top = side === "top" ? r.top + (sc.querySelector(".colhead")?.offsetHeight || 0) : r.bottom - 30;
    Object.assign(z.style, { left: r.left + "px", width: r.width + "px", top: top + "px" });
    const text = `${arrow} ${n ? `${n} move${n === 1 ? "" : "s"} ${word}` : `more ${word}`} · hold here to scroll`;
    if (z.textContent !== text) z.textContent = text;
  }
}
// The faded arrow a link drag is drawing: from the handle to the pointer, or onto the hovered move.
function drawGhost() {
  const grid = $("#grid"), st = tileEl(DRAG.src); if (!grid || !st || DRAG.x < 0) return;
  let g = $("#ghostLink");
  if (!g) {
    grid.insertAdjacentHTML("beforeend", `<svg id="ghostLink" class="ghostlink" width="${grid.offsetWidth}" height="${grid.offsetHeight}"><defs><marker id="ar-ghost" viewBox="0 0 10 10" refX="8" refY="5" markerWidth="7" markerHeight="7" orient="auto"><path d="M0 0 10 5 0 10z"/></marker></defs><path/></svg>`);
    g = $("#ghostLink");
  }
  const pre = DRAG.mode === "prereq", gr = grid.getBoundingClientRect();
  const sx = st.offsetLeft + st.offsetWidth / 2, sy = pre ? st.offsetTop + st.offsetHeight + 8 : st.offsetTop - 6;
  let ex = DRAG.x - gr.left, ey = DRAG.y - gr.top;
  const h = DRAG.hover;
  if (h && dropAllowed(h)) { ex = h.offsetLeft + h.offsetWidth / 2; ey = (h.offsetTop + h.offsetHeight / 2 > sy) ? h.offsetTop - 4 : h.offsetTop + h.offsetHeight + 4; }
  const bend = Math.max(30, Math.abs(ey - sy) / 2) * (ey < sy ? -1 : 1);
  const path = g.lastElementChild;
  path.setAttribute("d", `M${sx} ${sy} C${sx} ${sy + bend} ${ex} ${ey - bend} ${ex} ${ey}`);
  g.classList.toggle("pre", pre);
  g.classList.toggle("snap", !!(h && dropAllowed(h)));
  g.classList.toggle("bad", !!(h && !dropAllowed(h) && h.dataset.key !== DRAG.src));
  const role = ["Assault", "Defense", "Tactics"].find((ro) => st.classList.contains(ro)) || "Assault";
  g.style.setProperty("--ghost", pre ? "var(--prereq)" : `var(--${role.toLowerCase()})`);
  path.setAttribute("marker-end", "url(#ar-ghost)");
}
// After a link is made: both moves pulse and a bright line runs from one to the other.
function playFlash(f) {
  const a = tileEl(f.a), b = tileEl(f.b), grid = $("#grid"); if (!a || !b || !grid) return;
  for (const t of [a, b]) { t.classList.remove("linked"); void t.offsetWidth; t.classList.add("linked", f.mode === "prereq" ? "linked-pre" : "linked-next"); }
  const ax = a.offsetLeft + a.offsetWidth / 2, ay = a.offsetTop + a.offsetHeight / 2, bx = b.offsetLeft + b.offsetWidth / 2, by = b.offsetTop + b.offsetHeight / 2;
  const len = Math.hypot(bx - ax, by - ay) + 1;
  grid.insertAdjacentHTML("beforeend", `<svg class="zap ${f.mode === "prereq" ? "pre" : ""}" width="${grid.offsetWidth}" height="${grid.offsetHeight}"><path d="M${ax} ${ay} L${bx} ${by}" style="stroke-dasharray:${len};stroke-dashoffset:${len}"/></svg>`);
  const z = grid.lastElementChild;
  setTimeout(() => { z.remove(); a.classList.remove("linked", "linked-pre", "linked-next"); b.classList.remove("linked", "linked-pre", "linked-next"); }, 1100);
}

// ------------------------------------------------------------------------------- editing
function applyStage() {
  const st = S.stage, [bid, id] = keyParts(st.key);
  if (st.points !== "" && !st.role) return toast("Pick a role for the role points.", "err");
  edit((m) => {
    const mb = m.branches.find((b) => b.branch === bid); if (!mb) return false;
    const o = mb.nodes[id] = mb.nodes[id] || {};
    o.level = Math.max(1, Math.min(100, st.level | 0));
    if (st.role && st.points !== "") { o.role = st.role; o.points = +st.points; } else { delete o.role; delete o.points; }
    delete o.affinity;   // the older per-move gate (D085-1) now lives in role points
    if (st.prereqs.length) { o.prereqs = [...st.prereqs]; o.match = st.match; } else { delete o.prereqs; delete o.match; }
  });
  S.stage = null;
  toast("Applied to draft.");
}
function setLevel(key, lv) {
  const [bid, id] = keyParts(key);
  edit((m) => { const mb = m.branches.find((b) => b.branch === bid); if (!mb) return false; (mb.nodes[id] ??= {}).level = lv; });
  S.sel = key; S.stage = null;
}
function allowNode(key) {
  const [bid, id] = keyParts(key);
  edit((m) => { const mb = m.branches.find((b) => b.branch === bid); if (!mb) return false; if (!mb.eligible.includes(id)) mb.eligible.push(id); mb.skip = mb.skip.filter((x) => x !== id); });
  toast(`Eligibility override added for ${S.view.card.label}.`);
}
// Split a move (and the moves after it) out of its shared branch into a new branch.
function detachSubtree(m, bid, id, role) {
  const br = editableBranch(bid), ids = subtreeIds(br, id);
  let nb = "br_" + id; while (branchDef(nb)) nb += "_2";
  const nodes = {}; ids.forEach((k) => { nodes[k] = clone(br.nodes[k]); delete br.nodes[k]; });
  nodes[id].parent = null; delete nodes[id].join;
  S.drafts.branches[nb] = { name: mv(nodes[id].move), role: role || br.role, nodes };
  const mb = m.branches.find((b) => b.branch === bid);
  const moved = { branch: nb, root: null, skip: mb.skip.filter((k) => ids.includes(k)), eligible: mb.eligible.filter((k) => ids.includes(k)), nodes: {} };
  ids.forEach((k) => { if (mb.nodes[k]) { moved.nodes[k] = mb.nodes[k]; delete mb.nodes[k]; } });
  mb.skip = mb.skip.filter((k) => !ids.includes(k)); mb.eligible = mb.eligible.filter((k) => !ids.includes(k));
  if (ids.includes(mb.root)) mb.root = null;
  m.branches.push(moved);
  return nb;
}
// A tile dropped on empty grid space: a new level, and a new role if it landed in another column.
function moveTile(key, role, lv) {
  const [bid, id] = keyParts(key), br = branchDef(bid);
  if (!br || br.role === role) return setLevel(key, lv);
  const name = mv(br.nodes[id].move);
  if (!br.nodes[id].parent) {   // the start of the branch: the whole branch changes role
    edit((m) => { editableBranch(bid).role = role; const mb = m.branches.find((b) => b.branch === bid); (mb.nodes[id] ??= {}).level = lv; });
    S.sel = key; S.stage = null;
    return toast(`${br.name} (shared branch) is now ${role}.`);
  }
  let nb = null;
  edit((m) => {
    if (m.branches.length >= S.meta.limits.branches) { toast(`${S.view.card.label} already has ${S.meta.limits.branches} branches.`, "err"); return false; }
    nb = detachSubtree(m, bid, id, role);
    (m.branches.find((b) => b.branch === nb).nodes[id] ??= {}).level = lv;
  });
  if (nb) { S.sel = nb + ":" + id; S.stage = null; toast(`${name} and the moves after it now form a ${role} branch.`); }
}
function subtreeIds(br, id) { const out = [id]; for (let i = 0; i < out.length; i++) for (const [k, n] of Object.entries(br.nodes)) if (n.parent === out[i]) out.push(k); return out; }
async function nodeAction(act) {
  const [bid, id] = keyParts(S.sel), rb = S.view.resolved.find((b) => b.branch === bid);
  const n = rb.nodes.find((x) => x.id === id);
  if (act === "skip") edit((m) => { const mb = m.branches.find((b) => b.branch === bid); mb.skip.push(id); });
  if (act === "unskip") edit((m) => { const mb = m.branches.find((b) => b.branch === bid); mb.skip = mb.skip.filter((x) => x !== id); });
  if (act === "allow") allowNode(S.sel);
  if (act === "disallow") edit((m) => { const mb = m.branches.find((b) => b.branch === bid); mb.eligible = mb.eligible.filter((x) => x !== id); });
  if (act === "root") edit((m) => { m.branches.find((b) => b.branch === bid).root = id; });
  if (act === "unroot") edit((m) => { m.branches.find((b) => b.branch === bid).root = null; });
  if (act === "join" || act === "unjoin") edit((m) => { const x = editableBranch(bid).nodes[id]; if (act === "join") x.join = true; else delete x.join; });
  if (act === "unmap") edit((m) => { m.branches = m.branches.filter((b) => b.branch !== bid); }), S.sel = null;
  if (act === "rename") renameBranch(bid);
  if (act === "detach") {
    const ok = await modal(`<h2>Unlink ${esc(mv(n.move))}?</h2><p>It becomes the start of its own shared branch (with the moves after it). Every Pokémon using <b>${esc(rb.name)}</b> is affected; you will see the list before saving.</p>`, [{ label: "Cancel", value: false }, { label: "Unlink", value: true, cls: "primary" }]);
    if (!ok) return;
    edit((m) => { detachSubtree(m, bid, id); });
    S.sel = null;
  }
  if (act === "delete") {
    const ok = await modal(`<h2>Delete ${esc(mv(n.move))} from ${esc(rb.name)}?</h2><p>The moves after it move up to its parent. This changes the shared branch for every Pokémon using it (you will see the list before saving).</p>`, [{ label: "Cancel", value: false }, { label: "Delete", value: true, cls: "primary" }]);
    if (!ok) return;
    edit((m) => {
      const br = editableBranch(bid), par = br.nodes[id].parent;
      const kids = Object.entries(br.nodes).filter(([, x]) => x.parent === id);
      if (!par && kids.length > 1) { toast("A root with a fork cannot be deleted; delete or unlink its options first.", "err"); return false; }
      kids.forEach(([, x]) => x.parent = par || null);
      delete br.nodes[id];
      if (!Object.keys(br.nodes).length) { S.drafts.branches[bid] = null; m.branches = m.branches.filter((b) => b.branch !== bid); }
      const mb = m.branches.find((b) => b.branch === bid);
      if (mb) { delete mb.nodes[id]; mb.skip = mb.skip.filter((k) => k !== id); mb.eligible = mb.eligible.filter((k) => k !== id); if (mb.root === id) mb.root = null; }
    });
    S.sel = null;
  }
}
function placeMove(move, targetKey, role, lv) {
  const used = S.view.resolved.find((b) => b.nodes.some((n) => n.move === move && n.state === "included"));
  if (used) return toast(`${mv(move)} is already on ${used.name}.`, "err");
  edit((m) => {
    if (targetKey) {   // a child of that tile: a progression (or a fork option)
      const [bid, pid] = keyParts(targetKey), br = editableBranch(bid), id = nid(move);
      if (br.nodes[id]) { toast(`${mv(move)} is already in ${br.name}.`, "err"); return false; }
      const kids = Object.values(br.nodes).filter((x) => x.parent === pid).length;
      if (kids >= S.meta.limits.choices) { toast(`${mv(br.nodes[pid].move)} already forks into ${kids} moves (max ${S.meta.limits.choices}).`, "err"); return false; }
      const plv = S.view.resolved.find((b) => b.branch === bid).nodes.find((x) => x.id === pid).level;
      const own = S.view.card.pool.levelup[move];   // its learn level, else just above its parent
      const level = Math.min(100, Math.max(plv + 1, own ? own.level : 0, lv > plv ? lv : 0));
      br.nodes[id] = { move, parent: pid, level };
      const mb = m.branches.find((b) => b.branch === bid);
      mb.nodes[id] = { level };
      delete m.decisions[move];
      S.sel = bid + ":" + id;
    } else {   // empty space: a new shared branch in that role column
      if (m.branches.length >= S.meta.limits.branches) { toast(`${S.view.card.label} already has ${S.meta.limits.branches} branches.`, "err"); return false; }
      let bid = "br_" + nid(move); while (branchDef(bid)) bid += "_2";
      S.drafts.branches[bid] = { name: mv(move), role, nodes: { [nid(move)]: { move, parent: null, level: lv } } };
      m.branches.push({ branch: bid, root: null, skip: [], eligible: [], nodes: { [nid(move)]: { level: lv } } });
      delete m.decisions[move];
      S.sel = bid + ":" + nid(move);
    }
  });
  S.stage = null;
}
// Why connect() would refuse this link (null when it would succeed). Read-only, so the
// drag feedback can show exactly the drops that will work.
function linkProblem(fromKey, toKey, mode = "progression") {
  const fa = nodeByKey(fromKey), ta = nodeByKey(toKey);
  if (!fa?.n || !ta?.n) return "Unknown move.";
  if (fromKey === toKey) return "A move cannot link to itself.";
  const [fb, fid] = keyParts(fromKey), [tb, tid] = keyParts(toKey);
  if (mode === "prereq") {
    if (fa.n.move === ta.n.move) return "A move cannot require itself.";
    const cur = currentMapping().branches.find((b) => b.branch === tb)?.nodes?.[tid]?.prereqs || ta.n.prereqs || [];
    if (new Set([...cur, fa.n.move]).size > S.meta.limits.prereqs) return `At most ${S.meta.limits.prereqs} prerequisite moves.`;
    return null;
  }
  const fbr = branchDef(fb);
  if (!fbr) return "Unknown branch.";
  if (fb === tb) {
    if (subtreeIds(fbr, tid).includes(fid)) return "That would make a loop.";
    if (Object.values(fbr.nodes).filter((x) => x.parent === fid).length >= S.meta.limits.choices) return `At most ${S.meta.limits.choices} options at a fork.`;
  } else {
    const tbr = branchDef(tb);
    if (!tbr) return "Unknown branch.";
    if (subtreeIds(tbr, tid).some((k) => fbr.nodes[k])) return "A move would appear twice in the branch.";
  }
  return null;
}
function connect(fromKey, toKey, mode = "progression") {
  const [fb, fid] = keyParts(fromKey), [tb, tid] = keyParts(toKey);
  const from = nodeByKey(fromKey).n, to = nodeByKey(toKey).n;
  const undoBefore = S.undo.length;
  if (mode === "prereq") {
    edit((m) => {
      const mb = m.branches.find((b) => b.branch === tb); const o = mb.nodes[tid] ??= {};
      o.prereqs = [...new Set([...(o.prereqs || to.prereqs || []), from.move])];
      if (from.move === to.move) { toast("A move cannot require itself.", "err"); return false; }
      if (o.prereqs.length > S.meta.limits.prereqs) { toast(`At most ${S.meta.limits.prereqs} prerequisite moves.`, "err"); return false; }
      o.match ??= "all"; o.level ??= to.level;
    });
    if (S.undo.length === undoBefore) return;
    S.sel = toKey; S.stage = null; S.flash = { a: fromKey, b: toKey, mode };
    return toast(`${mv(to.move)} now requires ${mv(from.move)}.`);
  }
  edit((m) => {
    const fbr = editableBranch(fb);
    if (fb === tb) {
      if (subtreeIds(fbr, tid).includes(fid)) { toast("That would make a loop.", "err"); return false; }
      const kids = Object.values(fbr.nodes).filter((x) => x.parent === fid).length;
      if (kids >= S.meta.limits.choices) { toast(`At most ${S.meta.limits.choices} options at a fork.`, "err"); return false; }
      fbr.nodes[tid].parent = fid; delete fbr.nodes[tid].join;
    } else {   // move the target (and what follows it) into this branch
      const tbr = editableBranch(tb), ids = subtreeIds(tbr, tid);
      if (ids.some((k) => fbr.nodes[k])) { toast("A move would appear twice in the branch.", "err"); return false; }
      ids.forEach((k) => { fbr.nodes[k] = clone(tbr.nodes[k]); delete tbr.nodes[k]; });
      fbr.nodes[tid].parent = fid; delete fbr.nodes[tid].join;
      const fm = m.branches.find((b) => b.branch === fb), tm = m.branches.find((b) => b.branch === tb);
      if (tm) ids.forEach((k) => { if (tm.nodes[k]) fm.nodes[k] = tm.nodes[k]; if (tm.eligible.includes(k)) fm.eligible.push(k); });
      if (!Object.keys(tbr.nodes).length) { S.drafts.branches[tb] = null; m.branches = m.branches.filter((b) => b.branch !== tb); }
    }
  });
  if (S.undo.length === undoBefore) return;
  S.sel = fb + ":" + tid; S.stage = null; S.flash = { a: fromKey, b: fb + ":" + tid, mode };
  toast(`${mv(to.move)} now follows ${mv(from.move)}.`);
}
// The × that appears on a hovered move where a link arrives: one click removes that link (⌘Z undoes it).
function unlinkParent(key) {
  const [bid, id] = keyParts(key), rb = S.view.resolved.find((b) => b.branch === bid);
  const n = nodeByKey(key)?.n, par = n && nodeIn(rb, n.parent);
  if (!n || !par) return;
  const undoBefore = S.undo.length;
  edit((m) => { detachSubtree(m, bid, id); });
  if (S.undo.length === undoBefore) return;
  S.sel = null; S.stage = null;
  toast(`${mv(n.move)} no longer follows ${mv(par.move)}. ⌘Z to undo.`);
}
function removePrereq(key, move) {
  const [bid, id] = keyParts(key), n = nodeByKey(key)?.n;
  if (!n) return;
  const undoBefore = S.undo.length;
  edit((m) => {
    const mb = m.branches.find((b) => b.branch === bid); if (!mb) return false;
    const o = mb.nodes[id] ??= {};
    const left = (o.prereqs || n.prereqs || []).filter((x) => x !== move);
    if (left.length) o.prereqs = left; else { delete o.prereqs; delete o.match; }
  });
  if (S.undo.length === undoBefore) return;
  S.stage = null;
  toast(`${mv(n.move)} no longer requires ${mv(move)}. ⌘Z to undo.`);
}
async function excludeMove(move) {
  const reason = await modal(`<h2>Exclude ${esc(mv(move))}</h2><p class="muted">It stays out of ${esc(S.view.card.label)}'s tree on purpose. Say why (shown to reviewers).</p><input class="txt" id="exReason" placeholder="e.g. redundant with Thunderbolt">`,
    [{ label: "Cancel", value: null }, { label: "Exclude", cls: "primary", value: () => $("#exReason").value.trim() || (toast("A reason is required.", "err"), false) }]);
  if (reason) edit((m) => { m.decisions[move] = { kind: "exclude", reason }; });
}
async function renameBranch(bid) {
  const br = branchDef(bid);
  const users = Object.entries(S.data.species).filter(([, s]) => s.branches.some((b) => b.branch === bid)).map(([sp]) => sp);
  const res = await modal(`<h2>Shared branch ${esc(br.name)}</h2><p class="muted">Used by ${users.length} saved Pokémon. Id <code>${esc(bid)}</code> (stable).</p>
    <div class="grid2"><label>Name<input class="txt" id="bnName" value="${esc(br.name)}"></label><label>Role<select class="sel" id="bnRole">${ROLES.map((r) => `<option ${br.role === r ? "selected" : ""}>${r}</option>`).join("")}</select></label></div>`,
    [{ label: "Cancel", value: null }, { label: "Apply to draft", cls: "primary", value: () => ({ name: $("#bnName").value.trim() || br.name, role: $("#bnRole").value }) }]);
  if (res) edit(() => { const b = editableBranch(bid); b.name = res.name; b.role = res.role; });
}
async function abilityDialog(index) {
  const m = currentMapping(), a = index !== undefined ? m.abilities[index] : { ability: S.view.card.abilities[1] || S.view.card.abilities[0], level: 25, role: "Assault" };
  const opts = [...new Set([...S.view.card.abilities, a.ability])];
  const res = await modal(`<h2>${index !== undefined ? "Ability node" : "New ability node"}</h2><p class="muted">Unlocked by level and that role's affinity tier. It replaces the Pokémon's ability only if it grows from it (D116).</p>
    <div class="grid2"><label>Ability<select class="sel" id="abA">${opts.map((x) => `<option value="${x}" ${x === a.ability ? "selected" : ""}>${esc((S.meta.abilities[x] || {}).name || x)}</option>`).join("")}</select></label>
    <label>Level<input class="num" type="number" id="abL" min="1" max="100" value="${a.level}"></label>
    <label>Role<select class="sel" id="abR">${ROLES.map((r) => `<option ${a.role === r ? "selected" : ""}>${r}</option>`).join("")}</select></label>
    <label>Grows from<select class="sel" id="abF"><option value="">${esc((S.meta.abilities[S.view.card.abilities[0]] || {}).name || "first ability")} (no line)</option>${[...new Set([...S.view.card.abilities, ...m.abilities.filter((b) => b !== a).map((b) => b.ability)])].map((x) => `<option value="${x}" ${x === a.from ? "selected" : ""}>${esc((S.meta.abilities[x] || {}).name || x)}</option>`).join("")}</select></label></div>`,
    [...(index !== undefined ? [{ label: "Remove", cls: "danger", value: "remove" }] : []), { label: "Cancel", value: null }, { label: "Apply to draft", cls: "primary", value: () => Object.assign({ ability: $("#abA").value, level: +$("#abL").value, role: $("#abR").value }, $("#abF").value ? { from: $("#abF").value } : {}) }]);
  if (!res) return;
  edit((mm) => { if (res === "remove") mm.abilities.splice(index, 1); else if (index !== undefined) mm.abilities[index] = res; else mm.abilities.push(res); });
}

// ---------------------------------------------------------------------- draft lifecycle
async function discard() {
  const ok = await modal(`<h2>Discard the draft?</h2><p>${esc(S.view.card.label)} goes back to its ${S.view.saved ? "saved mapping" : "unreviewed projection"}. Shared-branch drafts that no other draft uses are discarded too.</p>`,
    [{ label: "Keep editing", value: false }, { label: "Discard", cls: "primary", value: true }]);
  if (!ok) return;
  S.undo.push(snapshot()); S.redo = [];
  const used = new Set(S.drafts.species[S.sp].branches.map((b) => b.branch));
  delete S.drafts.species[S.sp];
  const stillUsed = new Set(Object.values(S.drafts.species).flatMap((m) => m.branches.map((b) => b.branch)));
  for (const bid of Object.keys(S.drafts.branches)) if ((used.has(bid) || S.drafts.branches[bid] === null) && !stillUsed.has(bid)) delete S.drafts.branches[bid];
  persist(); S.sel = null; refreshPreview(); toast("Draft discarded.");
}
// F062 (D114): this Pokémon starts from another form's tree (same branches, so later edits reach both).
// Moves whose level differs from this Pokémon's own learnset are listed, ticked to take its own level.
async function copyTreeFrom(src) {
  let p;
  try { p = await api("/api/copy-preview", { species: S.sp, from: src, changes: allChanges() }); }
  catch (e) { return toast(e.message, "err"); }
  const rows = p.levels.map((l, i) => `<label class="copyrow"><input type="checkbox" data-lv="${i}" checked> <b>${esc(l.name)}</b>: ${esc(p.from)} Lv ${l.copied} → ${esc(p.to)} learns it at <b>Lv ${l.own}</b></label>`).join("");
  const html = `<h2>Copy ${esc(p.from)}'s tree to ${esc(p.to)}?</h2>
    <p>${esc(p.to)}'s tree is replaced by ${esc(p.from)}'s branches (⌘Z undoes it). The branches are shared, so later changes to them reach both.</p>
    ${p.levels.length ? `<h3>Levels that differ (${p.levels.length})</h3><p class="muted small">Ticked: use ${esc(p.to)}'s own level. Unticked: keep ${esc(p.from)}'s.</p><div class="copylist">${rows}</div>
      <p><button class="btn sm" id="copyAll">Tick all</button> <button class="btn sm" id="copyNone">Untick all</button></p>` : `<p class="muted">Every level matches ${esc(p.to)}'s learnset.</p>`}
    ${p.unlearnable.length ? `<p><b>${esc(p.to)} can't learn:</b> ${esc(p.unlearnable.join(", "))} (shown greyed).</p>` : ""}
    ${p.extra.length ? `<p><b>${esc(p.to)} also learns:</b> ${esc(p.extra.join(", "))} (left in the move pool to place).</p>` : ""}`;
  const pick = () => [...document.querySelectorAll("#modalCard [data-lv]")].filter((c) => c.checked).map((c) => p.levels[+c.dataset.lv]);
  setTimeout(() => {
    const set = (v) => document.querySelectorAll("#modalCard [data-lv]").forEach((c) => c.checked = v);
    if ($("#copyAll")) $("#copyAll").onclick = () => set(true);
    if ($("#copyNone")) $("#copyNone").onclick = () => set(false);
  });
  const chosen = await modal(html, [{ label: "Cancel", value: null }, { label: "Copy", cls: "primary", value: pick }]);
  if (!chosen) return;
  const mapping = clone(p.mapping);
  for (const l of chosen) {
    const mb = mapping.branches.find((b) => b.branch === l.branch);
    if (mb && mb.nodes[l.node]) delete mb.nodes[l.node].level;   // its own learnset level
  }
  for (const mb of mapping.branches) for (const [k, o] of Object.entries(mb.nodes)) if (!Object.keys(o).length) delete mb.nodes[k];
  edit((m) => { m.branches = mapping.branches; m.decisions = mapping.decisions; if (!("abilities" in m)) m.abilities = mapping.abilities; delete m.keep_order; });   // its abilities are left alone
  S.sel = null; S.stage = null;
  toast(`Copied ${p.from}'s tree${chosen.length ? `; ${chosen.length} level${chosen.length > 1 ? "s" : ""} set to ${p.to}'s own` : ""}. ⌘Z to undo.`);
}
async function resetSpecies() {
  const p = await api("/api/reset-preview", { species: S.sp });
  const ok = await modal(`<h2>Reset ${esc(S.view.card.label)}?</h2><p>${esc(p.summary)}</p>${p.saved ? `<p class="muted small">Coverage now: ${p.coverage.decided}/${p.coverage.scope} decided. After the reset it is unreviewed: its projection is shown until you save again.</p>` : ""}`,
    [{ label: "Cancel", value: false }, { label: "Reset to unreviewed", cls: "primary", value: true }]);
  if (!ok) return;
  try {
    const r = await api("/api/save", { token: S.token, changes: { species: { [S.sp]: null } } });
    S.token = r.token; delete S.drafts.species[S.sp]; persist();
    await loadState(); S.sel = null; refreshPreview(); toast("Reset: unreviewed draft.", "ok");
  } catch (e) { saveError(e); }
}
async function saveMapping() {
  if (!hasUnsaved(S.sp)) return toast("Nothing to save: no changes.");
  if (!hasDraft(S.sp)) { S.drafts.species[S.sp] = clone(S.view.mapping); }   // save the projection as reviewed
  const changes = changesFor(S.sp);
  const errs = S.view.issues.filter((i) => i.level === "error");
  if (errs.length) { S.issuesOpen = true; paintStatus(); return toast(`Fix ${errs.length} conflict(s) before saving.`, "err"); }
  if (Object.keys(changes.branches).length) {
    const imp = await api("/api/impact", { changes });
    const others = imp.rows.filter((r) => r.id !== S.sp);
    const ok = await modal(`<h2>Shared branch changes</h2><p>These Pokémon and forms use the changed shared branches. Their trees are checked and saved with this change.</p>
      <table class="mtable"><tr><th>Branch</th><th>Pokémon</th><th>Tree changes</th><th>Forms that follow</th></tr>${imp.rows.map((r) => `<tr><td>${esc((branchDef(r.branch) || S.data.branches[r.branch] || {}).name || r.branch)}</td><td>${esc(r.label)}${r.id === S.sp ? " (this one)" : ""}</td><td>${r.changed ? "<b>yes</b>" : "no"}</td><td class="small">${esc(r.followers.join(", "))}</td></tr>`).join("")}</table>
      ${others.length ? "" : `<p class="muted">No other saved Pokémon uses them.</p>`}`,
      [{ label: "Cancel", value: false }, { label: "Save", cls: "primary", value: true }]);
    if (!ok) return;
  }
  try {
    const r = await api("/api/save", { token: S.token, changes });
    S.token = r.token;
    delete S.drafts.species[S.sp];
    for (const bid of Object.keys(changes.branches)) delete S.drafts.branches[bid];
    persist(); await loadState(); refreshPreview();
    const blocked = r.report.blocked.filter((b) => b.family === S.view.card.family);
    const carried = r.report.carried || [], byBranch = {};
    carried.forEach((c) => (byBranch[c.branch] ??= []).push(c.label));
    const carriedText = carried.length ? ` Evolutions keep their pre-evolution's branches, so ${Object.entries(byBranch).map(([b, who]) => `${b} was added to ${who.join(" and ")}`).join("; ")}.` : "";
    toast((blocked.length ? `Saved. The game keeps this family's previous trees until every member is saved (${blocked[0].reason}).` : "Saved and compiled into data/ascension/talent_trees.json.") + carriedText, "ok");
  } catch (e) { saveError(e); }
}
function saveError(e) {
  if (e.status === 409) return modal(`<h2>Files changed on disk</h2><p>${esc(e.message)}</p>`, [{ label: "Later", value: null }, { label: "Reload data", cls: "primary", value: "r" }]).then((v) => v && loadState().then(refreshPreview));
  const list = (e.body && e.body.issues || []).map((i) => `<div class="issue error"><span>${esc(i.text)}</span></div>`).join("");
  modal(`<h2>Not saved</h2><p>${esc(e.message)}</p>${list}${e.body && e.body.check ? `<pre class="log">${esc(e.body.check)}</pre>` : ""}`);
}
async function autoPopulate() {
  const p = await api("/api/autopopulate", { species: S.sp, changes: allChanges() });
  const ok = await modal(`<h2>Auto-populate ${esc(S.view.card.label)}</h2><p>${esc(p.summary)} Nothing is saved: it becomes a draft you can review, undo or discard. Saved decisions are kept.</p>
    <div class="sec">Suggestions</div>${p.explanations.map((x) => `<div class="small" style="padding:3px 0">• ${esc(x.text)}</div>`).join("") || `<div class="hint">No new suggestions.</div>`}
    ${p.review.length ? `<div class="sec">Left for review</div>${p.review.map((r) => `<div class="issue warning"><b>${esc(mv(r.move))}</b><span>${esc(r.why)}</span></div>`).join("")}` : ""}`,
    [{ label: "Cancel", value: false }, { label: "Apply as draft", cls: "primary", value: true }]);
  if (!ok) return;
  edit((m) => {
    Object.assign(S.drafts.branches, p.changes.branches);
    const prop = p.changes.species[S.sp];
    m.branches = prop.branches; m.decisions = prop.decisions; m.abilities = prop.abilities;
  });
  toast("Auto-populate draft applied. Review the tree and the conflicts list.");
}

// -------------------------------------------------------------------------------- playtest
async function playtestDialog() {
  const v = S.view, tree = v.compiled || { branches: [] };
  const errs = v.issues.filter((i) => i.level === "error").length;
  const cfg = S.meta.config || {};
  // The Lab record holds branches 1-8 (F049): later branches start on their first fork option.
  const forks = tree.branches.slice(0, 8).map((b, i) => ({ i, b, opts: (b.nodes.find((n) => n.moves.length > 1 && !n.follows) || {}).moves }));
  setTimeout(() => { const lv = $("#ptLv"); if (lv) lv.oninput = () => ROLES.forEach((r) => { $("#ptAff" + r).value = affForLevel(+lv.value); }); }, 0);
  const res = await modal(`<h2>Playtest ${esc(v.card.label)} in mGBA</h2>
    <p class="muted small">Builds a separate ROM under build/talent-playtest/ and boots straight into a Battle Lab scenario with this Pokémon. Your saves, the normal build and the repo files are not touched.</p>
    <div class="grid2">
      <label>Tree<select class="sel" id="ptSrc"><option value="saved" ${v.saved ? "" : "disabled"}>Saved mapping</option><option value="draft" ${hasDraft(S.sp) && !errs ? "selected" : ""} ${errs ? "disabled" : ""}>Current draft${errs ? " (has conflicts)" : ""}</option></select></label>
      <label>Level<input class="num" type="number" id="ptLv" min="1" max="100" value="50"></label>
      <label>Ability slot<select class="sel" id="ptAb">${v.card.abilities.map((a, i) => `<option value="${i === 2 ? "hidden" : i + 1}">${esc((S.meta.abilities[a] || {}).name || a)}</option>`).join("")}</select></label>
      <label>Held item<input class="txt" id="ptItem" placeholder="e.g. LIGHT_BALL"></label>
      ${ROLES.map((r) => `<label>${r} affinity<input class="num" type="number" id="ptAff${r}" min="0" max="255" value="${affForLevel(50)}"></label>`).join("")}
      <label>Move mastery (pips per branch)<input class="num" type="number" id="ptMas" min="0" max="7" value="7"></label>
      <label>Opponent<input class="txt" id="ptOpp" value="CHANSEY"></label>
      <label>Opponent level<input class="num" type="number" id="ptOppLv" min="1" max="100" value="50"></label>
      <label>mGBA (blank = find it)<input class="txt" id="ptMgba" value="${esc(cfg.mgba || "")}" placeholder="/Applications/mGBA.app"></label>
    </div>
    ${forks.some((f) => f.opts) ? `<div class="sec">Branch progress: fork choices</div><div class="grid2">${forks.filter((f) => f.opts).map((f) => `<label>${esc(f.b.name)}<select class="sel" data-fork="${f.i}">${f.opts.map((o, k) => `<option value="${k}">${esc(mv(o))}</option>`).join("")}</select></label>`).join("")}</div>` : ""}
    <p class="hint">Repeatable battle: fixed seed 4242, trainer battle against the opponent. After the battle the Lab comes back: start TREE-1 again for the same battle.</p>`,
    [{ label: "Cancel", value: null }, { label: "Build and launch", cls: "primary", value: () => ({
      species: S.sp, source: $("#ptSrc").value, level: +$("#ptLv").value, ability: isNaN(+$("#ptAb").value) ? $("#ptAb").value : +$("#ptAb").value,
      item: $("#ptItem").value.trim(), affinity: Object.fromEntries(ROLES.map((r) => [r, +$("#ptAff" + r).value])), mastery: +$("#ptMas").value,
      opponent: $("#ptOpp").value.trim() || "CHANSEY", opponent_level: +$("#ptOppLv").value, mgba: $("#ptMgba").value.trim(),
      choices: tree.branches.map((b, i) => { const s = document.querySelector(`[data-fork="${i}"]`); return s ? +s.value : 0; }),
    }) }]);
  if (!res) return;
  await api("/api/config", { mgba: res.mgba }); S.meta.config = { mgba: res.mgba };
  if (res.source === "draft") res.changes = allChanges();
  const { id } = await api("/api/playtest", res);
  runPlaytest(id);
}
async function runPlaytest(id) {
  modal(`<h2>Playtest</h2><div id="ptStep" style="font-weight:700">Starting…</div><pre class="log" id="ptLog"></pre><div id="ptOut"></div>`);
  for (;;) {
    await new Promise((r) => setTimeout(r, 900));
    const j = await api("/api/playtest/" + id);
    if (!$("#ptLog")) return;
    $("#ptStep").textContent = j.step; $("#ptLog").textContent = j.log.slice(-60).join("\n"); $("#ptLog").scrollTop = 1e9;
    if (j.state !== "running") {
      $("#ptOut").innerHTML = j.state === "done" ? `<p class="issue" style="background:#e4f6ea;color:#11733a">✓ ${esc(j.step)}. ROM: <code>${esc(j.rom)}</code></p>`
        : `<div class="issue error"><span>${esc(j.error)}${j.rom ? `<br>ROM: <code>${esc(j.rom)}</code>` : ""}</span></div>`;
      return;
    }
  }
}

// -------------------------------------------------------------------------------- branches
function renderBranches() {
  S.sp = null;
  const all = { ...S.data.branches };
  for (const [k, b] of Object.entries(S.drafts.branches)) if (b) all[k] = b; else delete all[k];
  const users = (bid) => Object.entries(S.data.species).filter(([, s]) => s.branches.some((b) => b.branch === bid)).map(([sp]) => sp);
  const pathText = (b) => {
    const kids = {}; Object.entries(b.nodes).forEach(([k, n]) => (kids[n.parent || ""] ??= []).push(k));
    const walk = (k) => esc(mv(b.nodes[k].move)) + (kids[k] ? (kids[k].length > 1 ? " → (" + kids[k].map(walk).join(" | ") + ")" : " → " + walk(kids[k][0])) : "");
    return (kids[""] || []).map(walk).join(" ; ");
  };
  $("#app").innerHTML = `<div class="row"><h1 class="grow">Move branches</h1><span class="sample">${Object.keys(all).length} shared branches</span></div>
    <p class="muted">Define a progression once and map all or part of it onto any Pokémon. Edit a branch from a Pokémon that uses it; renames and roles apply everywhere.</p>
    <div class="card list"><table class="mons btable"><thead><tr><th>Branch</th><th>Role</th><th>Progression</th><th>Used by</th></tr></thead><tbody>
    ${Object.entries(all).sort((a, b) => a[1].name.localeCompare(b[1].name)).map(([bid, b]) => `<tr><td><b>${esc(b.name)}</b><div class="muted small"><code>${esc(bid)}</code>${bid in S.drafts.branches ? ` <span class="pill draft">Draft</span>` : ""}</div></td>
      <td><span class="pill" style="background:var(--${b.role.toLowerCase()}-bg);color:var(--${b.role.toLowerCase()})">${b.role}</span></td><td class="small">${pathText(b)}</td>
      <td>${users(bid).map((sp) => `<a class="chip" style="margin:2px" href="#/p/${sp}"><span class="icon" style="${iconStyle(sp)};width:28px;height:28px;background-size:28px 56px"></span>${esc(S.dash.rows.find((r) => r.id === sp)?.label || sp)}</a>`).join("") || `<span class="muted small">unused</span>`}</td></tr>`).join("") || `<tr><td colspan="4" class="muted" style="padding:30px;text-align:center">No shared branches yet. Open a Pokémon and drag a move onto the tree.</td></tr>`}
    </tbody></table></div>`;
}

boot().catch((e) => { $("#app").innerHTML = `<div class="loading">Could not start: ${esc(e.message)}</div>`; });
