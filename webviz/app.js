function byId(id) {
  return document.getElementById(id);
}

function getConfig() {
  const params = new URLSearchParams(window.location.search);
  const refreshValue = Number.parseInt(params.get("refresh") || "0", 10);
  return {
    report: params.get("report") || "sample-report.json",
    refreshMs: Number.isFinite(refreshValue) && refreshValue > 0 ? refreshValue : 0,
    live: params.get("live") === "1" || params.get("live") === "true" || refreshValue > 0,
  };
}

const config = getConfig();
const embeddedSampleReport = window.__WEBVIZ_SAMPLE_REPORT__ || null;
let refreshTimer = null;
let currentReport = null;
let demoTourActive = false;
let demoTourIndex = 0;
let demoTourTimer = null;
let demoTourCurrentPanelId = "";
let gameAnimationTimer = null;
let gameAnimationIndex = 0;

const demoTourSteps = [
  { id: "overview-panel", label: "完成概览" },
  { id: "flow-panel", label: "演示链路" },
  { id: "output-panel", label: "运行输出" },
  { id: "live-panel", label: "实时演示" },
  { id: "result-panel", label: "回归结论" },
  { id: "metrics-panel", label: "结果指标" },
  { id: "evidence-panel", label: "证据追溯" },
];

function prefersReducedMotion() {
  return window.matchMedia && window.matchMedia("(prefers-reduced-motion: reduce)").matches;
}

function setAutoDemoButton(active) {
  const button = byId("auto-demo");
  if (!button) {
    return;
  }
  button.textContent = active ? "停止自动演示" : "一键自动演示全部内容";
  button.classList.toggle("is-active", active);
}

function clearDemoHighlight() {
  document.querySelectorAll(".panel.demo-focus").forEach((panel) => {
    panel.classList.remove("demo-focus");
  });
}

function focusDemoPanel(panelId, shouldScroll) {
  clearDemoHighlight();
  const panel = byId(panelId);
  if (!panel) {
    return;
  }
  panel.classList.add("demo-focus");
  if (shouldScroll) {
    panel.scrollIntoView({
      behavior: prefersReducedMotion() ? "auto" : "smooth",
      block: "start",
    });
  }
}

function expandTimelineGroups() {
  document.querySelectorAll(".timeline-group").forEach((group) => {
    if (!group.classList.contains("is-collapsed")) {
      return;
    }
    group.classList.remove("is-collapsed");
    const toggle = group.querySelector(".timeline-group-toggle");
    if (toggle) {
      toggle.textContent = "收起";
    }
  });
}

function syncAutoDemoHighlight() {
  if (!demoTourActive) {
    return;
  }
  const panelId = demoTourCurrentPanelId || demoTourSteps[Math.max(demoTourIndex - 1, 0)]?.id;
  if (!panelId) {
    return;
  }
  focusDemoPanel(panelId, false);
  if (panelId === "live-panel") {
    expandTimelineGroups();
  }
}

function stopAutoDemo(silent) {
  if (demoTourTimer) {
    window.clearTimeout(demoTourTimer);
    demoTourTimer = null;
  }
  demoTourActive = false;
  demoTourIndex = 0;
  demoTourCurrentPanelId = "";
  clearDemoHighlight();
  setAutoDemoButton(false);
  if (!silent) {
    statusText("自动演示已停止。", false);
  }
}

function stopGameAnimation() {
  if (gameAnimationTimer) {
    window.clearInterval(gameAnimationTimer);
    gameAnimationTimer = null;
  }
  gameAnimationIndex = 0;
}

function scheduleAutoDemoStep() {
  if (!demoTourActive) {
    return;
  }

  const step = demoTourSteps[demoTourIndex];
  if (!step) {
    stopAutoDemo(true);
    return;
  }

  demoTourCurrentPanelId = step.id;
  focusDemoPanel(step.id, true);
  if (step.id === "live-panel") {
    expandTimelineGroups();
  }

  statusText(`自动演示中：${step.label} (${demoTourIndex + 1}/${demoTourSteps.length})`, false);
  demoTourIndex += 1;

  if (demoTourIndex >= demoTourSteps.length) {
    demoTourTimer = window.setTimeout(() => {
      if (demoTourActive) {
        stopAutoDemo(false);
      }
    }, 2200);
    return;
  }

  demoTourTimer = window.setTimeout(scheduleAutoDemoStep, 2200);
}

