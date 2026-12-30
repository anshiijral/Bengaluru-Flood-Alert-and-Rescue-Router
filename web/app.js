/* This file only displays things. Every decision is made by the C program. */

const el = (id) => document.getElementById(id);
const PAGES = ["map", "water", "rescue", "inside", "about"];
const MAP_PAGES = ["map", "water", "rescue"];
let state = null;
let foundId = null;

/* ---------- small helpers ---------- */

function add(parent, tag, className, text) {
  const node = document.createElement(tag);
  if (className) { node.className = className; }
  if (text !== undefined) { node.textContent = text; }
  parent.appendChild(node);
  return node;
}
function addSvg(parent, tag, attributes, text) {
  const node = document.createElementNS("http://www.w3.org/2000/svg", tag);
  for (const key in attributes) { node.setAttribute(key, attributes[key]); }
  if (text !== undefined) { node.textContent = text; }
  parent.appendChild(node);
  return node;
}
function clear(id) { el(id).replaceChildren(); return el(id); }
function areaName(i) { return state.areas[i].name; }
function people(n) { if (n === 1) { return "1 person"; } return n + " people"; }
function isWet(area) { return state.sensors.some((s) => s.area === area && s.level >= state.danger); }

/* ---------- talking to the C program ---------- */

/* Actions go one at a time, so replies can't arrive in the wrong order */
let line = Promise.resolve();
function ask(action, values) {
  const address = "/api/" + action + "?" + new URLSearchParams(values || {});
  line = line.then(async () => {
    try {
      const reply = await fetch(address);
      const first = state === null;
      state = await reply.json();
      el("offline").hidden = true;
      if (first) { setup(); }
      draw();
      return state;
    } catch (problem) {
      console.error(problem);
      el("offline").hidden = false;
      return { error: "The C program isn't running." };
    }
  });
  return line;
}

/* ---------- pages and sub-sections: address looks like #rescue/new ---------- */

function showPage() {
  let [page, sub] = location.hash.slice(1).split("/");
  if (!PAGES.includes(page)) { page = "map"; }
  const sections = [...document.querySelectorAll(`section[data-page=${page}]`)];
  if (!sections.some((s) => s.dataset.sub === sub)) { sub = sections[0].dataset.sub; }

  document.querySelectorAll("section").forEach((s) => {
    s.hidden = s.dataset.page !== page || s.dataset.sub !== sub;
  });
  document.querySelectorAll("nav a").forEach((a) => {
    if (a.dataset.go === page) { a.setAttribute("aria-current", "page"); }
    else { a.removeAttribute("aria-current"); }
  });
  const onMap = MAP_PAGES.includes(page);
  el("workspace").hidden = !onMap;
  el("sheet").hidden = onMap;

  let holder = el("sheet");
  if (onMap) { holder = el("panel"); }
  const menu = holder.querySelector(".subnav");
  menu.replaceChildren();
  sections.forEach((s) => {
    const link = add(menu, "a", "", s.dataset.title);
    link.href = "#" + page + "/" + s.dataset.sub;
    if (s.dataset.sub === sub) { link.setAttribute("aria-current", "page"); }
  });
  holder.scrollTop = 0;
  if (onMap) {
    map.invalidateSize();
    if (state) { drawMap(); }   /* labels need a visible map to line up */
  }
  el("log").scrollTop = el("log").scrollHeight;
}

/* ---------- the map (Leaflet + OpenStreetMap) ---------- */

const map = L.map("leaflet", { zoomSnap: 0.25 }).setView([12.95, 77.66], 12);
const tiles = L.tileLayer("https://tile.openstreetmap.org/{z}/{x}/{y}.png", {
  maxZoom: 19,
  attribution: '&copy; <a href="https://www.openstreetmap.org/copyright">OpenStreetMap</a> contributors'
}).addTo(map);
tiles.on("tileerror", () => { el("tileNote").hidden = false; });
tiles.on("tileload", () => { el("tileNote").hidden = true; });
const lines = L.layerGroup().addTo(map);
const points = L.layerGroup().addTo(map);

