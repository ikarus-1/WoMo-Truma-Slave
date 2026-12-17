// ===================================================================================
// Slave_Web_Part4.h - Rev. 02.08.00 (SET-Vorwahl + Debug-Log Button Text)         ===  
// by ikarus-1, alias P.Reinhardt                                                  ===
// ===================================================================================
#ifndef SLAVE_WEB_PART4_H
#define SLAVE_WEB_PART4_H

const char SLAVE_HTML_PART4[] = R"rawliteral(
<script>
    const MODULE_NAMES = ["HEIZUNG", "WASSER", "NACHT", "TIMER", "SYSTEM 1", "SYSTEM 2", "SYSTEM 3"];
    const MODULE_TABS  = ["heizung", "wasser", "nacht", "timer", "system1", "system2", "system3"];
    const CAROUSEL_VISIBLE_TABS = 6;

    let currentTab = "heizung";
    let karussellStartIndex = 0;
    let websocket, heartbeatTimer, watchdogTimer;
    let geladeneSSID = "<!-- INJECT_SSID -->";

    let state = {
        main_sw: false, test_mode: false,
        abw: false, abw_temp: 0, bst: false, bst_temp: 0, bst_min: 0,
        room_soll: 0, last_room_soll: 21.0, energy: 0, water: 0, fan: 0, last_fan: 2,
        n_aktiv: false, n_st_h: 0, n_st_m: 0, n_en_h: 0, n_en_m: 0, n_temp: 0,
        t_aktiv: false, t_st_h: 0, t_st_m: 0, t_sp_h: 0, t_sp_m: 0, t_temp: 0, t_fmode: 0, t_wmode: 0
    };
    let pendingRoomTemp = null;
    let pendingRoomTimer = null;

    function initWebSocket() {
        let proto = (window.location.protocol === "https:") ? "wss://" : "ws://";
        websocket = new WebSocket(proto + window.location.host + "/ws");
        websocket.onopen = () => {
            setOnlineStatus(true);
            websocket.send(JSON.stringify({action: "get_status"}));
            heartbeatTimer = setInterval(() => {
                if (websocket && websocket.readyState === WebSocket.OPEN) {
                    websocket.send(JSON.stringify({action: "ping"}));
                    clearTimeout(watchdogTimer);
                    watchdogTimer = setTimeout(() => setOnlineStatus(false), 1800);
                }
            }, 2000);
        };
        websocket.onclose = () => {
            clearInterval(heartbeatTimer);
            setOnlineStatus(false);
            setTimeout(initWebSocket, 2000);
        };
        websocket.onmessage = (e) => {
            let d = JSON.parse(e.data);
            if (d.status === "pong") { clearTimeout(watchdogTimer); return; }
            updateUI(d);
        };
    }

    function setOnlineStatus(online) {
        let el = document.getElementById("net-ind-1");
        if (el) {
            el.innerText = online ? geladeneSSID : "OFFLINE";
            el.style.color = online ? "#00FF00" : "#FF0000";
        }
        let hb = document.getElementById("h-ws-hb");
        if (hb) {
            hb.style.color = online ? "#00FF00" : "#FF0000";
            hb.style.animation = online ? "hbPulse 1.2s infinite" : "none";
        }
    }
    function updateUI(d) {
        if (d.main_sw !== undefined) {
            state.main_sw = !!d.main_sw;
            let mBtn = document.getElementById("btn-main-switch");
            if (mBtn) {
                mBtn.innerText = state.main_sw ? "TRUMA HAUPTSCHALTER IST EIN" : "TRUMA HAUPTSCHALTER IST AUS";
                mBtn.className = state.main_sw ? "btn-action btn-opt-active" : "btn-action btn-danger";
            }
        }
        if (d.abw !== undefined) {
            state.abw = d.abw;
            let aBtn = document.getElementById("btn-abwesend");
            if (aBtn) {
                aBtn.innerText = d.abw ? "ABWESEND IST: EIN" : "ABWESEND IST: AUS";
                aBtn.className = d.abw ? "btn-action btn-opt-active" : "btn-action";
            }
        }
        if (d.bst !== undefined) {
            state.bst = d.bst;
            let bBtn = document.getElementById("btn-boost");
            if (bBtn) {
                bBtn.innerText = d.bst ? "HEIZ-BOOST IST: EIN" : "HEIZ-BOOST IST: AUS";
                bBtn.className = d.bst ? "btn-action btn-opt-active" : "btn-action";
            }
        }
        if (d.abw_temp !== undefined) {
            state.abw_temp = d.abw_temp;
            let el = document.getElementById("s2-abw-temp");
            if (el) el.innerText = d.abw_temp.toFixed(1) + " °C";
        }
        if (d.bst_temp !== undefined) {
            state.bst_temp = d.bst_temp;
            let el = document.getElementById("s2-bst-temp");
            if (el) el.innerText = d.bst_temp.toFixed(1) + " °C";
        }
        if (d.bst_min !== undefined) {
            state.bst_min = d.bst_min;
            let el = document.getElementById("s2-bst-min");
            if (el) el.innerText = d.bst_min + " Min.";
        }
        if (d.test_mode !== undefined) {
            state.test_mode = d.test_mode;
            let tBtn = document.getElementById("btn-test-mode");
            if (tBtn) {
                tBtn.innerText = d.test_mode ? "DEBUG-LOG ANZEIGE: EIN" : "DEBUG-LOG ANZEIGE: AUS";
                tBtn.className = d.test_mode ? "btn-action btn-opt-active" : "btn-action";
            }
            let dbgBox = document.getElementById("lin-dbg-box");
            if (dbgBox) {
                dbgBox.style.display = d.test_mode ? "block" : "none";
            }
            let s3Btn = document.getElementById("btn-s3-wifi");
            if (s3Btn) {
                s3Btn.innerText = d.test_mode ? "WARTUNGS-WLAN: EIN (AKTIV)" : "WARTUNGS-WLAN: AUS (NUR ESP-NOW)";
                s3Btn.className = d.test_mode ? "btn-action btn-opt-active" : "btn-action";
            }
        }        if (d.sv_rtemp !== undefined && d.sv_rtemp >= 5.0) {
            state.last_room_soll = d.sv_rtemp;
        }
        if (d.r_ist !== undefined) document.getElementById("h-room-ist").innerText = d.r_ist.toFixed(1) + " °C";
        if (d.w_ist !== undefined) {
            document.getElementById("h-water-ist").innerText = d.w_ist.toFixed(1) + " °C";
            document.getElementById("w-water-ist").innerText = d.w_ist.toFixed(1) + " °C";
        }

        if (d.r_soll !== undefined) {
            state.room_soll = d.r_soll;
            if (d.r_soll >= 5.0) {
                state.last_room_soll = d.r_soll;
            }
            if (pendingRoomTemp !== null && Math.abs(d.r_soll - pendingRoomTemp) < 0.1) {
                clearPendingRoomTemp();
            }
            let sollEl = document.getElementById("h-room-soll");
            let toggleBtn = document.getElementById("btn-heizung-toggle");
            if (pendingRoomTemp === null && sollEl) {
                sollEl.style.color = "#FFFFFF";
                if (state.main_sw && d.r_soll >= 5.0) {
                    sollEl.innerText = d.r_soll.toFixed(1) + " °C";
                } else {
                    sollEl.innerText = "AUS";
                }
            }
            if (state.main_sw && d.r_soll >= 5.0) {
                if (toggleBtn) {
                    toggleBtn.innerText = "HEIZUNG IST EIN";
                    toggleBtn.className = "btn-action btn-opt-active";
                }
            } else {
                if (toggleBtn) {
                    toggleBtn.innerText = "HEIZUNG IST AUS (" + state.last_room_soll.toFixed(1) + " °C)";
                    toggleBtn.className = "btn-action btn-danger";
                }
            }
            let s3Sync = document.getElementById("s3-sync-val");
            if (s3Sync) s3Sync.innerText = (state.main_sw ? "EIN" : "AUS") + " / " + d.r_soll.toFixed(1) + " °C";
        }
        if (d.energy !== undefined) { state.energy = d.energy; }
        if (d.water !== undefined)  { state.water = d.water; highlightGroup("wm-", 4, state.main_sw ? d.water : 0); }
        if (d.fan !== undefined) {
            state.fan = d.fan;
            if (d.fan > 0) state.last_fan = d.fan;
            highlightGroup("fm-", 4, state.main_sw ? d.fan : 0);
        }

        if (d.n_aktiv !== undefined) {
            state.n_aktiv = d.n_aktiv;
            state.n_st_h = d.n_st_h; state.n_st_m = d.n_st_m;
            state.n_en_h = d.n_en_h; state.n_en_m = d.n_en_m;
            state.n_temp = d.n_temp;
            let btn = document.getElementById("btn-nacht-toggle");
            btn.innerText = d.n_aktiv ? "NACHTABSENKUNG IST: AKTIV" : "NACHTABSENKUNG IST: AUS";
            btn.className = d.n_aktiv ? "btn-action btn-opt-active" : "btn-action";
            document.getElementById("n-start-val").innerText = String(d.n_st_h).padStart(2,'0') + ":" + String(d.n_st_m).padStart(2,'0');
            document.getElementById("n-ende-val").innerText  = String(d.n_en_h).padStart(2,'0') + ":" + String(d.n_en_m).padStart(2,'0');
            document.getElementById("n-temp-val").innerText  = d.n_temp.toFixed(1) + " °C";
        }
        if (d.t_aktiv !== undefined) {
            state.t_aktiv = d.t_aktiv; state.t_st_h = d.t_st_h; state.t_st_m = d.t_st_m;
            state.t_sp_h = d.t_sp_h; state.t_sp_m = d.t_sp_m; state.t_temp = d.t_temp;
            state.t_fmode = d.t_fmode; state.t_wmode = d.t_wmode;
            let btn = document.getElementById("btn-timer-toggle");
            btn.innerText = d.t_aktiv ? "TIMER IST: AKTIV" : "TIMER IST: AUS";
            btn.className = d.t_aktiv ? "btn-action btn-opt-active" : "btn-action";
            document.getElementById("t-start-val").innerText = String(d.t_st_h).padStart(2,'0') + ":" + String(d.t_st_m).padStart(2,'0');
            document.getElementById("t-stop-val").innerText  = String(d.t_sp_h).padStart(2,'0') + ":" + String(d.t_sp_m).padStart(2,'0');
            document.getElementById("t-temp-val").innerText  = d.t_temp.toFixed(1) + " °C";
            highlightGroup("tfm-", 4, d.t_fmode);
            highlightGroup("twm-", 4, d.t_wmode);
        }
        if (d.lin !== undefined) {
            let txt = d.lin ? "LIN: OK" : "LIN: GETRENNT";
            let col = d.lin ? "#00FF00" : "#FF0000";
            document.getElementById("lin-badge-w").innerText = txt; document.getElementById("lin-badge-w").style.color = col;
            document.getElementById("s1-lin").innerText = txt; document.getElementById("s1-lin").style.color = col;
            document.getElementById("s1-lin-txt").innerText = d.lin ? "Aktiv (Frames empfangen)" : "Kein Signal vom CP Plus";
            let hLin = document.getElementById("h-lin-badge");
            if (hLin) { hLin.innerText = txt; hLin.style.color = col; }
        }
        if (d.err !== undefined) {
            let eb = document.getElementById("s1-err-box");
            eb.innerText = d.err_txt || ("Code " + d.err);
            eb.className = (d.err === 0) ? "err-box err-ok" : "err-box err-bad";
            document.getElementById("s1-op-stat").innerText = d.op_stat || 0;
            let hErr = document.getElementById("h-err-badge");
            if (hErr) {
                hErr.innerText = (d.err === 0) ? "STATUS: OK" : ("FEHLER: E" + d.err + "H");
                hErr.style.color = (d.err === 0) ? "#00FF00" : "#FF0000";
            }
        }
        if (d.ip !== undefined) {
            document.getElementById("s2-ip").innerText = d.ip;
            let s3Ip = document.getElementById("s3-ip");
            if (s3Ip) s3Ip.innerText = d.ip;
            let s3Stage = document.getElementById("s3-stage");
            if (s3Stage) {
                if (d.ip === "192.168.4.1") s3Stage.innerText = "Stufe 3 (Notfall-AP)";
                else if (d.ip && d.ip !== "0.0.0.0") s3Stage.innerText = "Stufe 2 (Heimnetz-WLAN)";
                else s3Stage.innerText = "Stufe 1 (ESP-NOW)";
            }
        }
        if (d.master_ok !== undefined) {
            let mTxt = d.master_ok ? "ONLINE (ESP-NOW AKTIV)" : "OFFLINE (> 30s KEIN SIGNAL)";
            let mCol = d.master_ok ? "#00FF00" : "#FF5555";
            let b3 = document.getElementById("s3-master-badge");
            if (b3) { b3.innerText = d.master_ok ? "MASTER: ONLINE" : "MASTER: OFFLINE"; b3.style.color = mCol; }
            let t3 = document.getElementById("s3-master-txt");
            if (t3) { t3.innerText = mTxt; t3.style.color = mCol; }
        }
        if (d.p_act !== undefined) {
            let elAct = document.getElementById("s3-part-act");
            if (elAct) elAct.innerText = d.p_act.toUpperCase();
            let b0 = document.getElementById("btn-boot-0");
            let b1 = document.getElementById("btn-boot-1");
            let b2 = document.getElementById("btn-boot-2");
            if (b0) b0.className = (d.p_act === "factory") ? "btn-action btn-opt-active" : "btn-action";
            if (b1) b1.className = (d.p_act === "ota_0")   ? "btn-action btn-opt-active" : "btn-action";
            if (b2) b2.className = (d.p_act === "ota_1")   ? "btn-action btn-opt-active" : "btn-action";
        }
        if (d.p_fac !== undefined)  { let el = document.getElementById("s3-part-fac");  if (el) el.innerText = d.p_fac; }
        if (d.p_ota0 !== undefined) { let el = document.getElementById("s3-part-ota0"); if (el) el.innerText = d.p_ota0; }
        if (d.p_ota1 !== undefined) { let el = document.getElementById("s3-part-ota1"); if (el) el.innerText = d.p_ota1; }
    }

    function highlightGroup(prefix, count, activeIdx) {
        for (let i = 0; i < count; i++) {
            let el = document.getElementById(prefix + i);
            if (el) {
                if (i === activeIdx) el.classList.add("btn-opt-active");
                else el.classList.remove("btn-opt-active");
            }
        }
    }

    function fetchStatusFallback() {
        fetch('/api/status')
            .then(r => r.json())
            .then(d => updateUI(d))
            .catch(() => {});
    }

    function postApiJson(obj) {
        fetch('/api/cmd', {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify(obj)
        })
        .then(() => setTimeout(fetchStatusFallback, 250))
        .catch(err => console.error('CMD Fehler:', err));
    }

    function sendCmd(cmd, val) {
        if ((cmd === "water" || cmd === "fan") && val > 0 && !state.main_sw) {
            postApiJson({ action: "cmd", cmd: "main_switch", val: 1 });
        }
        postApiJson({ action: "cmd", cmd: cmd, val: val });
    }
    function toggleMainSwitch() { clearPendingRoomTemp(); sendCmd("main_switch", state.main_sw ? 0 : 1); }
    function toggleAbwesend()   { clearPendingRoomTemp(); sendCmd("abwesend", state.abw ? 0 : 1); }
    function toggleBoost()      { clearPendingRoomTemp(); sendCmd("boost", state.bst ? 0 : 1); }
    function toggleTestMode()   { sendCmd("test_mode", state.test_mode ? 0 : 1); }

    function switchBootPart(idx, label) {
        if (confirm("ESP32-S3 wirklich neu starten und aus '" + label + "' booten?")) {
            sendCmd("boot_part", idx);
        }
    }

    function adjComfort(field, delta) {
        if (field === "abw_temp") state.abw_temp = Math.min(22.0, Math.max(5.0, state.abw_temp + delta));
        if (field === "bst_temp") state.bst_temp = Math.min(30.0, Math.max(18.0, state.bst_temp + delta));
        if (field === "bst_min")  state.bst_min  = Math.min(60, Math.max(5, state.bst_min + delta));
        postApiJson({
            action: "set_comfort",
            abw_temp: state.abw_temp,
            bst_temp: state.bst_temp,
            bst_min: state.bst_min
        });
    }

    function toggleHeizung() {
        clearPendingRoomTemp();
        if (!state.main_sw) {
            sendCmd("main_switch", 1);
            setRoomTemp(state.last_room_soll);
            return;
        }
        if (state.room_soll >= 5.0) {
            state.last_room_soll = state.room_soll;
            if (state.fan > 0) state.last_fan = state.fan;
            setRoomTemp(0);
            setTimeout(() => sendCmd("fan", 0), 80);
        } else {
            setRoomTemp(state.last_room_soll);
        }
    }

    function clearPendingRoomTemp() {
        pendingRoomTemp = null;
        clearTimeout(pendingRoomTimer);
        let setBtn = document.getElementById("btn-room-set");
        let sollEl = document.getElementById("h-room-soll");
        if (setBtn) {
            setBtn.style.backgroundColor = "#181818";
            setBtn.style.borderColor = "#D4D4D4";
            setBtn.style.color = "#FFFFFF";
        }
        if (sollEl) {
            sollEl.style.color = "#FFFFFF";
            sollEl.innerText = (state.main_sw && state.room_soll >= 5.0) ? (state.room_soll.toFixed(1) + " °C") : "AUS";
        }
    }

    function changeRoomTemp(delta) {
        let base = (pendingRoomTemp !== null) ? pendingRoomTemp : ((state.room_soll >= 5.0) ? state.room_soll : state.last_room_soll);
        let next = (pendingRoomTemp === null && state.room_soll < 5.0) ? base : (base + delta);
        if (next < 5.0) next = 5.0;
        if (next > 30.0) next = 30.0;
        pendingRoomTemp = next;

        let sollEl = document.getElementById("h-room-soll");
        let setBtn = document.getElementById("btn-room-set");
        if (sollEl) {
            sollEl.innerText = next.toFixed(1) + " °C *";
            sollEl.style.color = "#FFCC00";
        }
        if (setBtn) {
            setBtn.style.backgroundColor = "#554400";
            setBtn.style.borderColor = "#FFCC00";
            setBtn.style.color = "#FFCC00";
        }
        clearTimeout(pendingRoomTimer);
        pendingRoomTimer = setTimeout(clearPendingRoomTemp, 12000);
    }

    function confirmRoomTemp() {
        if (pendingRoomTemp === null) return;
        let valToSend = pendingRoomTemp;
        state.last_room_soll = valToSend;
        clearPendingRoomTemp();
        let sollEl = document.getElementById("h-room-soll");
        if (sollEl) {
            sollEl.innerText = valToSend.toFixed(1) + " °C";
            sollEl.style.color = "#00CCFF";
        }
        if (!state.main_sw) sendCmd("main_switch", 1);
        setRoomTemp(valToSend);
    }

    function setRoomTemp(val) { sendCmd("room_temp", val); }

    function sendNachtUpdate() {
        postApiJson({
            action: "set_nacht", aktiv: state.n_aktiv,
            st_h: state.n_st_h, st_m: state.n_st_m,
            en_h: state.n_en_h, en_m: state.n_en_m, temp: state.n_temp
        });
    }
    function toggleNacht() { state.n_aktiv = !state.n_aktiv; sendNachtUpdate(); }
    function adjNachtTime(which, deltaMin) {
        let total = (which === "start") ? (state.n_st_h * 60 + state.n_st_m) : (state.n_en_h * 60 + state.n_en_m);
        total = (total + deltaMin + 1440) % 1440;
        if (which === "start") { state.n_st_h = Math.floor(total / 60); state.n_st_m = total % 60; }
        else { state.n_en_h = Math.floor(total / 60); state.n_en_m = total % 60; }
        sendNachtUpdate();
    }
    function adjNachtTemp(delta) {
        state.n_temp = Math.min(25.0, Math.max(5.0, state.n_temp + delta));
        sendNachtUpdate();
    }

    function sendTimerUpdate() {
        postApiJson({
            action: "set_timer", aktiv: state.t_aktiv,
            st_h: state.t_st_h, st_m: state.t_st_m,
            sp_h: state.t_sp_h, sp_m: state.t_sp_m,
            temp: state.t_temp, fmode: state.t_fmode, wmode: state.t_wmode
        });
    }
    function toggleTimer() { state.t_aktiv = !state.t_aktiv; sendTimerUpdate(); }
    function adjTimerTime(which, deltaMin) {
        let total = (which === "start") ? (state.t_st_h * 60 + state.t_st_m) : (state.t_sp_h * 60 + state.t_sp_m);
        total = (total + deltaMin + 1440) % 1440;

        if (which === "start") { state.t_st_h = Math.floor(total / 60); state.t_st_m = total % 60; }
        else { state.t_sp_h = Math.floor(total / 60); state.t_sp_m = total % 60; }
        sendTimerUpdate();
    }
    function adjTimerTemp(delta) {
        state.t_temp = Math.min(30.0, Math.max(5.0, state.t_temp + delta));
        sendTimerUpdate();
    }
    function setTimerFMode(m) { state.t_fmode = m; sendTimerUpdate(); }
    function setTimerWMode(m) { state.t_wmode = m; sendTimerUpdate(); }

    function switchTab(tabId) {
        currentTab = tabId;
        document.querySelectorAll(".view-panel").forEach(p => p.style.display = "none");
        let target = document.getElementById("view-" + tabId);
        if (target) target.style.display = "flex";
        renderCarousel();
    }

    function renderCarousel() {
        let wrapper = document.getElementById("carousel-wrapper");
        wrapper.innerHTML = "";
        for (let i = 0; i < CAROUSEL_VISIBLE_TABS; i++) {
            let idx = karussellStartIndex + i;
            if (idx < MODULE_NAMES.length) {
                let btn = document.createElement("button");
                btn.className = "btn-tab";
                btn.innerText = MODULE_NAMES[idx];
                btn.onclick = () => switchTab(MODULE_TABS[idx]);
                if (MODULE_TABS[idx] === currentTab) btn.classList.add("btn-tab-active");
                wrapper.appendChild(btn);
            }
        }
    }

    function scrollCarousel(dir) {
        if (dir === -1 && karussellStartIndex > 0) {
            karussellStartIndex = Math.max(0, karussellStartIndex - 1);
        } else if (dir === 1 && (karussellStartIndex + CAROUSEL_VISIBLE_TABS) < MODULE_NAMES.length) {
            karussellStartIndex += 1;
        }
        renderCarousel();
    }

    function triggerHomeButton() {
        karussellStartIndex = 0;
        switchTab("heizung");
    }

    function startOtaUpload() {
        let pin = document.getElementById("ota-pin").value.trim();
        let fileInput = document.getElementById("ota-file");
        let titleEl = document.getElementById("ota-title");
        if (pin.length < 4) { alert("Bitte gueltige ADMIN_OTA_PIN eingeben!"); return; }
        if (!fileInput.files || fileInput.files.length === 0) { alert("Bitte eine .bin Firmware-Datei auswaehlen!"); return; }

        let file = fileInput.files[0];
        let xhr = new XMLHttpRequest();
        xhr.open("POST", "/ota", true);
        xhr.setRequestHeader("X-OTA-Pin", pin);

        xhr.upload.onprogress = (e) => {
            if (e.lengthComputable && titleEl) {
                let pct = Math.round((e.loaded / e.total) * 100);
                titleEl.innerText = "OTA UPLOAD: " + pct + " %";
                titleEl.style.color = "#FFFF00";
            }
        };
        xhr.onload = () => {
            if (xhr.status === 200) {
                if (titleEl) { titleEl.innerText = "OTA ERFOLGREICH! NEUSTART..."; titleEl.style.color = "#00FF00"; }
                setTimeout(() => location.reload(), 4000);
            } else {
                if (titleEl) { titleEl.innerText = "OTA FEHLER (" + xhr.status + "): " + xhr.responseText; titleEl.style.color = "#FF0000"; }
            }
        };
        xhr.onerror = () => {
            if (titleEl) { titleEl.innerText = "OTA VERBINDUNGSFEHLER!"; titleEl.style.color = "#FF0000"; }
        };
        xhr.send(file);
    }

    window.addEventListener("load", () => {
        renderCarousel();
        initWebSocket();
        setInterval(() => {
            let el = document.getElementById("s1-clock");
            if (el) el.innerText = new Date().toLocaleTimeString("de-DE");
        }, 1000);
    });
</script>
</body>
</html>
)rawliteral";

#endif // SLAVE_WEB_PART4_H