async function ensureCurrentReport() {
  if (currentReport) {
    return true;
  }
  if (config.live) {
    await loadSelectedReport();
  } else {
    await loadSample();
  }
  return Boolean(currentReport);
}

async function startAutoDemo() {
  if (demoTourActive) {
    stopAutoDemo(false);
    return;
  }

  const ready = await ensureCurrentReport();
  if (!ready) {
    statusText("自动演示启动失败：未能加载报告数据。", true);
    return;
  }

  demoTourActive = true;
  demoTourIndex = 0;
  setAutoDemoButton(true);
  clearDemoHighlight();
  scheduleAutoDemoStep();
}

function statusText(text, isError) {
  const el = byId("status");
  el.textContent = text;
  el.style.color = isError ? "#bd3b2a" : "#5f6d73";
}

function badge(state) {
  if (state === "pass") {
    return '<span class="badge badge-pass">PASS</span>';
  }
  if (state === "running") {
    return '<span class="badge badge-running">RUNNING</span>';
  }
  if (state === "fail") {
    return '<span class="badge badge-fail">FAIL</span>';
  }
  return '<span class="badge badge-unknown">UNKNOWN</span>';
}

function gateState(value) {
  if (typeof value === "boolean") {
    return value ? "pass" : "fail";
  }
  if (typeof value === "string") {
    const v = value.trim().toUpperCase();
    if (v === "RUNNING" || v === "IN_PROGRESS" || v === "WORKING") {
      return "running";
    }
    if (v === "PASS" || v === "1" || v === "TRUE") {
      return "pass";
    }
    if (v === "FAIL" || v === "0" || v === "FALSE") {
      return "fail";
    }
    return "unknown";
  }
  if (typeof value === "number") {
    return value !== 0 ? "pass" : "fail";
  }
  return "unknown";
}

function countStates(values) {
  const counts = { pass: 0, fail: 0, unknown: 0 };
  counts.running = 0;
  for (const value of values) {
    const state = gateState(value);
    counts[state] += 1;
  }
  return counts;
}

function renderGates(data) {
  const root = byId("gate-grid");
  root.innerHTML = "";

  const gates = data.gates || {};
  const entries = Object.entries(gates).sort((left, right) => {
    const priority = { fail: 0, unknown: 1, pass: 2 };
    return (priority[gateState(left[1])] ?? 3) - (priority[gateState(right[1])] ?? 3) || left[0].localeCompare(right[0]);
  });
  if (!entries.length) {
    root.innerHTML = "<p>未找到门禁结果。</p>";
    return;
  }

  for (const [name, raw] of entries) {
    const state = gateState(raw);
    const card = document.createElement("div");
    card.className = `gate-card gate-${state}`;
    card.innerHTML = `
      <p class="gate-title">${name}</p>
      ${badge(state)}
    `;
    root.appendChild(card);
  }
}

