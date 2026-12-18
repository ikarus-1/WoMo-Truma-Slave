#pragma once
#include <cstring>

namespace truma_pages {

static const char NAV_JSON[] = R"JSON({
  "modul": "TRUMA",
  "titel": "TRUMA HEIZUNG",
  "tabs": [
    { "id": "heizung", "label": "HEIZUNG" },
    { "id": "wasser",  "label": "WASSER" },
    { "id": "nacht",   "label": "NACHT" },
    { "id": "timer",   "label": "TIMER" },
    { "id": "sys1",    "label": "SYSTEM 1" },
    { "id": "sys2",    "label": "SYSTEM 2" },
    { "id": "sys3",    "label": "SYSTEM 3" },
    { "id": "sys4",    "label": "SYSTEM 4" }
  ]
})JSON";

static const char PAGE_HEIZUNG[] = R"JSON({
  "id": "heizung",
  "header": "TRUMA HEIZUNG",
  "badge_bind": "lin_badge",
  "left": [
    {
      "type": "toggle_pair",
      "span": 2,
      "items": [
        { "label": "ABWESEND", "bind": "sw_2", "cmd": "abwesend" },
        { "label": "HEIZ-BOOST", "bind": "sw_3", "cmd": "boost" }
      ]
    },
    {
      "type": "ist_pair",
      "span": 6,
      "title": "AKTUELLE IST-TEMPERATUREN",
      "items": [
        { "label": "RAUM IST", "bind": "ist_0", "unit": "°C" },
        { "label": "WASSER IST", "bind": "ist_1", "unit": "°C" }
      ]
    },
    {
      "type": "status_bar",
      "span": 2,
      "bind_lin": "ist_5",
      "bind_status": "status_txt"
    }
  ],
  "right": [
    {
      "type": "toggle_btn",
      "span": 2,
      "text_on": "TRUMA HAUPTSCHALTER IST EIN",
      "text_off": "TRUMA HAUPTSCHALTER IST AUS",
      "bind": "sw_0",
      "cmd": "main_switch"
    },
    {
      "type": "soll_set_card",
      "span": 5,
      "title": "RAUM SOLL-TEMPERATUR",
      "bind": "soll_0",
      "bind_active": "sw_1",
      "cmd": "room_temp",
      "min": 5,
      "max": 30,
      "step": 0.5
    },
    {
      "type": "mode_row",
      "span": 3,
      "title": "UMLUFT-GEBLÄSE (GASBETRIEB)",
      "bind": "mode_0",
      "cmd": "fan_mode",
      "options": ["AUS", "ECO", "HIGH", "BOOST"]
    }
  ]
})JSON";

static const char PAGE_WASSER[] = R"JSON({
  "id": "wasser",
  "header": "TRUMA - WARMWASSER",
  "badge_bind": "lin_badge",
  "left": [
    {
      "type": "ist_value",
      "span": 7,
      "title": "WASSERTEMPERATUR AKTUELL",
      "bind": "ist_1",
      "unit": "°C",
      "sub": "BOILER IST-TEMPERATUR"
    },
    {
      "type": "note",
      "span": 3,
      "title": "HINWEIS BETRIEBSART",
      "text": "ECO (40 °C) für Handwäsche, HIGH (60 °C) für Duschen. BOOST heizt den Boiler einmalig mit Vorrang auf 80 °C auf."
    }
  ],
  "right": [
    {
      "type": "mode_grid",
      "span": 10,
      "title": "WARMWASSER BETRIEBSMODUS",
      "bind": "mode_1",
      "cmd": "water_mode",
      "options": ["AUS", "ECO (40 °C)", "HIGH (60 °C)", "BOOST (80 °C)"]
    }
  ]
})JSON";

static const char PAGE_NACHT[] = R"JSON({
  "id": "nacht",
  "header": "AUTOM. NACHTABSENKUNG",
  "badge": "NVS-FLASH",
  "left": [
    {
      "type": "toggle_btn",
      "span": 3,
      "text_on": "NACHTABSENKUNG IST: EIN",
      "text_off": "NACHTABSENKUNG IST: AUS",
      "bind": "sw_4",
      "sched": "nacht"
    },
    {
      "type": "time_pair",
      "span": 7,
      "title": "STARTZEIT & ENDZEIT",
      "sched": "nacht",
      "items": [
        { "label": "START (ABENDS)", "bind": "str_0" },
        { "label": "ENDE (MORGENS)", "bind": "str_1" }
      ]
    }
  ],
  "right": [
    {
      "type": "stepper",
      "span": 3,
      "title": "NACHT RAUMTEMPERATUR",
      "bind": "soll_1",
      "sched": "nacht",
      "unit": "°C",
      "min": 5,
      "max": 25,
      "step": 0.5
    },
    {
      "type": "badge_pair",
      "span": 3,
      "title": "NACHT-BETRIEBSART (AUTOMATISCH)",
      "items": ["GEBLÄSE: ECO", "WASSER: ECO (40 °C)"]
    },
    {
      "type": "note",
      "span": 4,
      "title": "ABLAUF & WIEDERHERSTELLUNG",
      "text": "Ab Startzeit wird auf die Nachttemperatur abgesenkt. Ab Endzeit werden automatisch die vorherigen Tagwerte wiederhergestellt."
    }
  ]
})JSON";