function at(i) { return [state.areas[i].lat, state.areas[i].lon]; }

/* Zoom so that all areas are visible. Also runs when the window size changes. */
function fitCity() {
  if (state === null || el("leaflet").clientWidth === 0) { return; }
  map.fitBounds(state.areas.map((a) => [a.lat, a.lon]), { padding: [56, 56], animate: false });
  drawMap();
}
map.on("resize", fitCity);

/* A gently curved line through the sensors, one piece at a time */
function bend(p, q) {
  const result = [];
  const mid = [(p[0] + q[0]) / 2 - (q[1] - p[1]) * 0.14, (p[1] + q[1]) / 2 + (q[0] - p[0]) * 0.14];
  for (let t = 0; t <= 1.001; t += 0.1) {
    result.push([0, 1].map((k) => (1 - t) * (1 - t) * p[k] + 2 * t * (1 - t) * mid[k] + t * t * q[k]));
  }
  return result;
}

function drawMap() {
  lines.clearLayers();
  points.clearLayers();

  for (let i = 0; i + 1 < state.sensors.length; i++) {
    const level = Math.max(state.sensors[i].level, state.sensors[i + 1].level);
    let colour = "#1795ab";
    if (level >= state.danger) { colour = "#d0311e"; }
    else if (level >= state.warning) { colour = "#e09a1c"; }
    L.polyline(bend(at(state.sensors[i].area), at(state.sensors[i + 1].area)),
      { color: colour, weight: 10 + level / 6, opacity: 0.4, interactive: false }).addTo(lines);
  }

  const path = state.route.path;
  const used = new Set();
  for (let i = 0; i + 1 < path.length; i++) { used.add(path[i] + "-" + path[i + 1]); used.add(path[i + 1] + "-" + path[i]); }
  state.roads.forEach((r) => {
    let look = { color: "var(--road)", weight: 3, opacity: 0.9 };
    if (r.blocked) { look = { color: "#d0311e", weight: 5, dashArray: "9 9" }; }
    let text = r.minutes + " min, open";
    if (r.blocked) { text = "Closed by flooding"; }
    L.polyline([at(r.u), at(r.v)], look).addTo(lines)
      .bindTooltip(areaName(r.u) + " to " + areaName(r.v) + ": " + text, { sticky: true });
  });
  state.roads.forEach((r) => {
    if (!r.blocked && used.has(r.u + "-" + r.v)) {
      L.polyline([at(r.u), at(r.v)], { color: "#ffffff", weight: 12, interactive: false }).addTo(lines);
      L.polyline([at(r.u), at(r.v)], { color: "#1763d6", weight: 7, interactive: false }).addTo(lines);
    }
  });

  const labels = el("leaflet").clientWidth > 600;   /* too crowded on a phone */
  state.areas.forEach((a, i) => {
    let fill = "#ffffff", name = "place", side = "bottom", offset = [0, 10];
    if (isWet(i)) { fill = "#d0311e"; name += " wet"; }
    if (i === state.route.to) { name += " dest"; }
    if (a.name === "KR Market" || a.name === "Silk Board") { side = "left"; offset = [-12, 0]; }
    if (a.name === "Shanthinagar" || a.name === "HSR Layout") { side = "right"; offset = [12, 0]; }
    let marker = L.circleMarker(at(i), { radius: 8, color: "#1d2621", weight: 3, fillColor: fill, fillOpacity: 1 });
    if (state.stations.includes(i)) {
      marker = L.marker(at(i), { icon: L.divIcon({ className: "station", iconSize: [22, 22] }), title: "Rescue station: " + a.name });
    }
    marker.addTo(points).bindTooltip(a.name, { permanent: labels || i === state.route.to, direction: side, offset: offset, className: name, interactive: true });
    marker.on("click", () => { ask("route", { from: state.route.from, to: i }); });

    const waiting = state.heap.filter((r) => r.area === i);
    if (waiting.length > 0) {
      const icon = L.divIcon({ className: "", html: '<div class="pin"><b>' + waiting.length + "</b></div>", iconSize: [26, 26], iconAnchor: [13, 42] });
      L.marker(at(i), { icon: icon, title: waiting.length + " waiting at " + a.name }).addTo(points)
        .on("click", () => { location.hash = "rescue/waiting"; });
    }
  });
}

