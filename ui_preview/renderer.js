const state = {
  ist_0: 21.4, ist_1: 42.0, ist_2: -0.6, ist_3: 0, ist_4: 30, ist_5: 1,
  soll_0: 22.0, soll_1: 16.0, soll_2: 12.0, soll_3: 30.0, soll_4: 21.0,
  mode_0: 1, mode_1: 1, mode_2: 0, mode_3: 1, mode_4: 1, mode_5: 0,
  sw_0: 1, sw_1: 1, sw_2: 0, sw_3: 0, sw_4: 0, sw_5: 1, sw_6: 0,
  str_0: "22:00", str_1: "08:00", str_2: "07:00", str_3: "07:45",
  err: 0, status_txt: "HEIZEN (OK)",
  sys_fw: "Rev 02.11.00 (JSON-UI)", sys_mcu: "ESP32-S3-N16R8", sys_uart: "UART1 (GPIO 17/18)",
  sys_wifi: "WoMo-Router (RSSI -58 dBm)", sys_ip: "192.168.178.84",
  sys_espnow: "Verbunden (Kanal 1 | TX: 1420 | ERR: 0)", sys_part: "Aktiv: ota_0 | Nächste: ota_1",
  lin_stats: "RX-Frames: 4812 | CRC-Fehler: 0 | Letzter Code: 0 (OK)",
  sys_stage: "Stufe 2 (Heimnetz-WLAN)", sys_wifi_name: "Ikarus_W_Gate_HS_1",
  sys_espnow_state: "OFFLINE (> 30s KEIN SIGNAL)", sys_master_vals: "EIN / 22.0 °C",
  active_part: 2, active_part_lbl: "OTA_1",
  part_factory: "app0 [Truma Heizung 14.12.26 23:00]",
  part_ota0: "ota_0 [Truma Heizung 16.12.26 23:00]",
  part_ota1: "ota_1 [Truma Heizung 16.12.26 23:00]",
  logs: [
    "[20:25:01] LIN RX: Raum=21.4°C Wasser=42.0°C Gebläse=ECO",
    "[20:25:04] LIN RX: Status=HEIZEN (0x01) Flamme=EIN",
    "[20:25:08] ESP-NOW TX -> Master: WoMoModulData OK"
  ]
};

let navData = null;
let currentPageId = "heizung";
let navOffset = 0;
let pendingSoll = null;

async function init() {
  const res = await fetch("nav.json");
  navData = await res.json();
  renderNav();
  await loadPage(navData.tabs[0].id);
  setInterval(updateClock, 1000);
}

function renderNav() {
  const dock = document.getElementById("zone2");
  dock.innerHTML = "";

  const btnHome = document.createElement("button");
  btnHome.className = "nav-btn home";
  btnHome.textContent = "HOME";
  btnHome.onclick = () => { navOffset = 0; loadPage(navData.tabs[0].id); };
  dock.appendChild(btnHome);

  const btnPrev = document.createElement("button");
  btnPrev.className = "nav-btn";
  btnPrev.textContent = "◄";
  btnPrev.onclick = () => {
    if (navOffset >= 6) { navOffset -= 6; renderNav(); }
  };
  dock.appendChild(btnPrev);

  for (let i = 0; i < 6; i++) {
    const tab = navData.tabs[navOffset + i];
    const btn = document.createElement("button");
    if (tab) {
      btn.className = "nav-btn" + (tab.id === currentPageId ? " active" : "");
      btn.textContent = tab.label;
      btn.onclick = () => loadPage(tab.id);
    } else {
      btn.className = "nav-btn empty";
    }
    dock.appendChild(btn);
  }

  const btnNext = document.createElement("button");
  btnNext.className = "nav-btn";
  btnNext.textContent = "►";
  btnNext.onclick = () => {
    if (navOffset + 6 < navData.tabs.length) { navOffset += 6; renderNav(); }
  };
  dock.appendChild(btnNext);
}

async function loadPage(id) {
  currentPageId = id;
  pendingSoll = null;
  renderNav();
  const res = await fetch(`page_${id}.json`);
  const page = await res.json();
  renderPage(page);
}