function renderOverview(data, sourceName) {
  const root = byId("overview-grid");
  const statusStrip = byId("status-strip");
  const progressBar = byId("progress-bar");
  const progressText = byId("progress-text");
  const overviewSummary = byId("overview-summary");
  root.innerHTML = "";

  if (statusStrip) {
    statusStrip.innerHTML = "";
  }

  const timeline = Array.isArray(data.timeline) ? data.timeline : [];
  const summary = data.summary || {};
  const gates = data.gates || {};
  const metrics = data.metrics || {};
  const gateStates = Object.values(gates).map((raw) => gateState(raw));
  const metricStates = Object.values(metrics).map((raw) => gateState(raw));
  const gateCounts = countStates(gateStates);
  const metricCounts = countStates(metricStates);
  const passed = Number.isFinite(summary.gatePass) ? summary.gatePass : gateStates.filter((state) => state === "pass").length;
  const failed = Number.isFinite(summary.gateFail) ? summary.gateFail : gateStates.filter((state) => state === "fail").length;
  const running = Number.isFinite(summary.gateRunning) ? summary.gateRunning : gateStates.filter((state) => state === "running").length;
  const unknown = Number.isFinite(summary.gateUnknown) ? summary.gateUnknown : gateStates.length - passed - failed - running;
  const completion = Number.isFinite(summary.completion)
    ? summary.completion
    : (gateStates.length > 0 ? Math.round((passed / gateStates.length) * 100) : 0);
  const latestEvent = timeline.length > 0 ? timeline[timeline.length - 1] : null;
  const latestLabel = summary.lastStep || latestEvent?.step || "暂无事件";
  const latestStatus = summary.lastStatus || latestEvent?.status || latestEvent?.state || latestEvent?.result || "unknown";
  const latestDetail = summary.lastDetail || latestEvent?.detail || "";
  const eventCount = Number.isFinite(summary.eventCount) ? summary.eventCount : timeline.length;

  if (statusStrip) {
    const chips = [
      ["阶段", data.stage || "UNKNOWN"],
      ["完成度", `${completion}%`],
      ["通过", `${passed}`],
      ["失败", `${failed}`],
      ["进行中", `${running}`],
      ["未定", `${unknown}`],
      ["事件", `${eventCount}`],
    ];

    for (const [label, value] of chips) {
      const chip = document.createElement("div");
      chip.className = "status-chip";
      chip.innerHTML = `
        <span class="status-chip-label">${label}</span>
        <span class="status-chip-value">${value}</span>
      `;
      statusStrip.appendChild(chip);
    }
  }

  if (progressBar) {
    progressBar.style.width = `${completion}%`;
  }
  if (progressText) {
    progressText.textContent = `门禁完成度 ${completion}% · 最近事件 ${latestLabel} · ${latestStatus}${latestDetail ? ` · ${latestDetail}` : ""}`;
  }

  if (overviewSummary) {
    overviewSummary.textContent = `${data.project || "mycpu-la"} · ${data.mode || (config.live ? "live" : "static")} · ${data.stage || "UNKNOWN"} · ${completion}% 完成 · ${passed}/${gateStates.length || 0} 门禁通过 · ${eventCount} 条事件`;
  }

  const resultSummary = byId("result-summary");
  if (resultSummary) {
    const gateTotal = gateStates.length;
    const metricTotal = metricStates.length;
    const gateLine = `${gateCounts.pass}/${gateTotal || 0} 门禁通过`;
    const metricLine = metricTotal > 0 ? ` · ${metricCounts.pass}/${metricTotal} 指标通过` : "";
    const tail = completion >= 100 && gateCounts.fail === 0 ? " · 当前链路可直接用于答辩展示" : "";
    resultSummary.textContent = `验证结论：${gateLine}${metricLine}${tail}`;
  }

  const overviewItems = [
    ["项目", data.project || "mycpu-la"],
    ["模式", data.mode || (config.live ? "live" : "static")],
    ["阶段", data.stage || "UNKNOWN"],
    ["生成时间", data.generatedAt || "unknown"],
    ["数据源", sourceName || config.report],
    ["刷新", config.refreshMs > 0 ? `${config.refreshMs}ms` : "手动"],
    ["时间线", `${timeline.length} 条`],
  ];

  for (const [label, value] of overviewItems) {
    const card = document.createElement("div");
    card.className = "overview-card";
    card.innerHTML = `
      <div class="overview-label">${label}</div>
      <div class="overview-value">${value}</div>
    `;
    root.appendChild(card);
  }
}