/* ---------- side panel ---------- */

function drawAlert() {
  const wet = state.sensors.filter((s) => s.level >= state.danger).map((s) => areaName(s.area));
  const closed = state.roads.filter((r) => r.blocked).length;
  el("alert").className = "";
  el("alert").textContent = "All roads are open";
  if (wet.length > 0) {
    el("alert").className = "flood";
    let word = " roads closed";
    if (closed === 1) { word = " road closed"; }
    el("alert").textContent = "Flooding at " + wet.join(", ") + ". " + closed + word + ".";
  }
}

function drawRoute() {
  const r = state.route;
  const box = clear("routeBox");
  el("from").value = r.from;
  el("to").value = r.to;
  if (!r.found) {
    add(box, "p", "notice", "No safe road from " + areaName(r.from) + " to " + areaName(r.to) + ". A boat team is needed.");
    add(box, "p", "", "On a dry day this takes " + r.normal + " min.");
    return;
  }
  const time = add(box, "p", "time", r.minutes + " ");
  add(time, "small", "", "min");
  const extra = r.minutes - r.normal;
  if (extra > 0) { add(box, "p", "delay late", extra + " min longer, to avoid flooded roads"); }
  else { add(box, "p", "delay", "Same as a dry day"); }
  const list = add(box, "ol", "steps");
  r.path.forEach((area, i) => {
    const item = add(list, "li", "", areaName(area));
    if (i + 1 < r.path.length) {
      const road = state.roads.find((x) => !x.blocked &&
        ((x.u === area && x.v === r.path[i + 1]) || (x.v === area && x.u === r.path[i + 1])));
      add(item, "span", "", road.minutes + " min");
    }
  });
}

function drawRoads() {
  const rows = clear("roadRows");
  const filter = el("roadFilter").value;
  const shown = state.roads.filter((r) => {
    if (filter === "closed") { return r.blocked; }
    if (filter === "drain") { return r.lo !== -1; }
    return true;
  });
  shown.forEach((r) => {
    const row = add(rows, "tr");
    add(row, "td", "", areaName(r.u) + " to " + areaName(r.v));
    add(row, "td", "num", r.minutes);
    if (r.blocked) { add(row, "td", "bad", "Closed"); } else { add(row, "td", "good", "Open"); }
  });
  el("roadEmpty").textContent = "";
  if (shown.length === 0) { el("roadEmpty").textContent = "No roads are closed right now."; }
}

function cutAreas() { return state.areas.map((a, i) => i).filter((i) => !state.areas[i].reached); }

function drawCutOff() {
  const box = clear("cutBox");
  const cut = cutAreas();
  if (cut.length === 0) { add(box, "p", "notice ok", "Every area can be reached from a rescue station."); }
  else { add(box, "p", "notice", "Cut off from every rescue station: " + cut.map(areaName).join(", ") + ". Send boats."); }
  const list = clear("stationList");
  state.stations.forEach((i) => { add(list, "li", "", areaName(i)); });
}

