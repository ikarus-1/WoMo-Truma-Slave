# SPEZIFIKATION: MODULARES 10-ZEILEN-JSON-UI & DATENMODELL (V-03)

**Projekt:** Autarke Wohnmobil-Zentrale (Master & ESP-NOW Slaves)  
**Referenz-Implementierung:** `WoMo-Truma-Slave` (ESP32-S3 / ESPHome) & `WoMo-ESPNow-Slave-Template` (ESP-IDF)  
**Revision:** 01.00 (17.12.2026)

---

## 1. Grundprinzip: Single Source of Truth & 1:1-Spiegelung

* **Deklarative UI statt statischem HTML:** Jeder Slave beschreibt seine gesamte Bedienoberfläche über modulare, schlanke JSON-Bausteine. Statische HTML-Dateien pro Modul (`slave_web_part1.h` bis `part4.h`) entfallen nach Abschluss der Migration vollständig.
* **1:1-Identität zwischen Slave und Master:** Sowohl der lokale Webserver des Slaves (im Wartungs-WLAN oder Havarie-AP `192.168.4.1`) als auch das 7"-Master-Display (`1024×600px`) nutzen **denselben generischen JavaScript-Renderer**.
* **Plug-and-Play für neue Slaves & Nachbauer:** Neue Module (z. B. Licht, Freezer, Wasser) werden ohne Änderung am Master-Code integriert. Der Master lädt beim Öffnen eines Moduls ausschließlich dessen Navigations- und Seiten-JSONs und stellt sie 1:1 dar.

---

## 2. Die 3 JSON-Bereiche jedes Slaves

### Bereich A: Karussell-Navigation (`GET /api/nav` bzw. `<MODUL>:NAV`)
* Definiert den Modultitel und die Liste aller verfügbaren Unterseiten (`tabs`) für das untere Navigations-Dock (`Zone 2`, Höhe `90px`).
* **Blätter-Logik (einheitlich im Slave & Master):** Das Karussell zeigt `HOME`, den Zurück-Pfeil `◄`, **6 sichtbare Modul-Tabs** sowie den Vorwärts-Pfeil `►`. Ein Druck auf `◄` oder `►` blättert seitenweise um **6 Felder** weiter bzw. zurück.
* **Verhalten im Slave:** Steuert direkt das untere Karussell; `HOME` springt auf Index `0` (`HEIZUNG`).
* **Verhalten im Master:** Beim Aufruf eines Slaves (z. B. `TRUMA`) übernimmt das untere Master-Dock **1:1 das Slave-Karussell**. Ein Druck auf `HOME` im Master entlädt das Slave-Modul aus dem Arbeitsspeicher und stellt das 18-Module-Hauptkarussell des Masters wieder her.

### Bereich B: Modulare Seiten-JSONs (`GET /api/page?id=<id>` bzw. `<MODUL>:PAGE;<id>`)
* **Lazy-Loading:** Jede Unterseite ist ein eigenes, kompaktes JSON-Dokument. Es wird immer nur die aktuell angezeigte Seite geladen (kein Heap-Engpass, kleine ESP-NOW-Pakete).
* **Layout der Inhaltsfläche (`Zone 1`, `1020×506px`):**
  * Oben eine durchgehende **Header-Zeile** (links Seitentitel, rechts Status-Badge wie `ONLINE/OFFLINE`, `LIN: VERBUNDEN/GETRENNT`, `NVS-FLASH` oder `REV`).
  * Darunter exakt **2 gleich breite Spalten (`left` und `right`)**.
  * Jede Spalte ist vertikal in exakt **10 Raster-Zeilen (`grid-template-rows: repeat(10, 1fr)`)** unterteilt.
  * Jede Karte definiert ihre Höhe über `span` (`1` bis `10`). Die Summe aller `span`-Werte beträgt in beiden Spalten **immer exakt `10`**, wodurch alle horizontalen Trennlinien zwischen linker und rechter Spalte optisch exakt bündig abschließen.

