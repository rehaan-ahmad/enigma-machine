import { alphabet, wheels, defaults, encode } from "./machine.mjs";
const $ = (id) => document.getElementById(id);
const store = "enigma.m3.v1";
let state = { machine: defaults(), input: "", output: "", times: [] };
let pairing = false,
  first = "",
  timer;
function toast(message) {
  $("toast").textContent = message;
  clearTimeout(timer);
  timer = setTimeout(() => ($("toast").textContent = ""), 2400);
}
function save() {
  try {
    localStorage.setItem(store, JSON.stringify(state));
    $("saved").textContent = "Saved in this browser";
  } catch {
    $("saved").textContent = "Storage unavailable. Download logs.";
  }
}
try {
  const saved = localStorage.getItem(store);
  if (saved) state = JSON.parse(saved);
} catch {
  $("saved").textContent = "Storage unavailable";
}
function add(parent, tag, text) {
  const el = document.createElement(tag);
  el.textContent = text;
  parent.append(el);
  return el;
}
function button(parent, text, title, click) {
  const el = add(parent, "button", text);
  el.title = title;
  el.setAttribute("aria-label", title);
  el.onclick = click;
  return el;
}
function setPairing(on) {
  pairing = on;
  first = "";
  $("plug").setAttribute("aria-pressed", on);
  render();
}
function press(c) {
  if (pairing) {
    const pairs = state.machine.pairs;
    if (pairs.some((p) => p.includes(c)))
      return toast("Remove the existing pair first.");
    if (pairs.length >= 10) return toast("The plugboard has 10 pairs.");
    if (!first) {
      first = c;
      render();
      return;
    }
    if (c !== first) pairs.push(first + c);
    save();
    setPairing(false);
    return;
  }
  state.input += c;
  state.output += encode(state.machine, c);
  state.times.push(Date.now());
  save();
  render();
}
for (const row of ["QWERTZUIO", "ASDFGHJK", "PYXCVBNML"]) {
  const lamps = add($("lamps"), "div", "");
  const keys = add($("keys"), "div", "");
  lamps.className = keys.className = "row";
  for (const c of row) {
    add(lamps, "span", c).id = "lamp" + c;
    button(keys, c, c, () => press(c)).id = "key" + c;
  }
}
for (let i = 0; i < 3; i++) {
  const el = add($("wheels"), "div", "");
  el.className = "wheel";
  add(el, "b", "").id = "name" + i;
  add(el, "strong", "").id = "pos" + i;
  const step = add(el, "div", "");
  step.className = "step";
  for (const d of [1, -1]) {
    button(
      step,
      d === 1 ? "▲" : "▼",
      (d === 1 ? "Advance" : "Reverse") + " rotor " + (i + 1),
      () => {
        const m = state.machine;
        m.pos[i] = (m.pos[i] + d + 26) % 26;
        save();
        render();
      },
    );
  }
}
function download(id) {
  const lines = state.times.map((time, i) => {
    const date = new Date(time);
    const local = new Date(time - date.getTimezoneOffset() * 60000);
    return (
      "[" +
      local.toISOString().slice(0, 19).replace("T", " ") +
      "] " +
      state[id][i] +
      "\n"
    );
  });
  const link = document.createElement("a");
  link.href = URL.createObjectURL(new Blob(lines, { type: "text/plain" }));
  link.download = id + ".log";
  link.click();
  setTimeout(() => URL.revokeObjectURL(link.href), 1000);
}
for (const id of ["input", "output"]) {
  const record = add($("records"), "section", "");
  record.className = "record";
  const controls = add(record, "div", "");
  controls.className = "controls";
  add(controls, "b", id);
  button(controls, "Copy", "Copy " + id, async () => {
    if (!state[id]) return toast("The log is empty.");
    try {
      await navigator.clipboard.writeText(state[id]);
      toast("Copied " + id);
    } catch {
      toast("Select the letters and copy them manually.");
    }
  });
  button(controls, "↓ .log", "Download " + id, () => download(id));
  const paper = add(record, "div", "");
  paper.id = id;
  paper.className = "paper";
  paper.tabIndex = 0;
  paper.setAttribute("aria-label", id);
  paper.dataset.hint =
    id === "input" ? "Type a message…" : "Output appears here…";
}
function render() {
  const m = state.machine;
  for (let i = 0; i < 3; i++) {
    $("name" + i).textContent = m.order[i];
    $("pos" + i).textContent = alphabet[m.pos[i]];
  }
  document.querySelector(".start").firstChild.data = m.start
    .map((i) => alphabet[i])
    .join("");
  for (const c of alphabet) {
    $("lamp" + c).classList.toggle("lit", state.output.at(-1) === c);
    $("key" + c).classList.toggle(
      "active",
      (pairing ? first : state.input.at(-1)) === c,
    );
  }
  $("pairs").replaceChildren();
  if (pairing)
    add(
      $("pairs"),
      "span",
      first ? first + " + select a key" : "Select two keys",
    );
  else if (!m.pairs.length) $("pairs").textContent = "No pairs connected";
  for (const pair of m.pairs)
    button($("pairs"), pair + " ×", "Remove " + pair, () => {
      m.pairs = m.pairs.filter((p) => p !== pair);
      save();
      setPairing(false);
    });
  for (const id of ["input", "output"]) {
    const el = $(id);
    el.textContent = state[id].match(/.{1,5}/g)?.join(" ") || "";
    el.scrollTop = el.scrollHeight;
  }
  const count = state.input.length;
  $("count").textContent = count + (count === 1 ? " letter" : " letters");
}
$("plug").onclick = () => setPairing(!pairing);
$("clear").onclick = () => $("confirm").showModal();
$("keep").onclick = () => $("confirm").close();
$("erase").onclick = () => {
  state.input = state.output = "";
  state.times = [];
  $("confirm").close();
  save();
  setPairing(false);
};
$("reset").onclick = () => {
  state.machine.pos = [...state.machine.start];
  save();
  setPairing(false);
  toast("Rotors reset");
};
function fields(m) {
  $("fields")
    .querySelectorAll("select")
    .forEach((el) => el.remove());
  for (let i = 0; i < 3; i++) {
    for (const [key, values] of [
      ["order", Object.keys(wheels)],
      ["rings", Array.from({ length: 26 }, (_, j) => j + 1)],
      ["start", [...alphabet]],
    ]) {
      const select = add($("fields"), "select", "");
      select.id = key + i;
      select.setAttribute("aria-label", key + " " + (i + 1));
      for (const v of values) add(select, "option", v);
      select.value = key === "start" ? alphabet[m.start[i]] : m[key][i];
      select.onchange = () => select.setCustomValidity("");
    }
  }
}
$("settings").onclick = () => {
  fields(state.machine);
  $("config").showModal();
};
$("defaults").onclick = () => fields(defaults());
$("cancel").onclick = () => $("config").close();
$("options").onsubmit = (e) => {
  e.preventDefault();
  const order = [0, 1, 2].map((i) => $("order" + i).value);
  if (new Set(order).size !== 3) {
    const select = $(
      "order" + order.findIndex((v, i) => order.indexOf(v) !== i),
    );
    select.setCustomValidity("Select a different rotor.");
    select.reportValidity();
    select.setCustomValidity("");
    return;
  }
  const start = order.map((_, i) => $("start" + i).selectedIndex);
  const rings = order.map((_, i) => Number($("rings" + i).value));
  Object.assign(state.machine, { order, start, rings, pos: [...start] });
  $("config").close();
  save();
  setPairing(false);
};
document.addEventListener("keydown", (e) => {
  if (
    e.ctrlKey ||
    e.metaKey ||
    e.altKey ||
    document.querySelector("dialog[open]")
  )
    return;
  if (e.key === "Escape") setPairing(false);
  if (e.key === "Backspace") {
    e.preventDefault();
    $("reset").click();
  }
  if (/^[a-zA-Z]$/.test(e.key)) press(e.key.toUpperCase());
});
render();