/* Level control: one drag counts as one undo step */
const busy = {};
const dragging = {};
function moveSlider(i) {
  const slider = el("slider" + i);
  showLevel(i, Number(slider.value));
  if (busy[i]) { busy[i].again = true; return; }
  busy[i] = { again: false };
  const values = { sensor: i, value: slider.value };
  if (!dragging[i]) { values.save = 1; dragging[i] = true; }
  ask("level", values).then(() => {
    const again = busy[i].again;
    delete busy[i];
    if (again) { moveSlider(i); }
  });
}
function showLevel(i, level) {
  const row = el("sensors").children[i];
  row.className = "sensor";
  if (level >= state.danger) { row.classList.add("danger"); }
  else if (level >= state.warning) { row.classList.add("warn"); }
  row.querySelector("output").textContent = level + "%";
  el("slider" + i).value = level;
}
function drawProfile() {
  const svg = clear("profile");
  const x = (i) => 8 + i * 49, y = (level) => 108 - level;
  let top = "";
  state.sensors.forEach((s, i) => { top += "L" + x(i) + " " + y(s.level); });
  addSvg(svg, "path", { d: "M8 108" + top + "L351 108Z", fill: "var(--water)", opacity: 0.35 });
  addSvg(svg, "path", { d: "M" + top.slice(1), fill: "none", stroke: "var(--water)", "stroke-width": 2.5 });
  addSvg(svg, "line", { x1: 8, x2: 351, y1: y(80), y2: y(80), stroke: "var(--bad)", "stroke-dasharray": "5 4" });
  addSvg(svg, "text", { x: 8, y: y(80) - 5 }, "Roads close");
  state.sensors.forEach((s, i) => {
    let colour = "var(--water)";
    if (s.level >= state.danger) { colour = "#c9321f"; }
    addSvg(svg, "circle", { cx: x(i), cy: y(s.level), r: 4, fill: colour });
  });
}

function drawRescue() {
  el("waitingCount").textContent = state.heap.length;
  const box = clear("nextBox");
  const list = clear("queue");
  if (state.heap.length === 0) {
    add(box, "p", "notice ok", "Nobody is waiting for rescue.");
    const link = add(box, "a", "", "Add a request");
    link.href = "#rescue/new";
  } else {
    const r = state.heap[0];
    const next = add(box, "div", "next");
    add(next, "small", "", "Most urgent");
    add(next, "strong", "", r.name + ", " + areaName(r.area));
    add(next, "small", "", "#" + r.id + ", severity " + r.severity + ", " + people(r.people));
    const button = add(next, "button", "main", "Send nearest team");
    button.addEventListener("click", dispatch);
  }
  state.priority.slice(1).forEach((r) => { personRow(list, r, "severity " + r.severity + ", " + people(r.people)); });
  if (state.heap.length < 2) { add(list, "li", "hint", "No one else"); }

  const done = clear("doneList");
  const boats = state.history.filter((r) => r.status === 2).length;
  el("doneSummary").textContent = state.history.length + " sent: " + (state.history.length - boats) + " by road, " + boats + " by boat.";
  state.history.forEach((r) => { personRow(done, r, outcome(r)); });
}
function personRow(list, r, detail) {
  const item = add(list, "li", "", r.name + ", " + areaName(r.area));
  add(item, "small", "", "#" + r.id + ", " + detail);
}
function outcome(r) {
  if (r.status === 0) { return "still waiting"; }
  if (r.status === 2) { return "boat team sent, no safe road"; }
  return "team sent from " + areaName(r.station) + ", " + r.minutes + " min";
}
async function dispatch() {
  const s = await ask("dispatch");
  if (s.error) { el("dispatchText").textContent = s.error; return; }
  let text = "No safe road to " + s.sent.name + ", so a boat team was sent.";
  if (s.sent.station !== -1) {
    text = "Team sent to " + s.sent.name + " from " + areaName(s.sent.station) + " station, " + s.sent.minutes + " min.";
  }
  el("dispatchText").textContent = text;
}

/* ---------- data structure pages ---------- */