### Bereich C: Live-Telemetrie (`/ws` & ESP-NOW Status-Push)
* Überträgt ausschließlich kompakte Nutzwerte im normierten `WoMoModulData`-Format (`ist_0..5`, `soll_0..4`, `mode_0..5`, `sw_0..6`, `str_0..3`, `err`, `status_txt`).

---

## 3. Generischer Karten-Baukasten (Renderer-Bausteine)

Jede Kachel in `left` oder `right` verwendet einen dieser universellen Kartentypen:

| Kartentyp (`type`) | Funktion & Darstellung | Typische Höhe (`span`) |
| :--- | :--- | :--- |
| **`ist_value`** | Große Einzel-Istwert-Anzeige mit Titel und Einheit | `4` – `7` |
| **`ist_pair`** | Zwei große Istwerte nebeneinander (z. B. Raum-Ist & Wasser-Ist) | `5` – `6` |
| **`stepper`** | Einstellwert mit `−` / `+` Buttons, Live-Wert und Einheit | `2` – `3` |
| **`soll_set_card`** | Raum-Sollwert (`−`, Wert/`AUS`, `+`, `SET`) inkl. unterem Heizung-Ein/Aus-Button | `5` |
| **`time_pair`** | Zwei Zeit-Stepper nebeneinander (`START` & `STOPP/ENDE` in 15-Min-Schritten) | `7` |
| **`toggle_btn`** | Ein/Aus-Schalter (Grüner Rahmen bei `1`, Grau bei `0`) | `2` – `3` |
| **`toggle_pair`** | Zwei kompakte Ein/Aus-Schalter nebeneinander (z. B. Abwesend & Heiz-Boost) | `2` |
| **`action_btn`** | Einmaliger Auslöse-Button (z. B. Neustart, Telegram-Test, Log löschen) | `2` – `4` |
| **`mode_row`** | Horizontale Auswahlreihe (3 oder 4 Buttons nebeneinander, aktiver Button grün) | `3` – `4` |
| **`mode_grid`** | 2×2 Auswahlraster (z. B. Warmwasser `AUS`, `ECO`, `HIGH`, `BOOST`) | `10` |
| **`badge_pair`** | Zwei feste Status-Badges nebeneinander (z. B. Nacht-Automatik Gebläse & Wasser) | `3` |
| **`status_bar`** | Kompakte Bus- & Statuszeile (links LIN-Punkt/Text, rechts Status-Badge) | `2` |
| **`info_box`** | Mehrzeilige Key-Value Diagnose- oder Systemkarte (inkl. optionalem Statusbalken) | `3` – `6` |
| **`note`** | Hinweistext-Karte mit Titel und Beschreibung | `3` – `4` |
| **`clock_box`** | Große Live-Systemzeit (`HH:MM:SS`) mit Aktions-Button darunter | `10` |
| **`ota_box`** | Geschützter Firmware-Upload (`OTA-PIN` Eingabe + Dateiauswahl + `FLASH`) | `4` |
| **`log_view`** | Scrollbares Monospace-Diagnosefenster für Live-Protokolle (`SYSTEM 4`) | `10` |

---

## 4. Normierte Slot-Belegung für den Truma-Slave (`WoMoModulData`)

Um eine vollständige Trennung zwischen Heizbetrieb, Nachtabsenkung und Zeitschaltuhr zu gewährleisten, gelten für den Truma-Slave folgende feste Slots:

### Messwerte (`ist_0` – `ist_5`)
* `ist_0`: Raum-Ist-Temperatur (`°C`)
* `ist_1`: Wasser-Ist-Temperatur (`°C`)
* `ist_2`: Abweichung Raum Ist/Soll (`K`)
* `ist_3`: Boost-Restzeit (`Min.`)
* `ist_4`: Konfigurierte Boost-Dauer (`Min.`, Default `30`)
* `ist_5`: LIN-Bus Verbindung (`0` = Getrennt/Offline, `1` = Verbunden/Aktiv)