function renderDemoFlow(data) {
  const root = byId("flow-strip");
  const summaryEl = byId("flow-summary");
  if (!root) {
    return;
  }

  root.innerHTML = "";
  const timeline = Array.isArray(data.timeline) ? data.timeline : [];
  const stageOrder = [
    { key: "server", label: "1. 启动服务", detail: "静态服务和实时报告入口就绪" },
    { key: "gdb-stub", label: "2. GDB 烟测", detail: "寄存器与内存读写链路验证" },
    { key: "program-output", label: "3. 程序输出", detail: "运行 demo 并保存运行日志" },
    { key: "pipeline-output", label: "4. 流水线轨迹", detail: "生成可比较的流水线预览" },
    { key: "terminal-game", label: "5. 终端游戏", detail: "脚本化交互演示稳定通关" },
    { key: "webviz-export", label: "6. 导出报告", detail: "生成可追溯的可视化 JSON" },
  ];

  const stateByStep = new Map();
  for (const item of timeline) {
    const key = String(item.step || item.name || "").trim();
    const status = gateState(item.status || item.state || item.result);
    const previous = stateByStep.get(key) || "unknown";
    if (status === "fail") {
      stateByStep.set(key, "fail");
    } else if (status === "pass" && previous !== "fail") {
      stateByStep.set(key, "pass");
    } else if (status === "running" && previous === "unknown") {
      stateByStep.set(key, "running");
    } else if (!stateByStep.has(key)) {
      stateByStep.set(key, status);
    }
  }

  const currentStage = String(data.stage || "").trim().toLowerCase();
  const activeStageKey = currentStage === "starting"
    ? "server"
    : currentStage === "gdb-smoke"
      ? "gdb-stub"
      : currentStage === "ready"
        ? "webviz-export"
        : (data.summary && data.summary.lastStep) || "webviz-export";

  const activeIndex = Math.max(stageOrder.findIndex((step) => step.key === activeStageKey), 0);
  const resolvedStates = stageOrder.map((step) => {
    const raw = stateByStep.get(step.key) || "unknown";
    return raw === "unknown" && step.key === activeStageKey ? "running" : raw;
  });
  const doneCount = resolvedStates.filter((state) => state === "pass").length;
  const runningCount = resolvedStates.filter((state) => state === "running").length;
  const pendingCount = stageOrder.length - doneCount - runningCount - resolvedStates.filter((state) => state === "fail").length;

  if (summaryEl) {
    const activeStep = stageOrder[activeIndex] || stageOrder[stageOrder.length - 1];
    summaryEl.textContent = `当前链路：${activeStep.label} · 已完成 ${doneCount}/${stageOrder.length} 步 · 进行中 ${runningCount} 步 · 待执行 ${Math.max(pendingCount, 0)} 步`;
  }

  for (const step of stageOrder) {
    const raw = stateByStep.get(step.key) || "unknown";
    const resolved = raw === "unknown" && step.key === activeStageKey ? "running" : raw;
    const card = document.createElement("div");
    const isActive = step.key === activeStageKey;
    card.className = `flow-card flow-${resolved}${isActive ? " is-active" : ""}`;
    const stateLabel = resolved === "running" ? "RUNNING" : resolved.toUpperCase();
    const activeMark = isActive ? '<span class="flow-active">当前</span>' : '';
    const stageIndex = stageOrder.findIndex((item) => item.key === step.key) + 1;
    card.innerHTML = `
      <div class="flow-top">
        <div class="flow-step">${step.label}</div>
        ${badge(resolved === "running" ? "unknown" : resolved)}
      </div>
      <div class="flow-detail">${step.detail}</div>
      <div class="flow-meta">阶段 ${stageIndex} · ${stateLabel}${activeMark}</div>
    `;
    root.appendChild(card);
  }
}