function drawNode(svg, x, y, value, label, name, width) {
  const g = addSvg(svg, "g", { class: name });
  addSvg(g, "rect", { x: x - width / 2, y: y - 16, width: width, height: 32, rx: 3 });
  addSvg(g, "text", { x: x, y: y + 7, "font-size": 18, "font-weight": 600, class: "value" }, value);
  addSvg(g, "text", { x: x, y: y + 33, "font-size": 13 }, label);
}
function treeSpot(number, rowHeight) {
  const depth = Math.floor(Math.log2(number));
  const inRow = 2 ** depth;
  return { x: (number - inRow + 0.5) * 860 / inRow, y: 24 + depth * rowHeight, start: (number - inRow) * 8 / inRow, span: 8 / inRow };
}
function drawTree() {
  const svg = clear("treeView");
  for (let n = 2; n < 16; n++) {
    const c = treeSpot(n, 68), p = treeSpot(Math.floor(n / 2), 68);
    addSvg(svg, "line", { class: "edge", x1: p.x, y1: p.y + 38, x2: c.x, y2: c.y - 16 });
  }
  for (let n = 1; n < 16; n++) {
    const s = treeSpot(n, 68), value = state.tree[n - 1];
    let name = "node", label = "sensors " + s.start + "-" + (s.start + s.span - 1);
    if (s.span === 1) { label = areaName(state.sensors[s.start].area); }
    if (value >= state.danger) { name += " bad"; }
    if (state.touched.includes(n)) { name += " seen"; }
    drawNode(svg, s.x, s.y, value, label, name, 58);
  }
}
function drawHeap() {
  const svg = clear("heapView"), array = clear("heapArray");
  const count = Math.min(state.heap.length, 15);
  let height = 80;
  if (count > 0) { height = 70 + Math.floor(Math.log2(count)) * 72; }
  svg.setAttribute("viewBox", "0 0 860 " + height);
  for (let i = 1; i < count; i++) {
    const c = treeSpot(i + 1, 72), p = treeSpot(Math.floor((i - 1) / 2) + 1, 72);
    addSvg(svg, "line", { class: "edge", x1: p.x, y1: p.y + 38, x2: c.x, y2: c.y - 16 });
  }
  for (let i = 0; i < count; i++) {
    const s = treeSpot(i + 1, 72), r = state.heap[i];
    let name = "node";
    if (i === 0) { name += " seen"; }
    drawNode(svg, s.x, s.y, "#" + r.id, "sev " + r.severity + ", " + people(r.people), name, 74);
  }
  if (count === 0) { addSvg(svg, "text", { x: 430, y: 45, "font-size": 17 }, "The heap is empty"); }
  state.heap.forEach((r, i) => {
    const cell = add(array, "div", "", "#" + r.id);
    add(cell, "small", "", i);
  });
}
function chain(box, names) {
  names.forEach((n, i) => { if (i > 0) { add(box, "span", "", "→"); } add(box, "span", "cell", n); });
}
function drawLists() {
  chain(clear("orderView"), state.route.order.map(areaName));
  chain(clear("bfsView"), state.bfs.map(areaName));
  const cut = clear("bfsCut");
  cutAreas().forEach((i) => { add(cut, "span", "cell bad", areaName(i)); });
  if (cutAreas().length === 0) { add(cut, "span", "hint", "None, every area was reached"); }

  const adj = clear("adjView");
  state.adjacency.forEach((edges, i) => {
    const row = add(adj, "div", "adj");
    add(row, "strong", "", areaName(i));
    const list = add(row, "div", "chain");
    edges.forEach((e) => {
      let name = "cell";
      if (state.roads[e.road].blocked) { name += " bad"; }
      add(list, "span", "", "→");
      add(list, "span", name, areaName(e.to) + " " + state.roads[e.road].minutes);
    });
  });

  const hash = clear("hashView");
  state.buckets.forEach((ids, i) => {
    const row = add(hash, "div", "bucket");
    add(row, "b", "", i);
    ids.forEach((id) => {
      let name = "cell";
      if (id === foundId) { name += " hit"; }
      add(row, "span", "", "→");
      add(row, "span", name, id);
    });
    add(row, "span", "hint", "→ NULL");
  });

  const list = clear("listView");
  add(list, "strong", "", "head");
  state.history.forEach((r) => { add(list, "span", "", "→"); add(list, "span", "cell", "#" + r.id + " " + r.name); });
  add(list, "span", "hint", "→ NULL");

  const stack = clear("stackView");
  if (state.undoSize === 0) { add(stack, "p", "hint", "The stack is empty. Change a water level to push one."); }
  state.undo.forEach((levels, i) => {
    let text = levels.join("  ");
    if (i === 0) { text += "   ← top"; }
    add(stack, "div", "", text);
  });
  if (state.undoSize > state.undo.length) { add(stack, "p", "hint", "and " + (state.undoSize - state.undo.length) + " more below"); }
  el("undo").disabled = state.undoSize === 0;
  el("undo2").disabled = state.undoSize === 0;

  const atEnd = el("log").scrollHeight - el("log").scrollTop - el("log").clientHeight < 30;
  el("log").textContent = state.log.join("\n");
  if (atEnd) { el("log").scrollTop = el("log").scrollHeight; }
}

