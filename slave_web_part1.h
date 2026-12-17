// ===================================================================================
// Slave_Web_Part1.h - Rev. 02.02.00 (mit SET-Button fuer Raum-Solltemperatur)     ===  
// by ikarus-1, alias P.Reinhardt                                                  ===
// ===================================================================================
#ifndef SLAVE_WEB_PART1_H
#define SLAVE_WEB_PART1_H

const char SLAVE_HTML_PART1[] = R"rawliteral(
<!DOCTYPE html>
<html lang="de">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0, user-scalable=no">
    <title>WoMo-Truma-Slave</title>
    <style>
        * { box-sizing: border-box; margin: 0; padding: 0; user-select: none; }
        body { background-color: #000000; color: #FFFFFF; font-family: sans-serif; display: flex; justify-content: center; align-items: center; min-height: 100vh; }

        /* 1024x600 QUERFORMAT VIEWPORT (IDENTISCH FÜR DISPLAY, IPAD/IPHONE & SLAVE) */
        #viewport { width: 1024px; height: 600px; background-color: #000000; position: relative; overflow: hidden; border: 2px solid #D4D4D4; }
        #zone1-viewport { position: absolute; top: 0px; left: 0px; width: 1020px; height: 506px; background-color: #000000; overflow: hidden; }
        .view-panel { display: none; width: 1020px; height: 506px; position: absolute; top: 0; left: 0; background: #000000; padding: 10px 14px; flex-direction: column; }

        .status-header { height: 42px; display: flex; justify-content: space-between; align-items: center; border-bottom: 1px solid #D4D4D4; padding-bottom: 4px; margin-bottom: 8px; flex-shrink: 0; }
        .header-title { font-size: 18px; font-weight: bold; color: #FFFFFF; letter-spacing: 0.5px; }
        .net-status { font-size: 14px; color: #00FF00; font-weight: bold; }

        /* 2-SPALTEN-GRID IN ZONE 1 */
        .cols-2 { display: grid; grid-template-columns: 1fr 1fr; gap: 12px; flex-grow: 1; height: 436px; }
        .col-box { display: flex; flex-direction: column; justify-content: flex-start; gap: 10px; height: 100%; }

        .card { background-color: #000000; border: 1px solid #D4D4D4; padding: 10px 12px; }
        .card-top { height: 96px; display: flex; flex-direction: column; justify-content: center; flex-shrink: 0; }
        .card-grow { flex-grow: 1; display: flex; flex-direction: column; justify-content: center; }
        .card-title { font-size: 12px; color: #D4D4D4; font-weight: bold; border-bottom: 1px solid #444444; padding-bottom: 4px; margin-bottom: 8px; text-transform: uppercase; }

        .xl-row { display: flex; justify-content: space-around; align-items: center; padding: 6px 0; }
        .xl-box { text-align: center; }
        .xl-label { font-size: 12px; color: #D4D4D4; margin-bottom: 4px; text-transform: uppercase; }
        .xl-val { font-size: 40px; font-weight: bold; color: #FFFFFF; }

        .stepper-row { display: flex; justify-content: space-between; align-items: center; margin-top: 4px; }
        .btn-step { width: 95px; height: 58px; background-color: #222222; color: #FFFFFF; border: 1px solid #D4D4D4; font-size: 26px; font-weight: bold; cursor: pointer; }
        .btn-step:active { background-color: #FFFFFF; color: #000000; }
        .step-val { font-size: 30px; font-weight: bold; color: #FFFFFF; text-align: center; flex-grow: 1; }

        .btn-grid-2 { display: grid; grid-template-columns: repeat(2, 1fr); gap: 10px; }
        .btn-grid-3 { display: grid; grid-template-columns: repeat(3, 1fr); gap: 8px; }
        .btn-grid-4 { display: grid; grid-template-columns: repeat(4, 1fr); gap: 8px; }

        .btn-opt { height: 58px; background-color: #181818; color: #FFFFFF; border: 1px solid #D4D4D4; font-size: 15px; font-weight: bold; cursor: pointer; }
        .btn-opt:active { background-color: #FFFFFF; color: #000000; }
        .btn-opt-active { background-color: #005500 !important; border: 2px solid #00FF00 !important; color: #FFFFFF !important; }
        .btn-danger { background-color: #440000; border-color: #FF4444; }
        .btn-action { width: 100%; height: 54px; background-color: #222222; color: #FFFFFF; border: 1px solid #D4D4D4; font-size: 15px; font-weight: bold; cursor: pointer; }
        .btn-action:active { background-color: #FFFFFF; color: #000000; }

        .info-line { display: flex; justify-content: space-between; font-size: 14px; padding: 7px 0; border-bottom: 1px solid #222222; }
        .err-box { padding: 12px; border: 1px solid #D4D4D4; font-size: 15px; font-weight: bold; text-align: center; }
        .err-ok { background-color: #003300; color: #00FF00; border-color: #00FF00; }
        .err-bad { background-color: #550000; color: #FFFFFF; border-color: #FF0000; }

        @keyframes hbPulse { 0%, 100% { opacity: 1.0; } 50% { opacity: 0.15; } }
        .hb-dot { color: #00FF00; font-size: 18px; margin-right: 6px; animation: hbPulse 1.2s infinite; }

        /* ZONE 2: NAV-DOCK MIT ERWEITERBAREM KARUSSELL (6 KACHELN SICHTBAR, BEREIT FÜR 13+) */
        #zone2 { position: absolute; top: 508px; left: 0px; width: 1020px; height: 88px; background-color: #000000; display: flex; align-items: center; border-top: 2px solid #D4D4D4; padding: 0 4px; z-index: 200; overflow: hidden; }
        .btn { height: 74px; background-color: #222222; color: #FFFFFF; border: 1px solid #D4D4D4; font-size: 13px; font-weight: bold; display: flex; justify-content: center; align-items: center; cursor: pointer; }
        .btn:active { background-color: #FFFFFF; color: #000000; }
        .btn-home { width: 110px; background-color: #444444; margin-right: 4px; flex-shrink: 0; }
        .btn-pfeil { width: 52px; flex-shrink: 0; font-size: 16px; }
        .carousel-container { width: 786px; height: 74px; display: flex; gap: 4px; overflow: hidden; margin: 0 4px; }
        .btn-tab { width: 127px; height: 74px; flex-shrink: 0; background-color: #222222; color: #FFFFFF; border: 1px solid #D4D4D4; font-size: 13px; font-weight: bold; display: flex; justify-content: center; align-items: center; text-align: center; padding: 4px; cursor: pointer; }
        .btn-tab-active { border-bottom: 4px solid #00FF00 !important; background-color: #111111; }
    </style>
</head>
<body>
<div id="viewport">
    <div id="zone1-viewport">

        <!-- SEITE 1: HEIZUNG (2-SPALTEN QUERFORMAT - BÜNDIGE KOPFZEILE 102px) -->
        <div id="view-heizung" class="view-panel" style="display: flex;">
            <div class="status-header">
                <span class="header-title"><!-- INJECT_TITLE --></span>
                <span class="net-status" id="net-ind-1">VERBINDET...</span>
            </div>
            <div class="cols-2">
                <!-- LINKE SPALTE: ABWESEND / BOOST (102px), IST-WERTE & BUS-STATUS -->
                <div class="col-box">
                    <div class="card card-top">
                        <div class="btn-grid-2">
                            <button class="btn-action" id="btn-abwesend" style="height:66px; font-size:14px;" onclick="toggleAbwesend()">ABWESEND: AUS</button>
                            <button class="btn-action" id="btn-boost" style="height:66px; font-size:14px;" onclick="toggleBoost()">HEIZ-BOOST: AUS</button>
                        </div>
                    </div>
                    <div class="card card-grow">
                        <div class="card-title">AKTUELLE IST-TEMPERATUREN</div>
                        <div class="xl-row">
                            <div class="xl-box"><div class="xl-label">RAUM IST</div><div class="xl-val" id="h-room-ist">--.- &deg;C</div></div>
                            <div class="xl-box"><div class="xl-label">WASSER IST</div><div class="xl-val" id="h-water-ist">--.- &deg;C</div></div>
                        </div>
                    </div>
                    <div class="card" style="height:52px; padding:10px 12px; display:flex; justify-content:space-between; align-items:center; font-size:14px; font-weight:bold;">
                        <span>
                            <span id="h-ws-hb" class="hb-dot">&#9679;</span>
                            <span id="h-lin-badge" style="color:#FF0000;">LIN: GETRENNT</span>
                        </span>
                        <span id="h-err-badge" style="color:#00FF00;">STATUS: OK</span>
                    </div>
                </div>

                <!-- RECHTE SPALTE: HAUPTSCHALTER (102px), SOLL-TEMPERATUR & GEBLÄSE -->
                <div class="col-box">
                    <div class="card card-top">
                        <button class="btn-action btn-danger" id="btn-main-switch" style="height:66px;" onclick="toggleMainSwitch()">TRUMA HAUPTSCHALTER: AUS</button>
                    </div>
                    <div class="card card-grow">
                        <div class="card-title">RAUM SOLL-TEMPERATUR</div>
                        <div class="stepper-row" style="gap:6px;">
                            <button class="btn-step" style="width:74px; height:50px;" onclick="changeRoomTemp(-1.0)">&minus;</button>
                            <div class="step-val" style="font-size:28px;" id="h-room-soll">AUS</div>
                            <button class="btn-step" style="width:74px; height:50px;" onclick="changeRoomTemp(1.0)">+</button>
                            <button class="btn-step" id="btn-room-set" style="width:78px; height:50px; font-size:18px; background:#181818;" onclick="confirmRoomTemp()">SET</button>
                        </div>
                        <button class="btn-action btn-danger" id="btn-heizung-toggle" style="height:46px; margin-top:10px;" onclick="toggleHeizung()">HEIZUNG IST AUS</button>
                    </div>
                    <div class="card" style="height:104px;">
                        <div class="card-title">UMLUFT-GEBL&Auml;SE (GASBETRIEB)</div>
                        <div class="btn-grid-4">
                            <button class="btn-opt" style="height:50px;" id="fm-0" onclick="sendCmd('fan',0)">AUS</button>
                            <button class="btn-opt" style="height:50px;" id="fm-1" onclick="sendCmd('fan',1)">ECO</button>
                            <button class="btn-opt" style="height:50px;" id="fm-2" onclick="sendCmd('fan',2)">HIGH</button>
                            <button class="btn-opt" style="height:50px;" id="fm-3" onclick="sendCmd('fan',3)">BOOST</button>
                        </div>
                    </div>
                </div>
            </div>
        </div>

        <!-- SEITE 2: WASSER (2-SPALTEN QUERFORMAT) -->
        <div id="view-wasser" class="view-panel">
            <div class="status-header">
                <span class="header-title">TRUMA - WARMWASSER</span>
                <span class="net-status" id="lin-badge-w">LIN: --</span>
            </div>
            <div class="cols-2">
                <!-- LINKE SPALTE: WASSERTEMPERATUR & HINWEIS -->
                <div class="col-box">
                    <div class="card card-grow">
                        <div class="card-title">WASSERTEMPERATUR AKTUELL</div>
                        <div class="xl-row">
                            <div class="xl-box"><div class="xl-val" style="font-size:48px;" id="w-water-ist">--.- &deg;C</div></div>
                        </div>
                    </div>
                    <div class="card">
                        <div class="card-title">HINWEIS BETRIEBSART</div>
                        <p style="font-size:14px; color:#D4D4D4; line-height:1.45;">
                            Im Modus <b>BOOST</b> wird das Wasser vorrangig aufgeheizt (Raumheizung pausiert bis zu 40 Min.). Betrieb erfolgt im Gasmodus.
                        </p>
                    </div>
                </div>

                <!-- RECHTE SPALTE: 4 BETRIEBSMODI -->
                <div class="col-box">
                    <div class="card card-grow">
                        <div class="card-title">WARMWASSER BETRIEBSMODUS</div>
                        <div class="btn-grid-2" style="gap:12px;">
                            <button class="btn-opt" style="height:125px; font-size:18px;" id="wm-0" onclick="sendCmd('water',0)">AUS</button>
                            <button class="btn-opt" style="height:125px; font-size:18px;" id="wm-1" onclick="sendCmd('water',1)">ECO<br>(40 &deg;C)</button>
                            <button class="btn-opt" style="height:125px; font-size:18px;" id="wm-2" onclick="sendCmd('water',2)">HIGH<br>(60 &deg;C)</button>
                            <button class="btn-opt" style="height:125px; font-size:18px;" id="wm-3" onclick="sendCmd('water',3)">BOOST<br>(80 &deg;C)</button>
                        </div>
                    </div>
                </div>
            </div>
        </div>
)rawliteral";

#endif // SLAVE_WEB_PART1_H