static const char PAGE_TIMER[] = R"JSON({
  "id": "timer",
  "header": "TRUMA - ZEITSCHALTUHR",
  "badge": "NVS-FLASH",
  "left": [
    {
      "type": "toggle_btn",
      "span": 3,
      "text_on": "TIMER IST: EIN",
      "text_off": "TIMER IST: AUS",
      "bind": "sw_6",
      "sched": "timer"
    },
    {
      "type": "time_pair",
      "span": 7,
      "title": "STARTZEIT & STOPPZEIT",
      "sched": "timer",
      "items": [
        { "label": "START", "bind": "str_2" },
        { "label": "STOPP", "bind": "str_3" }
      ]
    }
  ],
  "right": [
    {
      "type": "stepper",
      "span": 3,
      "title": "TIMER RAUMTEMPERATUR",
      "bind": "soll_4",
      "sched": "timer",
      "unit": "°C",
      "min": 5,
      "max": 30,
      "step": 0.5
    },
    {
      "type": "mode_row",
      "span": 3,
      "title": "TIMER HEIZMODUS (GEBLÄSE)",
      "bind": "mode_5",
      "sched": "timer",
      "options": ["ECO", "HIGH", "BOOST"]
    },
    {
      "type": "mode_row",
      "span": 4,
      "title": "TIMER WARMWASSER-MODUS",
      "bind": "mode_4",
      "sched": "timer",
      "options": ["OFF", "ECO", "HIGH", "BOOST"]
    }
  ]
})JSON";

static const char PAGE_SYS1[] = R"JSON({
  "id": "sys1",
  "header": "SYSTEM 1 - DIAGNOSE",
  "badge_bind": "lin_badge",
  "left": [
    {
      "type": "info_box",
      "span": 4,
      "title": "TRUMA FEHLERSTATUS",
      "rows": [
        { "k": "Operating Status", "bind": "op_stat" },
        { "k": "Fehlercode", "bind": "err_txt" },
        { "k": "LIN-Bus RX Status", "bind": "lin_rx_txt" }
      ]
    },
    {
      "type": "info_box",
      "span": 3,
      "title": "HARDWARE-KONFIGURATION",
      "rows": [
        { "k": "Ziel-MCU", "val": "ESP32-S3-N16R8" },
        { "k": "LIN UART1", "val": "TX GPIO 18 / RX GPIO 8" }
      ]
    },
    {
      "type": "info_box",
      "span": 3,
      "title": "WLAN-VERBINDUNG",
      "rows": [
        { "k": "Aktives WLAN", "bind": "sys_wifi_name" },
        { "k": "IP-Adresse", "bind": "sys_ip" }
      ]
    }
  ],
  "right": [
    {
      "type": "clock_box",
      "span": 10,
      "title": "SYSTEMZEIT (SNTP / EUROPE-BERLIN)",
      "text": "UHRZEIT JETZT AN CP PLUS SENDEN",
      "cmd": "sync_clock"
    }
  ]
})JSON";

static const char PAGE_SYS2[] = R"JSON({
  "id": "sys2",
  "header": "SYSTEM 2 - EINSTELLUNGEN & SYSTEM",
  "badge_bind": "rev_badge",
  "left": [
    {
      "type": "stepper",
      "span": 2,
      "title": "ABWESENHEITS-TEMPERATUR",
      "bind": "soll_2",
      "cmd": "abw_temp",
      "unit": "°C",
      "min": 5,
      "max": 30,
      "step": 0.5
    },
    {
      "type": "stepper",
      "span": 2,
      "title": "HEIZ-BOOST TEMPERATUR",
      "bind": "soll_3",
      "cmd": "bst_temp",
      "unit": "°C",
      "min": 15,
      "max": 30,
      "step": 0.5
    },
    {
      "type": "stepper",
      "span": 2,
      "title": "HEIZ-BOOST DAUER (MINUTEN)",
      "bind": "ist_4",
      "cmd": "bst_min",
      "unit": "Min.",
      "decimals": 0,
      "min": 5,
      "max": 120,
      "step": 5
    },
    {
      "type": "ota_box",
      "span": 4,
      "title": "OTA FIRMWARE-UPDATE (.BIN)"
    }
  ],
  "right": [
    {
      "type": "action_btn",
      "span": 2,
      "title": "TELEGRAM ALARM-BOT",
      "text": "TELEGRAM SAMMELTEST SENDEN",
      "cmd": "tg_test"
    },
    {
      "type": "action_btn",
      "span": 2,
      "title": "DIAGNOSE / LIN-PROTOKOLL",
      "text": "LIVE-PROTOKOLL ÖFFNEN (SYSTEM 4)",
      "goto": "sys4"
    },
    {
      "type": "action_btn",
      "span": 2,
      "title": "WERKSEINSTELLUNGEN (CONFIG)",
      "text": "DEFAULTS AUS CONFIG LADEN",
      "cmd": "load_defaults",
      "confirm": "Werkseinstellungen wirklich laden?"
    },
    {
      "type": "action_btn",
      "span": 4,
      "title": "SYSTEMSTEUERUNG",
      "text": "ESP32-S3 NEUSTART AUSLÖSEN",
      "cmd": "reboot",
      "danger": true,
      "confirm": "ESP32-S3 jetzt neu starten?"
    }
  ]
})JSON";