/* ---------- start ---------- */

function draw() {
  state.sensors.forEach((s, i) => { if (!busy[i]) { showLevel(i, s.level); } });
  drawMap(); drawAlert(); drawRoute(); drawRoads(); drawCutOff(); drawProfile();
  drawRescue(); drawTree(); drawHeap(); drawLists();
}

function option(select, text, value) { add(el(select), "option", "", text).value = value; }

function setup() {
  state.areas.forEach((a, i) => { ["from", "to", "area"].forEach((id) => { option(id, a.name, i); }); });
  state.sensors.forEach((s, i) => {
    option("left", areaName(s.area), i);
    option("right", areaName(s.area), i);
    const row = add(el("sensors"), "div", "sensor");
    add(row, "label", "", areaName(s.area)).htmlFor = "slider" + i;
    const slider = add(row, "input");
    slider.type = "range";
    slider.id = "slider" + i;
    add(row, "output");
    slider.addEventListener("input", () => { moveSlider(i); });
    slider.addEventListener("change", () => { dragging[i] = false; });
  });
  el("left").value = 2;
  el("right").value = 5;
  el("area").value = 9;
  fitCity();
}

function setTheme(name) {
  document.documentElement.dataset.theme = name;
  el("theme").value = name;
  try { localStorage.setItem("theme", name); } catch (problem) { /* not saved, still works */ }
}
try { setTheme(localStorage.getItem("theme") || "signboard"); } catch (problem) { setTheme("signboard"); }
if (el("theme").value === "") { setTheme("signboard"); }
el("theme").addEventListener("change", () => { setTheme(el("theme").value); });

function changeTrip() { ask("route", { from: el("from").value, to: el("to").value }); }
el("from").addEventListener("change", changeTrip);
el("to").addEventListener("change", changeTrip);
el("roadFilter").addEventListener("change", drawRoads);
el("undo").addEventListener("click", () => { ask("undo"); });
el("undo2").addEventListener("click", () => { ask("undo"); });
el("reset").addEventListener("click", () => { foundId = null; ask("reset").then(() => { location.hash = "map"; }); });
document.querySelectorAll("[data-rain]").forEach((button) => {
  button.addEventListener("click", async () => {
    const s = await ask("rain", { type: button.dataset.rain });
    el("rainText").textContent = s.error || el("alert").textContent;
  });
});
el("highest").addEventListener("click", async () => {
  const s = await ask("highest", { left: el("left").value, right: el("right").value });
  el("highestText").textContent = s.error || s.highest + "%, found by visiting " + s.visits + " tree nodes";
});
el("add").addEventListener("submit", async (event) => {
  event.preventDefault();
  const name = el("name").value.trim();
  const severity = document.querySelector("[name=severity]:checked").value;
  const s = await ask("add", { name: name, area: el("area").value, people: el("people").value, severity: severity });
  el("addText").textContent = s.error || name + " added.";
  if (!s.error) { el("name").value = ""; }
});
el("find").addEventListener("submit", async (event) => {
  event.preventDefault();
  foundId = Number(el("findId").value);
  const s = await ask("find", { id: foundId });
  const box = clear("findBox");
  if (s.error) { add(box, "p", "notice", s.error + "."); return; }
  const r = s.found;
  const card = add(box, "ul", "plain people");
  personRow(card, r, "severity " + r.severity + ", " + people(r.people) + ", " + outcome(r));
});
el("bench").addEventListener("click", async () => {
  const s = await ask("bench");
  if (s.error) { return; }
  const rows = clear("benchRows");
  s.bench.forEach((b) => {
    const row = add(rows, "tr");
    [b.sensors, b.array, b.query, b.update].forEach((n) => { add(row, "td", "num", n.toLocaleString("en-IN")); });
  });
  el("benchTable").hidden = false;
});

window.addEventListener("hashchange", showPage);
showPage();
ask("state");