function renderMetrics(data) {
  const root = byId("metric-grid");
  const summaryEl = byId("metric-summary");
  root.innerHTML = "";
  const metrics = data.metrics || {};
  const preferredOrder = ["run_all", "demo_full", "program_output", "pipeline_output", "delivery_gate", "gdb", "terminal_game", "webviz_export"];
  const entries = Object.entries(metrics).sort((left, right) => {
    const leftIndex = preferredOrder.indexOf(left[0]);
    const rightIndex = preferredOrder.indexOf(right[0]);
    const normalizedLeft = leftIndex === -1 ? preferredOrder.length : leftIndex;
    const normalizedRight = rightIndex === -1 ? preferredOrder.length : rightIndex;
    return normalizedLeft - normalizedRight || left[0].localeCompare(right[0]);
  });
  if (!entries.length) {
    root.innerHTML = "<p>未找到指标数据。</p>";
    if (summaryEl) {
      summaryEl.textContent = "回归指标暂未加载。";
    }
    return;
  }

  const counts = countStates(entries.map(([, value]) => value));
  if (summaryEl) {
    const total = entries.length;
    const tail = counts.fail === 0 && counts.unknown === 0 ? "，可以直接作为结果页结论" : "，建议继续关注未通过项";
    summaryEl.textContent = `回归结论：${counts.pass}/${total} 项指标通过，${counts.fail} 项失败，${counts.unknown} 项未定${tail}`;
  }

  for (const [key, value] of entries) {
    const state = gateState(value);
    const card = document.createElement("div");
    card.className = `metric metric-${state}`;
    card.innerHTML = `
      <div class="name">${key}</div>
      <div class="value">${value}</div>
      <div class="metric-state">${state === "pass" ? "OK" : state === "fail" ? "FAIL" : "UNKNOWN"}</div>
    `;
    root.appendChild(card);
  }
}

function renderEvidence(data) {
  const root = byId("evidence-list");
  const summary = byId("evidence-summary");
  root.innerHTML = "";
  const files = Array.isArray(data.evidenceFiles) ? data.evidenceFiles : [];
  const timeline = Array.isArray(data.timeline) ? data.timeline : [];
  const gates = data.gates || {};
  const metrics = data.metrics || {};

  if (summary) {
    if (files.length) {
      summary.textContent = `已收集 ${files.length} 个独立证据文件，并与 ${timeline.length} 条时间线、${Object.keys(gates).length} 个门禁和 ${Object.keys(metrics).length} 项指标一起构成完整证据链。`;
    } else {
      summary.textContent = `未单独列出证据文件时，当前 live JSON 本身就是证据核心：时间线、门禁、指标和 summary 已完整落盘。`;
    }
  }

  if (!files.length) {
    const fallbackItems = [
      ["live-demo.json", `${timeline.length} 条时间线事件`],
      ["门禁结果", `${Object.keys(gates).length} 项门禁`],
      ["核心指标", `${Object.keys(metrics).length} 项指标`],
    ];
    for (const [name, detail] of fallbackItems) {
      const card = document.createElement("div");
      card.className = "evidence-item evidence-derived";
      card.innerHTML = `
        <div class="evidence-name">${name}</div>
        <div class="evidence-detail">${detail}</div>
      `;
      root.appendChild(card);
    }
    return;
  }

  for (const item of files) {
    const div = document.createElement("div");
    div.className = "evidence-item evidence-file";
    const label = String(item || "").split(/[/\\]/).pop() || String(item || "证据文件");
    div.innerHTML = `
      <div class="evidence-name">${label}</div>
      <div class="evidence-detail">${item}</div>
    `;
    div.title = item;
    root.appendChild(div);
  }
}

function timelineGroupForStep(step) {
  const normalized = String(step || "").trim().toLowerCase();
  if (normalized === "server") {
    return "环境准备";
  }
  if (normalized === "gdb-stub") {
    return "GDB 调试";
  }
  if (normalized === "program-output" || normalized === "pipeline-output") {
    return "运行输出";
  }
  if (normalized === "terminal-game") {
    return "终端演示";
  }
  if (normalized === "webviz-export") {
    return "报告导出";
  }
  return "其他事件";
}

function renderTimelineGroupSummary(items) {
  const states = items.map((item) => gateState(item.status || item.state || item.result));
  if (states.includes("fail")) {
    return "fail";
  }
  if (states.includes("running")) {
    return "running";
  }
  if (states.includes("pass")) {
    return "pass";
  }
  if (states.includes("unknown")) {
    return "unknown";
  }
  return "unknown";
}