### Sollwerte (`soll_0` – `soll_4`)
* `soll_0`: Raum-Soll-Temperatur (`5.0` – `30.0 °C`)
* `soll_1`: Nachtabsenkung Soll-Temperatur (`5.0` – `30.0 °C`, Default `16.0`)
* `soll_2`: Abwesend-Soll-Temperatur (`5.0` – `30.0 °C`, Default `12.0`)
* `soll_3`: Boost-Soll-Temperatur (`15.0` – `30.0 °C`, Default `30.0`)
* `soll_4`: Timer Raum-Soll-Temperatur (`5.0` – `30.0 °C`, Default `21.0`)

### Betriebsmodi (`mode_0` – `mode_5`)
* `mode_0`: Umluft-Gebläse (`0`=AUS, `1`=ECO, `2`=HIGH, `3`=BOOST)
* `mode_1`: Warmwasser-Betriebsmodus (`0`=AUS, `1`=ECO 40 °C, `2`=HIGH 60 °C, `3`=BOOST 80 °C)
* `mode_2`: Energiequelle (`0`=GAS, `1`=MIX 1, `2`=MIX 2, `3`=EL 1, `4`=EL 2)
* `mode_3`: Nachtabsenkung Gebläse (`0`=OFF, `1`=ECO, `2`=HIGH)
* `mode_4`: Timer Warmwasser-Modus (`0`=OFF, `1`=ECO, `2`=HIGH, `3`=BOOST)
* `mode_5`: Timer Heizmodus / Gebläse (`0`=ECO, `1`=HIGH, `2`=BOOST)

### Schalter (`sw_0` – `sw_6`)
* `sw_0`: Truma Hauptschalter (`0`/`1`)
* `sw_1`: Heizung aktiv (`0`/`1`)
* `sw_2`: Abwesend-Modus aktiv (`0`/`1`)
* `sw_3`: Heiz-Boost aktiv (`0`/`1`)
* `sw_4`: Automatische Nachtabsenkung aktiv (`0`/`1`)
* `sw_5`: LIN-Debug-Log Aufzeichnung aktiv (`0`/`1`)
* `sw_6`: Zeitschaltuhr (Timer) aktiv (`0`/`1`)

### Zeit- & Textfelder (`str_0` – `str_3`, `err`, `status_txt`)
* `str_0`: Nachtabsenkung Startzeit abends (`HH:MM`, Default `22:00`)
* `str_1`: Nachtabsenkung Endzeit morgens (`HH:MM`, Default `08:00`)
* `str_2`: Timer Startzeit (`HH:MM`, Default `07:00`)
* `str_3`: Timer Stoppzeit (`HH:MM`, Default `07:45`)
* `err`: Truma Fehlercode (`0` = Kein Fehler)
* `status_txt`: Betriebsstatus / Fehler-Klartext (z. B. `OK`, `HEIZEN`, `E 517 H`)

---

## 5. Aufbau der 8 Seiten des Truma-Slaves im 10-Zeilen-Raster

### Tab 1: `HEIZUNG` (`id: "heizung"`)
* **Header:** `TRUMA HEIZUNG <Datum/Uhrzeit>` | Rechts: `ONLINE` / `OFFLINE`
* **Linke Spalte (`Σ = 10`):**
  1. `toggle_pair` (`span: 2`): `ABWESEND IST: AUS/EIN` (`sw_2`) & `HEIZ-BOOST IST: AUS/EIN` (`sw_3`)
  2. `ist_pair` (`span: 6`): `AKTUELLE IST-TEMPERATUREN` (`RAUM IST` `ist_0` / `WASSER IST` `ist_1`)
  3. `status_bar` (`span: 2`): Links `LIN: VERBUNDEN/GETRENNT` (`ist_5`), Rechts `STATUS: OK` (`status_txt`)