static const char PAGE_SYS3[] = R"JSON({
  "id": "sys3",
  "header": "SYSTEM 3 - FUNK & FLASH-PARTITIONEN",
  "badge_bind": "master_badge",
  "left": [
    {
      "type": "note",
      "span": 2,
      "text": ""
    },
    {
      "type": "info_box",
      "span": 4,
      "title": "AKTIVE FUNK- & NETZWERK-STUFE",
      "rows": [
        { "k": "Kaskaden-Stufe:", "val": "WLAN-Station / Havarie-AP" },
        { "k": "WLAN-Netzwerk:", "bind": "sys_wifi_name" },
        { "k": "Aktuelle IP:", "bind": "sys_ip" }
      ]
    },
    {
      "type": "info_action",
      "span": 4,
      "title": "MASTER ↔ SLAVE KOMMUNIKATION",
      "rows": [
        { "k": "ESP-NOW Master:", "bind": "sys_espnow_state" },
        { "k": "Soll-Temp / Hauptschalter:", "bind": "sys_master_vals" }
      ],
      "btn_text": "STATUS AN MASTER SENDEN",
      "cmd": "sync_master"
    }
  ],
  "right": [
    {
      "type": "partition_box",
      "span": 10,
      "title": "FLASH-PARTITIONEN & BOOT-AUSWAHL",
      "bind_active": "active_part",
      "rows": [
        { "k": "Aktiv gebootet:", "bind": "p_act", "color": "green" },
        { "k": "Recovery (factory):", "bind": "p_fac" },
        { "k": "OTA Slot 1 (ota_0):", "bind": "p_ota0" },
        { "k": "OTA Slot 2 (ota_1):", "bind": "p_ota1" }
      ],
      "options": ["RECOVERY", "OTA 0", "OTA 1"]
    }
  ]
})JSON";

static const char PAGE_SYS4[] = R"JSON({
  "id": "sys4",
  "header": "SYSTEM 4 - DIAGNOSE & LIN-PROTOKOLL",
  "badge": "LIVE-LOG",
  "left": [
    {
      "type": "toggle_btn",
      "span": 2,
      "text_on": "LOG-AUFZEICHNUNG: EIN",
      "text_off": "LOG-AUFZEICHNUNG: AUS",
      "bind": "sw_5"
    },
    {
      "type": "action_btn",
      "span": 2,
      "text": "LOG-ANZEIGE LÖSCHEN",
      "cmd": "clear_log"
    },
    {
      "type": "info_box",
      "span": 6,
      "title": "LIN-BUS STATISTIK & FEHLERSPEICHER",
      "rows": [
        { "k": "LIN-Verbindung:", "bind": "lin_rx_txt" },
        { "k": "Baudrate:", "val": "9600 bps (8N2 / LIN 2.x)" },
        { "k": "Aktiver Fehlercode:", "bind": "err_txt" }
      ]
    }
  ],
  "right": [
    {
      "type": "log_view",
      "span": 10,
      "title": "LIVE-PROTOKOLL (LIN-BUS / SYSTEM)"
    }
  ]
})JSON";

inline const char* get_page_json(const char* id) {
  if (!id) return PAGE_HEIZUNG;
  if (strcmp(id, "wasser") == 0) return PAGE_WASSER;
  if (strcmp(id, "nacht")  == 0) return PAGE_NACHT;
  if (strcmp(id, "timer")  == 0) return PAGE_TIMER;
  if (strcmp(id, "sys1")   == 0) return PAGE_SYS1;
  if (strcmp(id, "sys2")   == 0) return PAGE_SYS2;
  if (strcmp(id, "sys3")   == 0) return PAGE_SYS3;
  if (strcmp(id, "sys4")   == 0) return PAGE_SYS4;
  return PAGE_HEIZUNG;
}

} // namespace truma_pages