function renderTextArtifact(targetId, artifact, emptyText) {
  const el = byId(targetId);
  if (!el) {
    return;
  }

  const text = artifact && typeof artifact.text === "string" ? artifact.text.trim() : "";
  if (text.length > 0) {
    el.textContent = artifact.text;
    el.classList.remove("is-empty");
    return;
  }

  el.textContent = emptyText;
  el.classList.add("is-empty");
}

function extractArtifactLines(artifact) {
  if (!artifact) {
    return [];
  }
  if (Array.isArray(artifact.lines) && artifact.lines.length > 0) {
    return artifact.lines.map((line) => String(line));
  }
  if (typeof artifact.text === "string" && artifact.text.trim().length > 0) {
    return artifact.text.split(/\r?\n/).filter((line) => line.trim().length > 0);
  }
  return [];
}

function renderTraceArtifact(targetId, artifact, emptyText) {
  const el = byId(targetId);
  if (!el) {
    return;
  }

  const lines = extractArtifactLines(artifact);
  if (!lines.length) {
    el.textContent = emptyText;
    el.classList.add("is-empty");
    return;
  }

  el.classList.remove("is-empty");
  el.innerHTML = "";

  const summary = document.createElement("div");
  summary.className = "trace-summary";
  summary.textContent = `${artifact.title || "CPU Pipeline Output"} · ${lines.length} 步轨迹`;
  el.appendChild(summary);

  const stack = document.createElement("div");
  stack.className = "trace-stack-body";

  lines.forEach((line, index) => {
    const row = document.createElement("article");
    row.className = "trace-row";

    const meta = document.createElement("div");
    meta.className = "trace-row-meta";
    meta.textContent = `第 ${index + 1} 步`;

    const pcMatch = line.match(/pc=0x[0-9a-f]+/i);
    const pc = document.createElement("div");
    pc.className = "trace-row-pc";
    pc.textContent = pcMatch ? pcMatch[0] : `trace ${index + 1}`;

    const body = document.createElement("pre");
    body.className = "trace-row-body";
    body.textContent = line;

    row.appendChild(meta);
    row.appendChild(pc);
    row.appendChild(body);
    stack.appendChild(row);
  });

  el.appendChild(stack);
  requestAnimationFrame(() => {
    stack.scrollTop = stack.scrollHeight;
  });
}

function normalizeGameFrames(artifact) {
  if (!artifact) {
    return [];
  }

  if (Array.isArray(artifact.frames) && artifact.frames.length > 0) {
    return artifact.frames
      .map((frame, index) => ({
        label: frame.label || frame.header || frame.stepLabel || `Frame ${index + 1}`,
        command: frame.command || "",
        result: frame.result || "",
        lines: Array.isArray(frame.lines) ? frame.lines.map((line) => String(line)) : [],
      }))
      .filter((frame) => frame.lines.length > 0);
  }

  const lines = extractArtifactLines(artifact);
  if (!lines.length) {
    return [];
  }

  return [{
    label: artifact.title || "Game Screen",
    command: "",
    result: "",
    lines,
  }];
}

function renderGameFrame(board, meta, artifact, frames, index) {
  const frame = frames[index];
  const rows = frame.lines;
  const width = rows.reduce((max, row) => Math.max(max, row.length), 0);

  meta.textContent = `${artifact.title || "Game Screen"} · 帧 ${index + 1}/${frames.length}${frame.label ? ` · ${frame.label}` : ""}${frame.command ? ` · command=${frame.command}` : ""}${frame.result ? ` · ${frame.result}` : ""}`;
  board.style.setProperty("--game-cols", String(Math.max(width, 1)));
  board.innerHTML = "";

  rows.forEach((row) => {
    for (const ch of row) {
      const cell = document.createElement("div");
      cell.className = `game-cell ${gameCellClass(ch)}`;
      cell.title = ch === "#" ? "wall" : ch === "@" ? "player" : ch === "G" ? "goal" : "floor";
      board.appendChild(cell);
    }
  });
}