* **Rechte Spalte (`Σ = 10`):**
  1. `toggle_btn` (`span: 2`): `TRUMA HAUPTSCHALTER IST AUS/EIN` (`sw_0`)
  2. `soll_set_card` (`span: 5`): `RAUM SOLL-TEMPERATUR` (`−`, `soll_0`, `+`, `SET`) + Button `HEIZUNG IST AUS/EIN` (`sw_1`)
  3. `mode_row` (`span: 3`): `UMLUFT-GEBLÄSE (GASBETRIEB)` (`AUS`, `ECO`, `HIGH`, `BOOST` → `mode_0`)

### Tab 2: `WASSER` (`id: "wasser"`)
* **Header:** `TRUMA - WARMWASSER` | Rechts: `LIN: VERBUNDEN/GETRENNT`
* **Linke Spalte (`Σ = 10`):**
  1. `ist_value` (`span: 7`): `WASSERTEMPERATUR AKTUELL` (`ist_1`)
  2. `note` (`span: 3`): `HINWEIS BETRIEBSART` (Info zum Boost-Vorrang und Gasbetrieb)
* **Rechte Spalte (`Σ = 10`):**
  1. `mode_grid` (`span: 10`): `WARMWASSER BETRIEBSMODUS` (2×2 Raster: `AUS`, `ECO (40 °C)`, `HIGH (60 °C)`, `BOOST (80 °C)` → `mode_1`)

### Tab 3: `NACHT` (`id: "nacht"`)
* **Header:** `AUTOM. NACHTABSENKUNG` | Rechts: `NVS-FLASH`
* **Linke Spalte (`Σ = 10`):**
  1. `toggle_btn` (`span: 3`): `NACHTABSENKUNG IST: AUS/EIN` (`sw_4`)
  2. `time_pair` (`span: 7`): `STARTZEIT & ENDZEIT` (`START (ABENDS)` `str_0` & `ENDE (MORGENS)` `str_1`)
* **Rechte Spalte (`Σ = 10`):**
  1. `stepper` (`span: 3`): `NACHT RAUMTEMPERATUR` (`soll_1`)
  2. `badge_pair` (`span: 3`): `NACHT-BETRIEBSART (AUTOMATISCH)` (`GEBLÄSE: ECO` & `WASSER: ECO (40 °C)`)
  3. `note` (`span: 4`): `ABLAUF & WIEDERHERSTELLUNG`

### Tab 4: `TIMER` (`id: "timer"`)
* **Header:** `TRUMA - ZEITSCHALTUHR` | Rechts: `NVS-FLASH`
* **Linke Spalte (`Σ = 10`):**
  1. `toggle_btn` (`span: 3`): `TIMER IST: AUS/EIN` (`sw_6`)
  2. `time_pair` (`span: 7`): `STARTZEIT & STOPPZEIT` (`START` `str_2` & `STOPP` `str_3`)
* **Rechte Spalte (`Σ = 10`):**
  1. `stepper` (`span: 3`): `TIMER RAUMTEMPERATUR` (`soll_4`)
  2. `mode_row` (`span: 3`): `TIMER HEIZMODUS (GEBLÄSE)` (`ECO`, `HIGH`, `BOOST` → `mode_5`)
  3. `mode_row` (`span: 4`): `TIMER WARMWASSER-MODUS` (`OFF`, `ECO`, `HIGH`, `BOOST` → `mode_4`)

### Tab 5: `SYSTEM 1` (`id: "sys1"`)
* **Header:** `SYSTEM 1 - DIAGNOSE` | Rechts: `LIN: VERBUNDEN/GETRENNT`
* **Linke Spalte (`Σ = 10`):**
  1. `info_box` (`span: 4`): `TRUMA FEHLERSTATUS` (Statusbalken + `Operating Status` + `LIN-Bus RX Status`)
  2. `info_box` (`span: 3`): `HARDWARE-KONFIGURATION` (`Ziel-MCU` + `LIN UART1`)
  3. `info_box` (`span: 3`): `WLAN-VERBINDUNG` (`Aktives WLAN` + `IP-Adresse`)
