// ===================================================================================
// Slave_Web_Part3.h - Rev. 02.08.00 (ESP32-S3 + Debug-Log Switch + SYSTEM 3 MultiBoot)
// by ikarus-1, alias P.Reinhardt                                                  ===
// ===================================================================================
#ifndef SLAVE_WEB_PART3_H
#define SLAVE_WEB_PART3_H

const char SLAVE_HTML_PART3[] = R"rawliteral(
        <!-- SEITE 5: SYSTEM 1 (DIAGNOSE, HARDWARE, WLAN & ZEIT) -->
        <div id="view-system1" class="view-panel">
            <div class="status-header">
                <span class="header-title">SYSTEM 1 - DIAGNOSE</span>
                <span class="net-status" id="s1-lin">LIN: --</span>
            </div>
            <div class="cols-2">
                <div class="col-box">
                    <div class="card">
                        <div class="card-title">TRUMA FEHLERSTATUS</div>
                        <div class="err-box err-ok" id="s1-err-box">Kein Fehler (Code 0)</div>
                        <div class="info-line" style="margin-top:6px;"><span>Operating Status:</span><span id="s1-op-stat">0</span></div>
                        <div class="info-line" style="border-bottom:none;"><span>LIN-Bus RX Status:</span><span id="s1-lin-txt">Warte auf CP Plus...</span></div>
                    </div>
                    <div class="card">
                        <div class="card-title">HARDWARE-KONFIGURATION</div>
                        <div class="info-line"><span>Ziel-MCU:</span><span>ESP32-S3 (16MB / 8MB PSRAM)</span></div>
                        <div class="info-line" style="border-bottom:none;"><span>LIN UART1:</span><span>RX: GPIO 8 | TX: GPIO 18 (8N2)</span></div>
                    </div>
                    <div class="card card-grow">
                        <div class="card-title">WLAN-VERBINDUNG</div>
                        <div class="info-line"><span>Aktives WLAN:</span><span id="s2-ssid"><!-- INJECT_SSID --></span></div>
                        <div class="info-line" style="border-bottom:none;"><span>IP-Adresse:</span><span id="s2-ip">--.--.--.--</span></div>
                    </div>
                </div>

                <div class="col-box">
                    <div class="card card-grow">
                        <div class="card-title">SYSTEMZEIT (SNTP / EUROPE-BERLIN)</div>
                        <div class="xl-val" style="font-size:44px; text-align:center; padding:16px 0;" id="s1-clock">--:--:--</div>
                        <button class="btn-action" style="height:58px;" onclick="sendCmd('sync_clock',1)">UHRZEIT JETZT AN CP PLUS SENDEN</button>
                    </div>
                </div>
            </div>
        </div>

        <!-- SEITE 6: SYSTEM 2 (OBERE 3 ZEILEN EXAKT GLEICH HOCH, UNTERE ZEILE REST-HÖHE) -->
        <div id="view-system2" class="view-panel">
            <div class="status-header">
                <span class="header-title">SYSTEM 2 - EINSTELLUNGEN &amp; SYSTEM</span>
                <span class="net-status">REV 02.08-S3</span>
            </div>
            <div class="cols-2">
                <div class="col-box">
                    <div class="card" style="height:84px; flex:none; justify-content:space-between;">
                        <div class="card-title">ABWESENHEITS-TEMPERATUR</div>
                        <div class="stepper-row">
                            <button class="btn-step" style="height:40px;" onclick="adjComfort('abw_temp',-1.0)">&minus;</button>
                            <div class="step-val" style="font-size:22px;" id="s2-abw-temp">--.- &deg;C</div>
                            <button class="btn-step" style="height:40px;" onclick="adjComfort('abw_temp',1.0)">+</button>
                        </div>
                    </div>
                    <div class="card" style="height:84px; flex:none; justify-content:space-between;">
                        <div class="card-title">HEIZ-BOOST TEMPERATUR</div>
                        <div class="stepper-row">
                            <button class="btn-step" style="height:40px;" onclick="adjComfort('bst_temp',-1.0)">&minus;</button>
                            <div class="step-val" style="font-size:22px;" id="s2-bst-temp">--.- &deg;C</div>
                            <button class="btn-step" style="height:40px;" onclick="adjComfort('bst_temp',1.0)">+</button>
                        </div>
                    </div>
                    <div class="card" style="height:84px; flex:none; justify-content:space-between;">
                        <div class="card-title">HEIZ-BOOST DAUER (MINUTEN)</div>
                        <div class="stepper-row">
                            <button class="btn-step" style="height:40px;" onclick="adjComfort('bst_min',-5)">&minus;</button>
                            <div class="step-val" style="font-size:22px;" id="s2-bst-min">-- Min.</div>
                            <button class="btn-step" style="height:40px;" onclick="adjComfort('bst_min',5)">+</button>
                        </div>
                    </div>
                    <div class="card card-grow" style="justify-content:space-between;">
                        <div class="card-title" id="ota-title">OTA FIRMWARE-UPDATE (.BIN)</div>
                        <div style="display:flex; gap:6px; align-items:center;">
                            <input type="password" id="ota-pin" maxlength="6" placeholder="OTA-PIN" style="width:92px; height:42px; background:#000; color:#FFF; border:1px solid #D4D4D4; border-radius:4px; text-align:center; font-size:15px;">
                            <input type="file" id="ota-file" accept=".bin" style="flex:1; color:#D4D4D4; font-size:12px;">
                            <button class="btn-action" style="width:95px; height:42px; font-size:14px;" onclick="startOtaUpload()">FLASH</button>
                        </div>
                    </div>
                </div>

                <div class="col-box">
                    <div class="card" style="height:84px; flex:none; justify-content:space-between;">
                        <div class="card-title">TELEGRAM ALARM-BOT</div>
                        <button class="btn-action" style="height:40px;" onclick="sendCmd('tg_test',1)">TELEGRAM SAMMELTEST SENDEN</button>
                    </div>
                    <div class="card" style="height:84px; flex:none; justify-content:space-between;">
                        <div class="card-title">DIAGNOSE / LIN-PROTOKOLL</div>
                        <button class="btn-action" id="btn-test-mode" style="height:40px;" onclick="toggleTestMode()">DEBUG-LOG ANZEIGE: AUS</button>
                    </div>
                    <div class="card" style="height:84px; flex:none; justify-content:space-between;">
                        <div class="card-title">WERKSEINSTELLUNGEN (CONFIG)</div>
                        <button class="btn-action" style="height:40px;" onclick="if(confirm('Alle Werte auf Standardwerte der Config zuruecksetzen?')) sendCmd('reset_defaults',1)">DEFAULTS AUS CONFIG LADEN</button>
                    </div>
                    <div class="card card-grow" style="justify-content:space-between;">
                        <div class="card-title">SYSTEMSTEUERUNG</div>
                        <button class="btn-action btn-danger" style="height:42px;" onclick="if(confirm('ESP32-S3 wirklich neu starten?')) sendCmd('reboot',1)">ESP32-S3 NEUSTART AUSL&Ouml;SEN</button>
                    </div>
                </div>
            </div>
        </div>

        <!-- SEITE 7: SYSTEM 3 (FUNK-KASKADE & FLASH-PARTITIONEN) -->
        <div id="view-system3" class="view-panel">
            <div class="status-header">
                <span class="header-title">SYSTEM 3 - FUNK &amp; FLASH-PARTITIONEN</span>
                <span class="net-status" id="s3-master-badge">MASTER: --</span>
            </div>
            <div class="cols-2">
                <div class="col-box">
                    <div class="card" style="height:94px; flex:none;"></div>
                    <div class="card">
                        <div class="card-title">AKTIVE FUNK- &amp; NETZWERK-STUFE</div>
                        <div class="info-line"><span>Kaskaden-Stufe:</span><span id="s3-stage">Stufe 1 (ESP-NOW)</span></div>
                        <div class="info-line"><span>WLAN-Netzwerk:</span><span id="s3-ssid"><!-- INJECT_SSID --></span></div>
                        <div class="info-line" style="border-bottom:none;"><span>Aktuelle IP:</span><span id="s3-ip">--.--.--.--</span></div>
                    </div>
                    <div class="card card-grow">
                        <div class="card-title">MASTER &harr; SLAVE KOMMUNIKATION</div>
                        <div class="info-line"><span>ESP-NOW Master:</span><span id="s3-master-txt">Pruefe...</span></div>
                        <div class="info-line"><span>Soll-Temp / Hauptschalter:</span><span id="s3-sync-val">--</span></div>
                        <button class="btn-action" style="height:40px; margin-top:6px;" onclick="sendCmd('sync_master',1)">STATUS AN MASTER SENDEN</button>
                    </div>
                </div>

                <div class="col-box">
                    <div class="card card-grow" style="justify-content:space-between;">
                        <div class="card-title">FLASH-PARTITIONEN &amp; BOOT-AUSWAHL</div>
                        <div>
                            <div class="info-line"><span>Aktiv gebootet:</span><span id="s3-part-act" style="color:#00FF00; font-weight:bold;">--</span></div>
                            <div class="info-line"><span>Recovery (factory):</span><span id="s3-part-fac">--</span></div>
                            <div class="info-line"><span>OTA Slot 1 (ota_0):</span><span id="s3-part-ota0">--</span></div>
                            <div class="info-line" style="border-bottom:none;"><span>OTA Slot 2 (ota_1):</span><span id="s3-part-ota1">--</span></div>
                        </div>
                        <div style="display:flex; gap:6px; margin-top:8px;">
                            <button class="btn-action" id="btn-boot-0" style="height:44px; font-size:13px;" onclick="switchBootPart(0, 'Recovery (factory)')">RECOVERY</button>
                            <button class="btn-action" id="btn-boot-1" style="height:44px; font-size:13px;" onclick="switchBootPart(1, 'OTA 0 (ota_0)')">OTA 0</button>
                            <button class="btn-action" id="btn-boot-2" style="height:44px; font-size:13px;" onclick="switchBootPart(2, 'OTA 1 (ota_1)')">OTA 1</button>
                        </div>
                    </div>
                </div>
            </div>
        </div>

    </div><!-- Ende zone1-viewport -->

    <!-- ZONE 2: NAV-DOCK (1024x600 QUERFORMAT MIT ERWEITERBAREM KARUSSELL) -->
    <div id="zone2">
        <button class="btn btn-home" onclick="triggerHomeButton()">HOME</button>
        <button class="btn btn-pfeil" onclick="scrollCarousel(-1)">&#9664;</button>
        <div class="carousel-container" id="carousel-wrapper"></div>
        <button class="btn btn-pfeil" onclick="scrollCarousel(1)">&#9654;</button>
    </div>
</div>
)rawliteral";

#endif // SLAVE_WEB_PART3_H