function gameCellClass(ch) {
  if (ch === "#") {
    return "game-cell-wall";
  }
  if (ch === "@") {
    return "game-cell-player";
  }
  if (ch === "o") {
    return "game-cell-body";
  }
  if (ch === "*") {
    return "game-cell-food";
  }
  if (ch === ".") {
    return "game-cell-floor";
  }
  return "game-cell-empty";
}

function renderGameArtifact(targetId, artifact, emptyText) {
  const el = byId(targetId);
  if (!el) {
    return;
  }

  stopGameAnimation();

  const frames = normalizeGameFrames(artifact);
  if (!frames.length) {
    el.textContent = emptyText;
    el.classList.add("is-empty");
    return;
  }

  el.classList.remove("is-empty");
  el.innerHTML = "";

  const stage = document.createElement("div");
  stage.className = "game-stage";

  const meta = document.createElement("div");
  meta.className = "game-meta";

  const board = document.createElement("div");
  board.className = "game-board";

  stage.appendChild(meta);
  stage.appendChild(board);
  el.appendChild(stage);

  renderGameFrame(board, meta, artifact, frames, 0);

  if (frames.length > 1 && !prefersReducedMotion()) {
    gameAnimationTimer = window.setInterval(() => {
      gameAnimationIndex = (gameAnimationIndex + 1) % frames.length;
      renderGameFrame(board, meta, artifact, frames, gameAnimationIndex);
    }, 240);
  }
}

function renderOutputs(data) {
  const artifacts = data.artifacts || {};
  renderTextArtifact("program-output", artifacts.programOutput, "暂无程序运行输出，请先运行 live demo 生成 demo_full.log。");
  renderTraceArtifact("pipeline-output", artifacts.pipelineOutput, "暂无 CPU 流水线输出，请先生成 pipeline_preview.kv。");
  renderGameArtifact("game-screen", artifacts.gameScreen, "暂无游戏画面，请先运行 terminal-game-demo 生成屏幕日志。");
}

function renderTimeline(data) {
  const root = byId("timeline-list");
  root.innerHTML = "";
  const timeline = Array.isArray(data.timeline) ? data.timeline : [];
  if (!timeline.length) {
    root.innerHTML = "<p>当前没有实时事件。</p>";
    return;
  }

  const grouped = new Map();
  for (const item of timeline) {
    const groupName = timelineGroupForStep(item.step || item.name);
    if (!grouped.has(groupName)) {
      grouped.set(groupName, []);
    }
    grouped.get(groupName).push(item);
  }

  const lastItem = timeline[timeline.length - 1];
  const activeGroupName = timelineGroupForStep(lastItem.step || lastItem.name);
  for (const [groupName, items] of grouped.entries()) {
    const section = document.createElement("section");
    const isActiveGroup = groupName === activeGroupName;
    section.className = `timeline-group${isActiveGroup ? " is-active" : ""}`;

    const summaryState = renderTimelineGroupSummary(items);
    section.innerHTML = `
      <div class="timeline-group-head">
        <div>
          <div class="timeline-group-title">${groupName}</div>
          <div class="timeline-group-count">${items.length} 条事件</div>
        </div>
        <div class="timeline-group-actions">
          ${isActiveGroup ? '<span class="timeline-group-now">当前</span>' : ''}
          ${badge(summaryState)}
          <button type="button" class="timeline-group-toggle">收起</button>
        </div>
      </div>
      <div class="timeline-group-body"></div>
    `;

    const body = section.querySelector(".timeline-group-body");
    const toggle = section.querySelector(".timeline-group-toggle");
    const shouldCollapse = !isActiveGroup;
    if (shouldCollapse) {
      section.classList.add("is-collapsed");
      toggle.textContent = "展开";
    }
    toggle.addEventListener("click", () => {
      const isCollapsed = section.classList.toggle("is-collapsed");
      toggle.textContent = isCollapsed ? "展开" : "收起";
    });
    items.forEach((item) => {
      const status = gateState(item.status || item.state || item.result);
      const card = document.createElement("div");
      const isLatest = item === lastItem;
      card.className = isLatest ? "timeline-item is-latest" : "timeline-item";
      card.innerHTML = `
        <div class="timeline-head">
          <strong>${item.step || item.name || "event"}</strong>
          ${badge(status)}</div>
        <div class="timeline-detail">${item.detail || ""}</div>
        <div class="timeline-time">${item.time || item.at || ""}</div>
      `;
      body.appendChild(card);
    });

    root.appendChild(section);
  }
}