function renderPage(page) {
  document.getElementById("hdr-title").textContent = page.header;
  const badge = document.getElementById("hdr-badge");
  badge.textContent = page.badge || "ONLINE";
  badge.className = (page.badge && page.badge.includes("GETRENNT")) ? "warn" : "";

  renderColumn("col-left", page.left, page);
  renderColumn("col-right", page.right, page);
}

function renderColumn(elId, cards, page) {
  const col = document.getElementById(elId);
  col.innerHTML = "";
  cards.forEach(c => {
    const card = document.createElement("div");
    card.className = "card";
    card.style.gridRow = `span ${c.span || 2}`;

    if (c.title) {
      const t = document.createElement("div");
      t.className = "card-title";
      t.textContent = c.title;
      card.appendChild(t);
    }

    buildCardBody(card, c, page);
    col.appendChild(card);
  });
}

function buildCardBody(card, c, page) {
  switch (c.type) {
    case "toggle_btn": {
      const val = state[c.bind] ? 1 : 0;
      const btn = document.createElement("button");
      btn.className = "btn btn-full " + (val ? "active-green" : "");
      btn.textContent = val ? c.text_on : c.text_off;
      btn.onclick = () => { state[c.bind] = val ? 0 : 1; renderPage(page); };
      card.appendChild(btn);
      break;
    }

    case "toggle_pair": {
      const row = document.createElement("div");
      row.className = "row-2";
      c.items.forEach(it => {
        const val = state[it.bind] ? 1 : 0;
        const btn = document.createElement("button");
        btn.className = "btn btn-full " + (val ? "active-green" : "");
        btn.textContent = `${it.label} IST: ${val ? "EIN" : "AUS"}`;
        btn.onclick = () => { state[it.bind] = val ? 0 : 1; renderPage(page); };
        row.appendChild(btn);
      });
      card.appendChild(row);
      break;
    }

    case "ist_pair": {
      const row = document.createElement("div");
      row.className = "row-2";
      c.items.forEach(it => {
        const box = document.createElement("div");
        box.className = "ist-box";
        box.innerHTML = `<div class="ist-val">${Number(state[it.bind]).toFixed(1)} ${it.unit}</div><div class="ist-sub">${it.label}</div>`;
        row.appendChild(box);
      });
      card.appendChild(row);
      break;
    }

    case "ist_value": {
      const box = document.createElement("div");
      box.className = "ist-box";
      box.innerHTML = `<div class="ist-val" style="font-size:64px">${Number(state[c.bind]).toFixed(1)} ${c.unit}</div><div class="ist-sub">${c.sub || ""}</div>`;
      card.appendChild(box);
      break;
    }

    case "status_bar": {
      const row = document.createElement("div");
      row.className = "row-2";
      const linOk = state[c.bind_lin] === 1;
      row.innerHTML = `
        <div class="btn" style="cursor:default; justify-content:flex-start; padding-left:14px; color:${linOk ? "var(--green)" : "var(--red)"}">
          <span class="dot-live ${linOk ? "" : "off"}"></span>LIN: ${linOk ? "VERBUNDEN" : "GETRENNT"}
        </div>
        <div class="btn" style="cursor:default; justify-content:flex-end; padding-right:14px; color:var(--green)">
          STATUS: ${state[c.bind_status]}
        </div>`;
      card.appendChild(row);
      break;
    }

    case "stepper": {
      const row = document.createElement("div");
      row.className = "stepper-row";
      const bMinus = document.createElement("button");
      bMinus.className = "btn stepper-btn"; bMinus.textContent = "−";
      bMinus.onclick = () => { state[c.bind] = Math.max(c.min, +(state[c.bind] - c.step).toFixed(1)); renderPage(page); };

      const valDiv = document.createElement("div");
      valDiv.className = "stepper-val";
      valDiv.textContent = `${c.decimals === 0 ? state[c.bind] : Number(state[c.bind]).toFixed(1)} ${c.unit}`;

      const bPlus = document.createElement("button");
      bPlus.className = "btn stepper-btn"; bPlus.textContent = "+";
      bPlus.onclick = () => { state[c.bind] = Math.min(c.max, +(state[c.bind] + c.step).toFixed(1)); renderPage(page); };

      row.append(bMinus, valDiv, bPlus);
      card.appendChild(row);
      break;
    }

    case "soll_set_card": {
      if (pendingSoll === null) pendingSoll = state[c.bind];
      const row = document.createElement("div");
      row.className = "stepper-row";

      const bMinus = document.createElement("button");
      bMinus.className = "btn stepper-btn"; bMinus.textContent = "−";
      bMinus.onclick = () => { pendingSoll = Math.max(c.min, +(pendingSoll - c.step).toFixed(1)); renderPage(page); };

      const valDiv = document.createElement("div");
      valDiv.className = "stepper-val";
      valDiv.textContent = `${Number(pendingSoll).toFixed(1)} °C`;
      if (pendingSoll !== state[c.bind]) valDiv.style.color = "#f59e0b";

      const bPlus = document.createElement("button");
      bPlus.className = "btn stepper-btn"; bPlus.textContent = "+";
      bPlus.onclick = () => { pendingSoll = Math.min(c.max, +(pendingSoll + c.step).toFixed(1)); renderPage(page); };

      const bSet = document.createElement("button");
      bSet.className = "btn stepper-btn active-green"; bSet.style.width = "68px"; bSet.style.fontSize = "15px";
      bSet.textContent = "SET";
      bSet.onclick = () => { state[c.bind] = pendingSoll; state[c.bind_active] = 1; renderPage(page); };

      row.append(bMinus, valDiv, bPlus, bSet);
      card.appendChild(row);

      const hActive = state[c.bind_active] ? 1 : 0;
      const bMain = document.createElement("button");
      bMain.className = "btn " + (hActive ? "active-green" : "");
      bMain.style.height = "40px"; bMain.style.marginTop = "6px";
      bMain.textContent = `HEIZUNG IST ${hActive ? "EIN" : "AUS"} (${Number(state[c.bind]).toFixed(1)} °C)`;
      bMain.onclick = () => { state[c.bind_active] = hActive ? 0 : 1; renderPage(page); };
      card.appendChild(bMain);
      break;
    }

    case "time_pair": {
      const row = document.createElement("div");
      row.className = "row-2";
      row.style.alignItems = "center";
      c.items.forEach(it => {
        const box = document.createElement("div");
        box.style.cssText = "display:flex; flex-direction:column; justify-content:center; gap:8px;";
        box.innerHTML = `<div class="card-title" style="color:var(--muted)">${it.label}</div>`;
        const ctrl = document.createElement("div");
        ctrl.className = "stepper-row";
        const bM = document.createElement("button");
        bM.className = "btn stepper-btn"; bM.textContent = "−";
        bM.onclick = () => { state[it.bind] = shiftTime(state[it.bind], -15); renderPage(page); };
        const val = document.createElement("div");
        val.className = "stepper-val"; val.style.fontSize = "28px";
        val.textContent = state[it.bind];
        const bP = document.createElement("button");
        bP.className = "btn stepper-btn"; bP.textContent = "+";
        bP.onclick = () => { state[it.bind] = shiftTime(state[it.bind], 15); renderPage(page); };
        ctrl.append(bM, val, bP);
        box.appendChild(ctrl);
        row.appendChild(box);
      });
      card.appendChild(row);
      break;
    }


    case "mode_row":
    case "mode_grid": {
      const grid = document.createElement("div");
      grid.className = c.type === "mode_grid" ? "mode-grid-2x2" : (c.options.length === 3 ? "mode-grid-3" : "mode-grid-4");
      c.options.forEach((opt, idx) => {
        const btn = document.createElement("button");
        btn.className = "btn " + (state[c.bind] === idx ? "active-green" : "");
        btn.textContent = opt;
        btn.onclick = () => { state[c.bind] = idx; renderPage(page); };
        grid.appendChild(btn);
      });
      card.appendChild(grid);
      break;
    }

    case "badge_pair": {
      const row = document.createElement("div");
      row.className = "row-2";
      c.items.forEach(txt => {
        const b = document.createElement("div");
        b.className = "btn active-green"; b.style.cursor = "default";
        b.textContent = txt;
        row.appendChild(b);
      });
      card.appendChild(row);
      break;
    }

    case "action_btn": {
      const btn = document.createElement("button");
      btn.className = "btn btn-full " + (c.danger ? "active-red" : "");
      btn.textContent = c.text;
      btn.onclick = () => {
        if (c.goto) { loadPage(c.goto); return; }
        if (c.cmd === "CLEAR_LOG") { state.logs = ["[LOG] Anzeige geleert."]; renderPage(page); return; }
        alert(`Befehl ausgelöst: ${c.cmd}`);
      };
      card.appendChild(btn);
      break;
    }

    case "info_box": {
      const list = document.createElement("div");
      list.className = "kv-list";
      c.rows.forEach(r => {
        const val = r.bind ? state[r.bind] : r.val;
        list.innerHTML += `<div class="kv-row"><span class="kv-k">${r.k}</span><span class="kv-v">${val}</span></div>`;
      });
      card.appendChild(list);
      break;
    }

    case "info_action": {
      const list = document.createElement("div");
      list.className = "kv-list";
      c.rows.forEach(r => {
        const val = r.bind ? state[r.bind] : r.val;
        const col = r.color === "red" ? "var(--red)" : (r.color === "green" ? "var(--green)" : "#fff");
        list.innerHTML += `<div class="kv-row"><span class="kv-k">${r.k}</span><span class="kv-v" style="color:${col}">${val}</span></div>`;
      });
      const btn = document.createElement("button");
      btn.className = "btn"; btn.style.height = "40px"; btn.style.marginTop = "6px";
      btn.textContent = c.btn_text;
      btn.onclick = () => alert(`Befehl: ${c.cmd}`);
      card.append(list, btn);
      break;
    }

    case "partition_box": {
      const list = document.createElement("div");
      list.className = "kv-list";
      c.rows.forEach(r => {
        const val = r.bind ? state[r.bind] : r.val;
        const col = r.color === "green" ? "var(--green)" : "#fff";
        list.innerHTML += `<div class="kv-row"><span class="kv-k">${r.k}</span><span class="kv-v" style="color:${col}">${val}</span></div>`;
      });
      const grid = document.createElement("div");
      grid.className = "mode-grid-3"; grid.style.maxHeight = "52px"; grid.style.marginTop = "12px";
      c.options.forEach((opt, idx) => {
        const btn = document.createElement("button");
        btn.className = "btn " + (state[c.bind_active] === idx ? "active-green" : "");
        btn.textContent = opt;
        btn.onclick = () => {
          state[c.bind_active] = idx;
          state.active_part_lbl = opt.replace(" ", "_");
          renderPage(page);
        };
        grid.appendChild(btn);
      });
      card.append(list, grid);
      break;
    }

    case "note": {
      const p = document.createElement("div");
      p.className = "note-txt";
      p.textContent = c.text;
      card.appendChild(p);
      break;
    }

    case "clock_box": {
      const clk = document.createElement("div");
      clk.className = "clock-big"; clk.id = "live-clock";
      clk.textContent = new Date().toLocaleTimeString("de-DE");
      const btn = document.createElement("button");
      btn.className = "btn active-green"; btn.style.height = "46px";
      btn.textContent = c.text;
      btn.onclick = () => alert("Uhrzeit an Truma CP Plus gesendet!");
      card.append(clk, btn);
      break;
    }

    case "ota_box": {
      const wrap = document.createElement("div");
      wrap.style.cssText = "display:flex; gap:6px; align-items:center; margin-top:4px;";
      wrap.innerHTML = `<input type="password" placeholder="OTA-PIN" style="width:110px; padding:8px; background:#0c0e11; border:1px solid #333; color:#fff; border-radius:4px;"><input type="file" accept=".bin" style="flex:1; font-size:12px; color:#ccc;"><button class="btn active-green" style="height:36px;" onclick="alert('OTA-Upload Simulation')">FLASH</button>`;
      card.appendChild(wrap);
      break;
    }

    case "log_view": {
      const box = document.createElement("div");
      box.className = "log-box";
      box.innerHTML = state.logs.map(l => `<div>${l}</div>`).join("");
      card.appendChild(box);
      break;
    }
  }
}

function shiftTime(hhmm, delta) {
  let [h, m] = hhmm.split(":").map(Number);
  let total = (h * 60 + m + delta + 1440) % 1440;
  return String(Math.floor(total / 60)).padStart(2, "0") + ":" + String(total % 60).padStart(2, "0");
}

function updateClock() {
  const el = document.getElementById("live-clock");
  if (el) el.textContent = new Date().toLocaleTimeString("de-DE");
}

init();


