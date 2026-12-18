#pragma once
#include <string>

namespace truma_bridge {

inline std::string build_slave_json_html() {
    std::string html = R"HTML(<!DOCTYPE html>
<html lang="de">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>WoMo-Truma JSON-UI</title>
<style>
  :root {
    --bg: #000000; --card: #000000; --card-border: #ffffff;
    --green: #00e600; --green-bg: #063b06;
    --red: #ff3333; --red-bg: #3b0606;
    --text: #ffffff; --muted: #cccccc;
    --btn: #222222; --btn-border: #ffffff;
  }
  * { box-sizing: border-box; margin: 0; padding: 0; user-select: none; font-family: 'Segoe UI', Arial, sans-serif; }
  body { background: #111; display: flex; justify-content: center; align-items: center; min-height: 100vh; color: var(--text); }
  #screen { width: 1024px; height: 600px; background: var(--bg); border: 2px solid #ffffff; display: flex; flex-direction: column; overflow: hidden; }
  #zone1 { height: 510px; padding: 6px 8px 4px 8px; display: flex; flex-direction: column; gap: 6px; }
  #page-header { height: 36px; background: var(--bg); border: 1px solid #ffffff; border-radius: 3px; padding: 0 10px; display: flex; justify-content: space-between; align-items: center; }
  #hdr-title { font-size: 17px; font-weight: 700; color: #ffffff; }
  #hdr-badge { font-size: 13px; font-weight: 700; padding: 2px 10px; border-radius: 3px; color: var(--green); border: 1px solid var(--green); }
  #hdr-badge.warn { color: var(--red); border-color: var(--red); }
  #columns { flex: 1; display: grid; grid-template-columns: 1fr 1fr; gap: 6px; min-height: 0; }
  .col-grid { display: grid; grid-template-rows: repeat(10, 1fr); gap: 6px; height: 100%; min-height: 0; }
  .card { background: var(--card); border: 1px solid #ffffff; border-radius: 3px; padding: 6px 10px; display: flex; flex-direction: column; justify-content: space-between; overflow: hidden; min-height: 0; }
  .card-title { font-size: 12px; font-weight: 700; color: #ffffff; letter-spacing: 0.4px; text-transform: uppercase; border-bottom: 1px solid #444444; padding-bottom: 4px; margin-bottom: 4px; }
  .btn { background: var(--btn); color: #ffffff; border: 1px solid #ffffff; border-radius: 3px; font-weight: 700; font-size: 14px; cursor: pointer; display: flex; align-items: center; justify-content: center; padding: 4px 8px; }
  .btn:active { background: #333; }
  .btn.active-green { background: var(--green-bg); border: 2px solid var(--green); color: #ffffff; }
  .btn.active-red { background: var(--red-bg); border: 2px solid var(--red); color: #ffffff; }
  .btn-full { width: 100%; height: 100%; }
  .row-2 { display: grid; grid-template-columns: 1fr 1fr; gap: 8px; height: 100%; }
  .ist-box { display: flex; flex-direction: column; align-items: center; justify-content: center; height: 100%; }
  .ist-val { font-size: 48px; font-weight: 800; line-height: 1.05; color: #ffffff; }
  .ist-sub { font-size: 12px; font-weight: 700; color: var(--muted); margin-bottom: 4px; order: -1; }
  .stepper-row { display: flex; align-items: center; justify-content: space-between; gap: 8px; flex: 1; }
  .stepper-btn { width: 56px; height: 100%; max-height: 46px; font-size: 24px; background: #1c1c1c; }
  .stepper-val { font-size: 30px; font-weight: 800; text-align: center; flex: 1; color: #ffffff; }
  .mode-grid-4 { display: grid; grid-template-columns: repeat(4, 1fr); gap: 6px; flex: 1; margin-top: 4px; }
  .mode-grid-3 { display: grid; grid-template-columns: repeat(3, 1fr); gap: 6px; flex: 1; margin-top: 4px; }
  .mode-grid-2x2 { display: grid; grid-template-columns: 1fr 1fr; grid-template-rows: 1fr 1fr; gap: 8px; flex: 1; margin-top: 4px; }
  .kv-list { display: flex; flex-direction: column; gap: 4px; font-size: 13px; flex: 1; justify-content: center; }
  .kv-row { display: flex; justify-content: space-between; border-bottom: 1px solid #333; padding-bottom: 3px; }
  .kv-k { color: var(--muted); } .kv-v { font-weight: 700; color: #ffffff; }
  .note-txt { font-size: 13px; color: #e2e8f0; line-height: 1.35; margin: auto 0; }
  .clock-big { font-size: 58px; font-weight: 800; text-align: center; letter-spacing: 2px; margin: auto 0; color: var(--green); }
  .log-box { background: #000000; border: 1px solid #666; border-radius: 3px; padding: 6px; font-family: Consolas, monospace; font-size: 12px; color: #00ff55; flex: 1; overflow-y: auto; line-height: 1.45; margin-top: 4px; white-space: pre-wrap; }
  .dot-live { width: 10px; height: 10px; border-radius: 50%; display: inline-block; margin-right: 8px; background: var(--green); box-shadow: 0 0 6px var(--green); animation: pulse-dot 1.4s infinite ease-in-out; }
  .dot-live.off { background: var(--red); box-shadow: 0 0 6px var(--red); }
  @keyframes pulse-dot { 0%, 100% { opacity: 1; } 50% { opacity: 0.25; } }
  #zone2 { height: 90px; background: #000000; border-top: 2px solid #ffffff; padding: 6px 8px; display: grid; grid-template-columns: 86px 46px repeat(6, 1fr) 46px; gap: 6px; }
  .nav-btn { background: #0a0a0a; border: 1px solid #ffffff; border-radius: 3px; color: #ffffff; font-weight: 700; font-size: 13px; cursor: pointer; display: flex; flex-direction: column; align-items: center; justify-content: center; text-align: center; }
  .nav-btn.home { background: #333333; }
  .nav-btn.active { border: 1px solid #ffffff; border-bottom: 4px solid var(--green); background: #0d1a10; }
  .nav-btn.empty { opacity: 0.2; pointer-events: none; }
</style>
</head>
<body>
<div id="screen">
  <div id="zone1">
    <div id="page-header">
      <div id="hdr-title">LADE...</div>
      <div id="hdr-badge">VERBINDE...</div>
    </div>
    <div id="columns">
      <div id="col-left" class="col-grid"></div>
      <div id="col-right" class="col-grid"></div>
    </div>
  </div>
  <div id="zone2"></div>
</div>
<script>
const state = {
  ist_0: 0, ist_1: 0, ist_4: 30, ist_5: 0,
  soll_0: 21.0, soll_1: 16.0, soll_2: 12.0, soll_3: 30.0, soll_4: 21.0,
  mode_0: 0, mode_1: 0, mode_4: 0, mode_5: 1,
  sw_0: 0, sw_1: 0, sw_2: 0, sw_3: 0, sw_4: 0, sw_5: 1, sw_6: 0,
  str_0: "22:00", str_1: "08:00", str_2: "07:00", str_3: "07:45",
  err_txt: "Kein Fehler (Code 0)", op_stat: "0", status_txt: "OFFLINE",
  lin_badge: "LIN: GETRENNT", lin_rx_txt: "GETRENNT", rev_badge: "REV 02.11.00",
  master_badge: "MASTER: OFFLINE", sys_wifi_name: "<!-- INJECT_SSID -->", sys_ip: "0.0.0.0",
  sys_espnow_state: "OFFLINE", sys_master_vals: "--",
  active_part: 1, p_act: "ota_0", p_fac: "app0", p_ota0: "ota_0", p_ota1: "ota_1",
  dbg_log: "Verbinde mit WebSocket..."
};

let ws = null, navData = null, currentPage = null, currentPageId = "heizung", navOffset = 0, pendingSoll = null;

function connectWS() {
  ws = new WebSocket(`ws://${location.host}/ws`);
  ws.onopen = () => ws.send(JSON.stringify({ action: "get_status" }));
  ws.onclose = () => setTimeout(connectWS, 2000);
  ws.onmessage = e => {
    try {
      const d = JSON.parse(e.data);
      if (d.status === "pong") return;
      mapStatusToState(d);
      if (currentPage) renderPage(currentPage);
    } catch (_) {}
  };
}

function sendCmd(cmd, val) {
  if (ws && ws.readyState === 1) ws.send(JSON.stringify({ action: "cmd", cmd, val }));
}

function sendSched(kind) {
  if (!ws || ws.readyState !== 1) return;
  if (kind === "nacht") {
    const [sh, sm] = state.str_0.split(":").map(Number);
    const [eh, em] = state.str_1.split(":").map(Number);
    ws.send(JSON.stringify({ action: "set_nacht", aktiv: !!state.sw_4, st_h: sh, st_m: sm, en_h: eh, en_m: em, temp: state.soll_1 }));
  } else if (kind === "timer") {
    const [sh, sm] = state.str_2.split(":").map(Number);
    const [eh, em] = state.str_3.split(":").map(Number);
    ws.send(JSON.stringify({ action: "set_timer", aktiv: !!state.sw_6, st_h: sh, st_m: sm, sp_h: eh, sp_m: em, temp: state.soll_4, wmode: state.mode_4 }));
  }
}

function mapStatusToState(d) {
  const pad = n => String(n || 0).padStart(2, "0");
  state.sw_0 = d.main_sw ? 1 : 0;
  state.sw_1 = (d.main_sw && d.r_soll > 0) ? 1 : 0;
  state.sw_2 = d.abw ? 1 : 0;
  state.sw_3 = d.bst ? 1 : 0;
  state.sw_4 = d.n_aktiv ? 1 : 0;
  state.sw_6 = d.t_aktiv ? 1 : 0;
  state.ist_0 = d.r_ist || 0;
  state.ist_1 = d.w_ist || 0;
  state.ist_4 = d.bst_min || 30;
  state.ist_5 = d.lin ? 1 : 0;
  state.soll_0 = d.r_soll > 0 ? d.r_soll : 21.0;
  state.soll_1 = d.n_temp || 16.0;
  state.soll_2 = d.abw_temp || 12.0;
  state.soll_3 = d.bst_temp || 30.0;
  state.soll_4 = d.t_temp || 21.0;
  state.mode_0 = d.fan || 0;
  state.mode_1 = d.water || 0;
  state.mode_4 = d.t_wmode || 0;
  state.mode_5 = Math.max(0, (d.t_fmode || 1) - 1);
  state.str_0 = `${pad(d.n_st_h)}:${pad(d.n_st_m)}`;
  state.str_1 = `${pad(d.n_en_h)}:${pad(d.n_en_m)}`;
  state.str_2 = `${pad(d.t_st_h)}:${pad(d.t_st_m)}`;
  state.str_3 = `${pad(d.t_sp_h)}:${pad(d.t_sp_m)}`;
  state.err_txt = d.err_txt || "OK";
  state.op_stat = String(d.op_stat ?? 0);
  state.status_txt = d.err > 0 ? `FEHLER ${d.err}` : (d.lin ? "OK" : "GETRENNT");
  state.lin_badge = d.lin ? "LIN: VERBUNDEN" : "LIN: GETRENNT";
  state.lin_rx_txt = d.lin ? "VERBUNDEN" : "GETRENNT";
  state.master_badge = d.master_ok ? "MASTER: ONLINE" : "MASTER: OFFLINE";
  state.sys_espnow_state = d.master_ok ? "ONLINE (GEKOPPELT)" : "OFFLINE (> 30s KEIN SIGNAL)";
  state.sys_master_vals = `${d.main_sw ? "EIN" : "AUS"} / ${(d.r_soll || 0).toFixed(1)} °C`;
  state.sys_ip = d.ip || "0.0.0.0";
  state.p_act = d.p_act || "ota_0";
  state.active_part = state.p_act === "app0" ? 0 : (state.p_act === "ota_1" ? 2 : 1);
  state.p_fac = d.p_fac || "app0"; state.p_ota0 = d.p_ota0 || "ota_0"; state.p_ota1 = d.p_ota1 || "ota_1";
  if (state.sw_5 && d.dbg_log) state.dbg_log = d.dbg_log;
}
)HTML";
    html += R"HTML(
async function init() {
  const res = await fetch("/api/nav");
  navData = await res.json();
  renderNav();
  await loadPage(navData.tabs[0].id);
  connectWS();
  setInterval(() => { const el = document.getElementById("live-clock"); if (el) el.textContent = new Date().toLocaleTimeString("de-DE"); }, 1000);
}

function renderNav() {
  const dock = document.getElementById("zone2");
  dock.innerHTML = "";
  const mk = (txt, cls, fn, fs) => {
    const b = document.createElement("button");
    b.className = "nav-btn " + cls; b.textContent = txt;
    if (fs) b.style.fontSize = fs;
    if (fn) b.onclick = fn;
    dock.appendChild(b);
  };
  mk("HOME", "home", () => { navOffset = 0; loadPage(navData.tabs[0].id); });
  mk("◄", "", () => { if (navOffset >= 6) { navOffset -= 6; renderNav(); } }, "20px");
  for (let i = 0; i < 6; i++) {
    const t = navData.tabs[navOffset + i];
    if (t) mk(t.label, t.id === currentPageId ? "active" : "", () => loadPage(t.id));
    else mk("", "empty", null);
  }
  mk("►", "", () => { if (navOffset + 6 < navData.tabs.length) { navOffset += 6; renderNav(); } }, "20px");
}

async function loadPage(id) {
  currentPageId = id; pendingSoll = null; renderNav();
  const res = await fetch(`/api/page?id=${id}`);
  currentPage = await res.json();
  renderPage(currentPage);
}

function renderPage(page) {
  document.getElementById("hdr-title").textContent = page.header;
  const badge = document.getElementById("hdr-badge");
  const bTxt = page.badge_bind ? state[page.badge_bind] : (page.badge || "ONLINE");
  badge.textContent = bTxt;
  badge.className = (bTxt.includes("GETRENNT") || bTxt.includes("OFFLINE")) ? "warn" : "";
  renderCol("col-left", page.left, page);
  renderCol("col-right", page.right, page);
}

function renderCol(elId, cards, page) {
  const col = document.getElementById(elId); col.innerHTML = "";
  cards.forEach(c => {
    const card = document.createElement("div"); card.className = "card"; card.style.gridRow = `span ${c.span || 2}`;
    if (c.title) { const t = document.createElement("div"); t.className = "card-title"; t.textContent = c.title; card.appendChild(t); }
    buildCard(card, c, page); col.appendChild(card);
  });
}

function buildCard(card, c, page) {
  switch (c.type) {
    case "toggle_btn": {
      card.style.padding = "4px";
      const val = state[c.bind] ? 1 : 0;
      const b = document.createElement("button"); b.className = "btn btn-full " + (val ? "active-green" : "");
      b.textContent = val ? c.text_on : c.text_off;
      b.onclick = () => {
        state[c.bind] = val ? 0 : 1;
        if (c.cmd) sendCmd(c.cmd, state[c.bind]);
        if (c.sched) sendSched(c.sched);
        renderPage(page);
      };
      card.appendChild(b); break;
    }
    case "toggle_pair": {
      const r = document.createElement("div"); r.className = "row-2";
      c.items.forEach(it => {
        const val = state[it.bind] ? 1 : 0;
        const b = document.createElement("button"); b.className = "btn btn-full " + (val ? "active-green" : "");
        b.textContent = `${it.label} IST: ${val ? "EIN" : "AUS"}`;
        b.onclick = () => { state[it.bind] = val ? 0 : 1; sendCmd(it.cmd, state[it.bind]); renderPage(page); };
        r.appendChild(b);
      });
      card.appendChild(r); break;
    }
    case "ist_pair": {
      const r = document.createElement("div"); r.className = "row-2";
      c.items.forEach(it => {
        const box = document.createElement("div"); box.className = "ist-box";
        box.innerHTML = `<div class="ist-val">${Number(state[it.bind]).toFixed(1)} ${it.unit}</div><div class="ist-sub">${it.label}</div>`;
        r.appendChild(box);
      });
      card.appendChild(r); break;
    }
    case "ist_value": {
      const box = document.createElement("div"); box.className = "ist-box";
      box.innerHTML = `<div class="ist-val" style="font-size:64px">${Number(state[c.bind]).toFixed(1)} ${c.unit}</div><div class="ist-sub">${c.sub || ""}</div>`;
      card.appendChild(box); break;
    }
    case "status_bar": {
      const r = document.createElement("div"); r.className = "row-2";
      const ok = state[c.bind_lin] === 1;
      r.innerHTML = `<div class="btn" style="cursor:default;justify-content:flex-start;padding-left:14px;color:${ok ? "var(--green)" : "var(--red)"}"><span class="dot-live ${ok ? "" : "off"}"></span>LIN: ${ok ? "VERBUNDEN" : "GETRENNT"}</div>
                     <div class="btn" style="cursor:default;justify-content:flex-end;padding-right:14px;color:var(--green)">STATUS: ${state[c.bind_status]}</div>`;
      card.appendChild(r); break;
    }
    case "stepper": {
      const r = document.createElement("div"); r.className = "stepper-row";
      const upd = d => {
        state[c.bind] = Math.min(c.max, Math.max(c.min, +(state[c.bind] + d).toFixed(1)));
        if (c.cmd) sendCmd(c.cmd, state[c.bind]);
        if (c.sched) sendSched(c.sched);
        renderPage(page);
      };
      const bm = document.createElement("button"); bm.className = "btn stepper-btn"; bm.textContent = "−"; bm.onclick = () => upd(-c.step);
      const vd = document.createElement("div"); vd.className = "stepper-val";
      vd.textContent = `${c.decimals === 0 ? state[c.bind] : Number(state[c.bind]).toFixed(1)} ${c.unit}`;
      const bp = document.createElement("button"); bp.className = "btn stepper-btn"; bp.textContent = "+"; bp.onclick = () => upd(c.step);
      r.append(bm, vd, bp); card.appendChild(r); break;
    }
    case "soll_set_card": {
      if (pendingSoll === null) pendingSoll = state[c.bind];
      const r = document.createElement("div"); r.className = "stepper-row";
      const bm = document.createElement("button"); bm.className = "btn stepper-btn"; bm.textContent = "−";
      bm.onclick = () => { pendingSoll = Math.max(c.min, +(pendingSoll - c.step).toFixed(1)); renderPage(page); };
      const vd = document.createElement("div"); vd.className = "stepper-val"; vd.textContent = `${Number(pendingSoll).toFixed(1)} °C`;
      if (pendingSoll !== state[c.bind]) vd.style.color = "#f59e0b";
      const bp = document.createElement("button"); bp.className = "btn stepper-btn"; bp.textContent = "+";
      bp.onclick = () => { pendingSoll = Math.min(c.max, +(pendingSoll + c.step).toFixed(1)); renderPage(page); };
      const bs = document.createElement("button"); bs.className = "btn stepper-btn active-green"; bs.style.width = "68px"; bs.textContent = "SET";
      bs.onclick = () => { state[c.bind] = pendingSoll; state[c.bind_active] = 1; sendCmd(c.cmd, pendingSoll); renderPage(page); };
      r.append(bm, vd, bp, bs); card.appendChild(r);
      const act = state[c.bind_active] ? 1 : 0;
      const bMain = document.createElement("button"); bMain.className = "btn " + (act ? "active-green" : ""); bMain.style.height = "40px"; bMain.style.marginTop = "6px";
      bMain.textContent = `HEIZUNG IST ${act ? "EIN" : "AUS"} (${Number(state[c.bind]).toFixed(1)} °C)`;
      bMain.onclick = () => { const nxt = act ? 0 : 1; state[c.bind_active] = nxt; sendCmd(c.cmd, nxt ? pendingSoll : 0); renderPage(page); };
      card.appendChild(bMain); break;
    }
    case "time_pair": {
      const r = document.createElement("div"); r.className = "row-2"; r.style.alignItems = "center";
      c.items.forEach(it => {
        const box = document.createElement("div"); box.style.cssText = "display:flex;flex-direction:column;justify-content:center;gap:8px;";
        box.innerHTML = `<div class="card-title" style="color:var(--muted)">${it.label}</div>`;
        const ctrl = document.createElement("div"); ctrl.className = "stepper-row";
        const shift = d => {
          let [h, m] = state[it.bind].split(":").map(Number);
          let tot = (h * 60 + m + d + 1440) % 1440;
          state[it.bind] = String(Math.floor(tot / 60)).padStart(2, "0") + ":" + String(tot % 60).padStart(2, "0");
          if (c.sched) sendSched(c.sched);
          renderPage(page);
        };
        const bm = document.createElement("button"); bm.className = "btn stepper-btn"; bm.textContent = "−"; bm.onclick = () => shift(-15);
        const val = document.createElement("div"); val.className = "stepper-val"; val.style.fontSize = "28px"; val.textContent = state[it.bind];
        const bp = document.createElement("button"); bp.className = "btn stepper-btn"; bp.textContent = "+"; bp.onclick = () => shift(15);
        ctrl.append(bm, val, bp); box.appendChild(ctrl); r.appendChild(box);
      });
      card.appendChild(r); break;
    }
    case "mode_row":
    case "mode_grid": {
      const g = document.createElement("div");
      g.className = c.type === "mode_grid" ? "mode-grid-2x2" : (c.options.length === 3 ? "mode-grid-3" : "mode-grid-4");
      c.options.forEach((opt, idx) => {
        const b = document.createElement("button"); b.className = "btn " + (state[c.bind] === idx ? "active-green" : "");
        b.textContent = opt;
        b.onclick = () => { state[c.bind] = idx; if (c.cmd) sendCmd(c.cmd, idx); if (c.sched) sendSched(c.sched); renderPage(page); };
        g.appendChild(b);
      });
      card.appendChild(g); break;
    }
    case "badge_pair": {
      const r = document.createElement("div"); r.className = "row-2";
      c.items.forEach(txt => { const b = document.createElement("div"); b.className = "btn active-green"; b.style.cursor = "default"; b.textContent = txt; r.appendChild(b); });
      card.appendChild(r); break;
    }
    case "action_btn": {
      const b = document.createElement("button"); b.className = "btn btn-full " + (c.danger ? "active-red" : ""); b.textContent = c.text;
      b.onclick = () => {
        if (c.goto) { loadPage(c.goto); return; }
        if (c.cmd === "clear_log") { state.dbg_log = "Log-Anzeige geleert."; renderPage(page); return; }
        if (c.confirm && !confirm(c.confirm)) return;
        sendCmd(c.cmd, 1);
      };
      card.appendChild(b); break;
    }
    case "info_box": {
      const l = document.createElement("div"); l.className = "kv-list";
      c.rows.forEach(r => { l.innerHTML += `<div class="kv-row"><span class="kv-k">${r.k}</span><span class="kv-v">${r.bind ? state[r.bind] : r.val}</span></div>`; });
      card.appendChild(l); break;
    }
    case "info_action": {
      const l = document.createElement("div"); l.className = "kv-list";
      c.rows.forEach(r => { l.innerHTML += `<div class="kv-row"><span class="kv-k">${r.k}</span><span class="kv-v">${r.bind ? state[r.bind] : r.val}</span></div>`; });
      const b = document.createElement("button"); b.className = "btn"; b.style.height = "40px"; b.style.marginTop = "6px"; b.textContent = c.btn_text;
      b.onclick = () => sendCmd(c.cmd, 1);
      card.append(l, b); break;
    }
    case "partition_box": {
      const l = document.createElement("div"); l.className = "kv-list";
      c.rows.forEach(r => {
        const col = r.color === "green" ? "var(--green)" : "#fff";
        l.innerHTML += `<div class="kv-row"><span class="kv-k">${r.k}</span><span class="kv-v" style="color:${col}">${r.bind ? state[r.bind] : r.val}</span></div>`;
      });
      const g = document.createElement("div"); g.className = "mode-grid-3"; g.style.maxHeight = "52px"; g.style.marginTop = "12px";
      c.options.forEach((opt, idx) => {
        const b = document.createElement("button"); b.className = "btn " + (state[c.bind_active] === idx ? "active-green" : ""); b.textContent = opt;
        b.onclick = () => { if (confirm(`Boot-Partition auf ${opt} wechseln und neu starten?`)) sendCmd("boot_part", idx); };
        g.appendChild(b);
      });
      card.append(l, g); break;
    }
    case "note": { const p = document.createElement("div"); p.className = "note-txt"; p.textContent = c.text; card.appendChild(p); break; }
    case "clock_box": {
      const clk = document.createElement("div"); clk.className = "clock-big"; clk.id = "live-clock"; clk.textContent = new Date().toLocaleTimeString("de-DE");
      const b = document.createElement("button"); b.className = "btn active-green"; b.style.height = "46px"; b.textContent = c.text;
      b.onclick = () => sendCmd(c.cmd, 1);
      card.append(clk, b); break;
    }
    case "ota_box": {
      const w = document.createElement("div"); w.style.cssText = "display:flex;gap:6px;align-items:center;margin-top:4px;";
      w.innerHTML = `<input id="ota-pin" type="password" placeholder="OTA-PIN" style="width:105px;padding:8px;background:#000;border:1px solid #fff;color:#fff;border-radius:3px;">
                     <input id="ota-file" type="file" accept=".bin" style="flex:1;font-size:12px;color:#fff;">
                     <button id="ota-btn" class="btn active-green" style="height:36px;">FLASH</button>`;
      card.appendChild(w);
      setTimeout(() => {
        const btn = document.getElementById("ota-btn");
        if (btn) btn.onclick = async () => {
          const pin = document.getElementById("ota-pin").value;
          const file = document.getElementById("ota-file").files[0];
          if (!pin || !file) return alert("Bitte OTA-PIN und .bin Datei wählen!");
          btn.textContent = "LÄDT...";
          const r = await fetch("/ota", { method: "POST", headers: { "X-OTA-Pin": pin }, body: file });
          alert(await r.text());
        };
      }, 0);
      break;
    }
    case "log_view": {
      const box = document.createElement("div"); box.className = "log-box"; box.textContent = state.dbg_log; card.appendChild(box); break;
    }
  }
}
init();
)HTML";
    html += "</" + std::string("script></body></html>");
    return html;
}

} // namespace truma_bridge