function renderAll(data, sourceName) {
  currentReport = data;
  renderOverview(data, sourceName);
  renderDemoFlow(data);
  renderOutputs(data);
  renderGates(data);
  renderMetrics(data);
  renderEvidence(data);
  renderTimeline(data);
  syncAutoDemoHighlight();
  const when = data.generatedAt || "unknown-time";
  const refreshText = config.refreshMs > 0 ? `, auto-refresh=${config.refreshMs}ms` : "";
  statusText(`已加载汇报数据 ${sourceName} (generatedAt=${when}${refreshText})`, false);

  const liveBanner = byId("live-banner");
  const summary = data.summary || {};
  const completion = Number.isFinite(summary.completion) ? summary.completion : 0;
  if (liveBanner) {
    if (config.live) {
      const demoReadyText = completion >= 100 ? "当前链路已贯通，可直接用于答辩展示。" : "当前链路仍在收敛，建议关注进度条和时间线。";
      liveBanner.textContent = `答辩展示模式已开启，报告源: ${config.report}。${demoReadyText}`;
    } else {
      liveBanner.textContent = `离线汇报模式，报告源: ${sourceName}`;
    }
  }
}

async function readJsonFile(file) {
  const text = await file.text();
  return JSON.parse(text);
}

async function loadSample() {
  if (embeddedSampleReport) {
    renderAll(embeddedSampleReport, "sample-report.json");
    return embeddedSampleReport;
  }
  try {
    const res = await fetch(`sample-report.json?t=${Date.now()}`);
    if (!res.ok) {
      throw new Error("无法读取 sample-report.json");
    }
    const data = await res.json();
    renderAll(data, "sample-report.json");
    return data;
  } catch (err) {
    statusText(`加载示例失败: ${err.message}`, true);
    return null;
  }
}

async function loadSelectedReport() {
  const normalizedReport = String(config.report || "").trim();
  if (embeddedSampleReport && (normalizedReport === "sample-report.json" || normalizedReport.endsWith("/sample-report.json") || normalizedReport.endsWith("\\sample-report.json"))) {
    renderAll(embeddedSampleReport, config.report);
    return embeddedSampleReport;
  }
  try {
    const sep = config.report.includes("?") ? "&" : "?";
    const res = await fetch(`${config.report}${sep}t=${Date.now()}`);
    if (!res.ok) {
      throw new Error(`无法读取 ${config.report}`);
    }
    const data = await res.json();
    renderAll(data, config.report);
    return data;
  } catch (err) {
    statusText(`加载报告失败: ${err.message}`, true);
    return null;
  }
}

byId("report-file").addEventListener("change", async (ev) => {
  const file = ev.target.files && ev.target.files[0];
  if (!file) {
    return;
  }
  try {
    const data = await readJsonFile(file);
    renderAll(data, file.name);
  } catch (err) {
    statusText(`JSON 解析失败: ${err.message}`, true);
  }
});

byId("load-sample").addEventListener("click", loadSample);
byId("auto-demo").addEventListener("click", startAutoDemo);

window.addEventListener("beforeunload", () => {
  stopAutoDemo(true);
  stopGameAnimation();
});

if (config.live) {
  loadSelectedReport();
  if (config.refreshMs > 0) {
    refreshTimer = setInterval(loadSelectedReport, config.refreshMs);
  }
} else {
  loadSample();
}
