"use strict";

const byId = (id) => document.getElementById(id);
const elements = Object.fromEntries([
  "connection-label", "program-label", "program-name", "pc", "steps", "status",
  "open-image", "run", "run-icon", "run-label", "step", "reset", "register-format",
  "program-rows", "registers", "memory-address", "memory-jump", "memory-rows",
  "expression", "expression-evaluate", "expression-result", "watch-add", "watch-count",
  "watch-items", "trace-count", "trace-rows", "export", "command-message",
  "load-dialog", "load-form", "instruction-file", "data-file", "load-error",
  "load-submit", "load-cancel",
].map((id) => [id, byId(id)]));

const statuses = {
  idle: "待载入程序", ready: "就绪", running: "运行中", paused: "已暂停",
  watchpoint: "监视点已触发", ended: "程序已结束", error: "执行中断", disconnected: "TEMU 未连接",
};

let snapshot = null;
let connected = false;
let busy = false;
let polling = false;

function hex(value, width = 8) {
  return value.toString(16).padStart(width, "0");
}

function address(value) {
  return "0x" + hex(value);
}

function element(tag, text, className) {
  const node = document.createElement(tag);
  if (text !== undefined) {
    node.textContent = text;
  }
  if (className) {
    node.className = className;
  }
  return node;
}

function row(...cells) {
  const node = element("tr");
  node.append(...cells);
  return node;
}

function showMessage(node, text = "") {
  node.textContent = text;
  node.hidden = text === "";
}

async function request(path, body) {
  const options = {cache: "no-store"};
  if (body !== undefined) {
    options.method = "POST";
    options.headers = {"Content-Type": "application/json"};
    options.body = JSON.stringify(body);
  }
  const response = await fetch("/api/" + path, options);
  const result = await response.json();
  if (!response.ok) {
    throw new Error(result.error || "TEMU 请求失败。");
  }
  return result;
}

function updateControls() {
  const loaded = connected && snapshot?.registers !== undefined;
  const running = loaded && snapshot.status === "running";
  const stopped = loaded && snapshot.status !== "ended" && snapshot.status !== "error";
  elements["open-image"].disabled = !connected || busy;
  elements.run.disabled = busy || (!running && !stopped);
  elements.step.disabled = busy || running || !stopped;
  elements.reset.disabled = busy || !loaded;
  elements.export.disabled = busy || running || !loaded || snapshot.traceCount === 0;
  elements["register-format"].disabled = !loaded;
  const inspect = loaded && snapshot.status !== "error";
  for (const id of ["memory-jump", "expression-evaluate", "watch-add"]) {
    elements[id].disabled = busy || !inspect;
  }
  for (const id of ["memory-address", "expression"]) {
    elements[id].readOnly = !inspect;
  }
  for (const control of elements["watch-items"].querySelectorAll("button")) {
    control.disabled = busy || !inspect;
  }
  elements["load-submit"].disabled = busy || !connected;
}

function renderProgram(rows, pc) {
  elements["program-rows"].replaceChildren(...rows.map(([location, word, assembly]) => {
    const mnemonic = assembly.split(/\s+/, 1)[0];
    const instruction = element("td");
    instruction.append(element("span", mnemonic, "opcode"), assembly.slice(mnemonic.length).replace(/\s+/g, " "));
    const current = location === pc;
    const item = row(element("td", current ? "▸" : "", "pc-marker"),
      element("td", hex(location), current ? "" : "muted"),
      element("td", hex(word), "muted"), instruction);
    if (current) {
      item.setAttribute("aria-current", "step");
    }
    return item;
  }));
}

function renderRegisters(values, previous, compare = true) {
  const decimal = elements["register-format"].value === "decimal";
  [...elements.registers.children].forEach((cell, i) => {
    const value = values[i];
    cell.querySelector("dd").textContent = value === undefined ? "—" : decimal ? String(value) : hex(value);
    cell.classList.toggle("nonzero", value !== undefined && value !== 0);
    if (compare) {
      cell.classList.toggle("changed", previous !== undefined && previous[i] !== value);
    }
  });
}

function renderMemory(rows, previous) {
  const old = new Map(previous);
  elements["memory-rows"].replaceChildren(...rows.map(([location, value]) => {
    const bytes = [0, 8, 16, 24].map((shift) => hex((value >>> shift) & 0xff, 2)).join(" ");
    const item = row(element("td", address(location), "muted"), element("td", hex(value)), element("td", bytes, "byte"));
    item.classList.toggle("changed", old.has(location) && old.get(location) !== value);
    return item;
  }));
}

function renderWatchpoints(points) {
  elements["watch-count"].textContent = points.length + " 个";
  elements["watch-items"].replaceChildren(...points.map((point) => {
    const item = element("li", undefined, "watch-row");
    item.dataset.triggered = String(point.triggered);
    const remove = element("button", "×");
    remove.type = "button";
    remove.setAttribute("aria-label", "删除监视点 " + point.id);
    remove.addEventListener("click", () => perform("watchpoints/delete", {id: point.id}));
    item.append(element("span", "#" + point.id, "muted"), element("code", point.expression),
      element("span", point.value === null ? "不可用" : address(point.value)), remove);
    return item;
  }));
}

function renderTrace(rows, count) {
  elements["trace-count"].textContent = count + " 条写回记录";
  elements["trace-rows"].replaceChildren(...rows.map(([pc, index, value]) =>
    row(element("td", hex(pc)), element("td", hex(index, 2)), element("td", hex(value)))));
}