* **Rechte Spalte (`Σ = 10`):**
  1. `clock_box` (`span: 10`): `SYSTEMZEIT (SNTP / EUROPE-BERLIN)` + Button `UHRZEIT JETZT AN CP PLUS SENDEN`

### Tab 6: `SYSTEM 2` (`id: "sys2"`)
* **Header:** `SYSTEM 2 - EINSTELLUNGEN & SYSTEM` | Rechts: `REV <Version>`
* **Linke Spalte (`Σ = 10`):**
  1. `stepper` (`span: 2`): `ABWESENHEITS-TEMPERATUR` (`soll_2`)
  2. `stepper` (`span: 2`): `HEIZ-BOOST TEMPERATUR` (`soll_3`)
  3. `stepper` (`span: 2`): `HEIZ-BOOST DAUER (MINUTEN)` (`ist_4`)
  4. `ota_box` (`span: 4`): `OTA FIRMWARE-UPDATE (.BIN)` (`OTA-PIN` + Dateiauswahl + `FLASH`)
* **Rechte Spalte (`Σ = 10`):**
  1. `action_btn` (`span: 2`): `TELEGRAM ALARM-BOT` (`TELEGRAM SAMMELTEST SENDEN`)
  2. `action_btn` (`span: 2`): `DIAGNOSE / LIN-PROTOKOLL` (Wechselt direkt zu `SYSTEM 4` / schaltet Log ein)
  3. `action_btn` (`span: 2`): `WERKSEINSTELLUNGEN (CONFIG)` (`DEFAULTS AUS CONFIG LADEN`)
  4. `action_btn` (`span: 4`): `SYSTEMSTEUERUNG` (`ESP32-S3 NEUSTART AUSLÖSEN`)

### Tab 7: `SYSTEM 3` (`id: "sys3"`)
* **Header:** `SYSTEM 3 - FUNK & PARTITIONEN` | Rechts: `ESP-NOW`
* **Linke Spalte (`Σ = 10`):**
  1. `info_box` (`span: 5`): `ESP-NOW & KOMMUNIKATION` (Master-Status, Funkkanal, Paket-Statistik)
  2. `info_box` (`span: 5`): `FLASH-PARTITIONEN` (`ota_0` / `ota_1` / `nvs` Status)
* **Rechte Spalte (`Σ = 10`):**
  1. `action_btn` (`span: 3`): `WARTUNGS-WLAN UMSCHALTEN`
  2. `action_btn` (`span: 3`): `BOOT-PARTITION WECHSELN`
  3. `note` (`span: 4`): `SYSTEMHINWEIS` (Sicherheitshinweis zu Funkkanal 1 und Fallback)

### Tab 8: `SYSTEM 4` (`id: "sys4"`)
* **Header:** `SYSTEM 4 - DIAGNOSE & LIN-PROTOKOLL` | Rechts: `LIVE-LOG`
* **Linke Spalte (`Σ = 10`):**
  1. `toggle_btn` (`span: 2`): `LOG-AUFZEICHNUNG: EIN/AUS` (`sw_5`)
  2. `action_btn` (`span: 2`): `LOG-ANZEIGE LÖSCHEN` (`cmd: CLEAR_LOG`)
  3. `info_box` (`span: 6`): `LIN-BUS STATISTIK & FEHLERSPEICHER` (RX-Frames, Fehlerzähler, letzter Fehlercode)
* **Rechte Spalte (`Σ = 10`):**
  1. `log_view` (`span: 10`): `LIVE-PROTOKOLL (LIN-BUS / SYSTEM)` (Scrollbare Monospace-Ausgabe über volle Höhe)