function render(next) {
  if (snapshot !== null && next.revision <= snapshot.revision) {
    return;
  }
  const previous = snapshot;
  snapshot = next;
  const loaded = next.registers !== undefined;
  elements["program-label"].textContent = "程序";
  elements["program-name"].textContent = next.name || "未载入";
  elements.pc.textContent = loaded ? address(next.pc) : "—";
  elements.steps.textContent = (next.steps || 0) + " 条";
  elements.status.textContent = statuses[next.status];
  elements.status.dataset.state = next.status;
  elements["run-icon"].textContent = next.status === "running" ? "Ⅱ" : "▶";
  elements["run-label"].textContent = next.status === "running" ? "暂停" : "继续运行";
  if (next.memoryAddress !== undefined && (previous?.memoryAddress !== next.memoryAddress ||
      document.activeElement !== elements["memory-address"])) {
    elements["memory-address"].value = address(next.memoryAddress);
  }
  if (!loaded || previous?.name !== next.name || next.steps < (previous?.steps || 0)) {
    elements["expression-result"].textContent = "—";
  }
  renderProgram(next.program || [], next.pc);
  renderRegisters(next.registers || [], previous?.name === next.name ? previous?.registers : undefined);
  renderMemory(next.memory || [], previous?.name === next.name ? previous?.memory : undefined);
  renderWatchpoints(next.watchpoints || []);
  renderTrace(next.trace || [], next.traceCount || 0);
  if (next.error) {
    showMessage(elements["command-message"], next.error);
  }
  updateControls();
}

async function perform(path, body = {}, accept = render, message = elements["command-message"]) {
  if (!connected || busy) {
    return false;
  }
  busy = true;
  updateControls();
  showMessage(message);
  try {
    accept(await request(path, body));
    return true;
  } catch (error) {
    showMessage(message, error.message);
    return false;
  } finally {
    busy = false;
    updateControls();
  }
}

async function refresh() {
  if (polling || busy) {
    return;
  }
  polling = true;
  try {
    const result = await request("state");
    if (!connected) {
      connected = true;
      document.body.classList.add("web-connected");
      elements["connection-label"].textContent = "本地连接";
      showMessage(elements["command-message"]);
    }
    render(result);
  } catch {
    if (connected) {
      connected = false;
      snapshot = null;
      elements["connection-label"].textContent = "连接已断开";
      elements.status.textContent = statuses.disconnected;
      elements.status.dataset.state = "disconnected";
      updateControls();
    }
  } finally {
    polling = false;
  }
}

async function encodeImage(file) {
  const bytes = new Uint8Array(await file.arrayBuffer());
  let binary = "";
  for (let i = 0; i < bytes.length; i += 8192) {
    binary += String.fromCharCode(...bytes.subarray(i, i + 8192));
  }
  return btoa(binary);
}

async function submitImages(event) {
  event.preventDefault();
  const instructions = elements["instruction-file"].files[0];
  const data = elements["data-file"].files[0];
  if (!instructions || !data || !instructions.size || instructions.size % 4 ||
      instructions.size > 65536 || data.size > 65536) {
    showMessage(elements["load-error"], "请选择完整的指令映像和数据映像。每个映像的大小最多为 64 KiB。");
    return;
  }

  elements["load-submit"].disabled = true;
  try {
    const loaded = await perform("load", {
      name: instructions.name,
      instructions: await encodeImage(instructions),
      data: await encodeImage(data),
    }, (next) => {
      render(next);
      elements["expression-result"].textContent = "—";
    }, elements["load-error"]);
    if (loaded) {
      elements["load-dialog"].close();
      showMessage(elements["command-message"]);
    }
  } catch (error) {
    showMessage(elements["load-error"], error.message);
  } finally {
    updateControls();
  }
}

elements["open-image"].addEventListener("click", () => {
  elements["load-form"].reset();
  showMessage(elements["load-error"]);
  elements["load-dialog"].showModal();
});
elements["load-cancel"].addEventListener("click", () => elements["load-dialog"].close());
elements["load-form"].addEventListener("submit", submitImages);
elements.run.addEventListener("click", () => perform(snapshot.status === "running" ? "pause" : "run"));
elements.step.addEventListener("click", () => perform("step"));
elements.reset.addEventListener("click", () => perform("reset", {}, (next) => {
  render(next);
  elements["expression-result"].textContent = "—";
}));
elements["register-format"].addEventListener("change", () => renderRegisters(snapshot.registers, undefined, false));
elements["memory-jump"].addEventListener("click", () => perform("memory", {expression: elements["memory-address"].value}));
elements["expression-evaluate"].addEventListener("click", () => perform("expression", {expression: elements.expression.value},
  ({value}) => { elements["expression-result"].textContent = address(value) + " · " + value; }));
elements["watch-add"].addEventListener("click", () => perform("watchpoints", {expression: elements.expression.value}));
elements.export.addEventListener("click", () => {
  const link = element("a");
  link.href = "/api/trace";
  link.download = "golden_trace.txt";
  link.click();
});

document.addEventListener("keydown", (event) => {
  if (elements["load-dialog"].open || event.repeat) {
    return;
  }
  const button = event.key === "F8" ? elements.run : event.key === "F10" ? elements.step
    : event.key === "Enter" && event.target === elements.expression ? elements["expression-evaluate"]
    : event.key === "Enter" && event.target === elements["memory-address"] ? elements["memory-jump"] : null;
  if (button && !button.disabled) {
    event.preventDefault();
    button.click();
  }
});

if (location.protocol === "http:" || location.protocol === "https:") {
  refresh();
  setInterval(refresh, 160);
}
