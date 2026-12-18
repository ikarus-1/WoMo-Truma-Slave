#pragma once

#include "esphome.h"
#include "esphome/components/json/json_util.h"
#include "esp_wifi.h"
#include "esp_now.h"
#include "esp_mac.h"
#include "esp_random.h"
#include "esp_http_server.h"
#include "esp_ota_ops.h"
#include "esp_system.h"
#include "nvs.h"
#include "mbedtls/sha256.h"
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <sys/time.h>

#include "secrets.h"
#include "slave_web_html.h"
#include "truma_pages.h"
#include "slave_web_json.h"

namespace truma_bridge {

static const char* TAG = "TrumaBridge";
static const char* SLAVE_REV = "02.11.00";
static const uint8_t BROADCAST_MAC[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

struct __attribute__((packed)) TimeSyncPayload {
    uint32_t timestamp;
    uint8_t  stunde;
    uint8_t  minute;
    uint8_t  sekunde;
    uint8_t  tag;
    uint8_t  monat;
    uint16_t jahr;
    uint8_t  wochentag;
};

static bool espnow_ready = false;
static bool master_paired = false;
static bool master_online = false;
static uint8_t master_mac[6] = {0};
static unsigned long last_master_rx_ms = 0;
static unsigned long last_telemetry_ms = 0;
static unsigned long last_pair_req_ms = 0;

static char node_tag[20] = "TRUMA";
static char current_nonce[17] = {0};

static httpd_handle_t ws_server = nullptr;
static int ws_client_fd = -1;

// UI-Konfigurationswerte & Wiederherstellung
static bool ui_away_mode = false;
static bool ui_boost_mode = false;
static bool ui_nacht_active_now = false;
static bool ui_timer_active_now = false;
static float ui_abw_temp = 12.0f;
static float ui_bst_temp = 30.0f;
static int ui_bst_min = 30;
static unsigned long ui_boost_until_ms = 0;

static bool ui_restore_main_sw = true;
static float ui_restore_room_temp = 21.0f;
static int ui_restore_fan_mode = 1;
static int ui_restore_water_mode = 0;
static int last_schedule_checked_min = -1;

static std::string ui_debug_log = "Bereit - Truma V-04 Slave aktiv...";

inline void log_lin_debug(const char* tag, const char* detail) {
    time_t now = ::time(nullptr);
    struct tm t_info;
    localtime_r(&now, &t_info);
    char line[160];
    snprintf(line, sizeof(line), "[%02d:%02d:%02d] %s: %s",
             t_info.tm_hour, t_info.tm_min, t_info.tm_sec, tag, detail);
    ESP_LOGI(TAG, "%s", line);

    std::string combined = std::string(line) + "\n" + ui_debug_log;
    size_t pos = 0;
    int lines = 0;
    while ((pos = combined.find('\n', pos)) != std::string::npos) {
        lines++;
        if (lines >= 160) {
            combined = combined.substr(0, pos);
            break;
        }
        pos++;
    }
    ui_debug_log = combined;
}

inline void detect_node_identity() {
    uint8_t my_mac[6] = {0};
    esp_read_mac(my_mac, ESP_MAC_WIFI_STA);
    const uint8_t test_mac[6] = {0xEC, 0xE3, 0x34, 0xB2, 0xCF, 0xE4};
    if (memcmp(my_mac, test_mac, 6) == 0) {
        strcpy(node_tag, "Test-TRUMA");
    } else {
        strcpy(node_tag, "TRUMA");
    }
}

inline void load_pairing_nvs() {
    nvs_handle_t h;
    if (nvs_open("truma_pair", NVS_READONLY, &h) == ESP_OK) {
        uint8_t paired = 0;
        size_t mac_len = 6;
        if (nvs_get_u8(h, "paired", &paired) == ESP_OK && paired == 1 &&
            nvs_get_blob(h, "master_mac", master_mac, &mac_len) == ESP_OK && mac_len == 6) {
            master_paired = true;
        }
        nvs_close(h);
    }
}

inline void save_pairing_nvs(const uint8_t* mac) {
    memcpy(master_mac, mac, 6);
    master_paired = true;
    nvs_handle_t h;
    if (nvs_open("truma_pair", NVS_READWRITE, &h) == ESP_OK) {
        nvs_set_u8(h, "paired", 1);
        nvs_set_blob(h, "master_mac", master_mac, 6);
        nvs_commit(h);
        nvs_close(h);
    }
}

inline void clear_pairing_nvs() {
    master_paired = false;
    master_online = false;
    memset(master_mac, 0, 6);
    nvs_handle_t h;
    if (nvs_open("truma_pair", NVS_READWRITE, &h) == ESP_OK) {
        nvs_erase_all(h);
        nvs_commit(h);
        nvs_close(h);
    }
    log_lin_debug("PAIR", "Master-Kopplung geloest -> sende PAIR_REQ");
}

inline bool verify_pair_ack(const char* rx_hash) {
    if (strlen(current_nonce) == 0 || !rx_hash || strlen(rx_hash) < 64) return false;
    std::string input = std::string(SECRET_ADMIN_OTA_PIN) + std::string(current_nonce);
    uint8_t digest[32];
    mbedtls_sha256((const unsigned char*)input.c_str(), input.size(), digest, 0);
    char expected[65];
    for (int i = 0; i < 32; i++) snprintf(expected + (i * 2), 3, "%02x", digest[i]);
    expected[64] = '\0';
    return (strncasecmp(expected, rx_hash, 64) == 0);
}

inline void send_espnow_raw(const char* text, bool force_bcast = false) {
    if (!espnow_ready) return;
    const uint8_t* dest = (!force_bcast && master_paired) ? master_mac : BROADCAST_MAC;
    esp_now_send(dest, (const uint8_t*)text, strlen(text) + 1);
}






inline void send_manifest_chunks() {
    if (!espnow_ready || !master_paired) return;
    char manifest[2600];
    int total_len = snprintf(manifest, sizeof(manifest),
        "{\"tag\":\"%s\",\"name\":\"Truma Heizung\",\"rev\":\"%s\",\"hw\":\"ESP32-S3\",\"host\":\"womo-slave-s3.local\","
        "\"pages\":["
          "{\"id\":\"heizung\",\"t\":\"HEIZUNG\",\"l\":["
            "{\"type\":\"sw_row\",\"ids\":[1,2]},"
            "{\"type\":\"ist_pair\",\"ids\":[0,1],\"l\":\"AKTUELLE IST-TEMPERATUREN\"},"
            "{\"type\":\"lin_bar\"}"
          "],\"r\":["
            "{\"type\":\"main_sw\",\"id\":0},"
            "{\"type\":\"soll_set\",\"id\":0,\"l\":\"RAUM SOLL-TEMPERATUR\",\"min\":5,\"max\":30,\"step\":0.5},"
            "{\"type\":\"mode\",\"id\":0,\"l\":\"UMLUFT-GEBLAESE (GASBETRIEB)\",\"opts\":[\"AUS\",\"ECO\",\"HIGH\",\"BOOST\"]}"
          "]},"
          "{\"id\":\"wasser\",\"t\":\"WASSER\",\"l\":["
            "{\"type\":\"ist_single\",\"id\":1,\"l\":\"WASSERTEMPERATUR AKTUELL\"},"
            "{\"type\":\"note\",\"l\":\"HINWEIS BETRIEBSART\",\"txt\":\"Im Modus BOOST wird das Wasser vorrangig aufgeheizt (Raumheizung pausiert bis zu 40 Min.). Betrieb erfolgt im Gasmodus.\"}"
          "],\"r\":["
            "{\"type\":\"mode_grid\",\"id\":1,\"l\":\"WARMWASSER BETRIEBSMODUS\",\"opts\":[\"AUS\",\"ECO (40 °C)\",\"HIGH (60 °C)\",\"BOOST (80 °C)\"]}"
          "]},"
          "{\"id\":\"nacht\",\"t\":\"NACHT\",\"l\":["
            "{\"type\":\"sw_single\",\"id\":3,\"l\":\"AUTOM. NACHTABSENKUNG\",\"btn\":\"NACHTABSENKUNG IST\"},"
            "{\"type\":\"sched_pair\",\"k1\":\"n_start\",\"l1\":\"START (ABENDS)\",\"k2\":\"n_end\",\"l2\":\"ENDE (MORGENS)\",\"l\":\"STARTZEIT & ENDZEIT\"}"
          "],\"r\":["
            "{\"type\":\"sched_temp\",\"kind\":\"n_temp\",\"l\":\"NACHT RAUMTEMPERATUR\",\"min\":5,\"max\":25,\"step\":0.5},"
            "{\"type\":\"note\",\"l\":\"NACHT-BETRIEBSART (AUTOMATISCH)\",\"txt\":\"GEBLAESE: ECO  |  WASSER: ECO (40 °C)\"},"
            "{\"type\":\"note\",\"l\":\"ABLAUF & WIEDERHERSTELLUNG\",\"txt\":\"Am Ende oder beim Ausschalten werden vorherige Soll-Temp., Geblaese & Wasser wiederhergestellt.\"}"
          "]},"
          "{\"id\":\"timer\",\"t\":\"TIMER\",\"l\":["
            "{\"type\":\"sw_single\",\"id\":4,\"l\":\"TRUMA - ZEITSCHALTUHR\",\"btn\":\"TIMER IST\"},"
            "{\"type\":\"sched_pair\",\"k1\":\"t_start\",\"l1\":\"START\",\"k2\":\"t_stop\",\"l2\":\"STOPP\",\"l\":\"STARTZEIT & STOPPZEIT\"}"
          "],\"r\":["
            "{\"type\":\"sched_temp\",\"kind\":\"t_temp\",\"l\":\"TIMER RAUMTEMPERATUR\",\"min\":5,\"max\":30,\"step\":0.5},"
            "{\"type\":\"sched_mode\",\"kind\":\"t_fmode\",\"l\":\"TIMER HEIZMODUS (GEBLAESE)\",\"opts\":[\"ECO\",\"HIGH\",\"BOOST\"]},"
            "{\"type\":\"sched_mode\",\"kind\":\"t_wmode\",\"l\":\"TIMER WARMWASSER-MODUS\",\"opts\":[\"OFF\",\"ECO\",\"HIGH\",\"BOOST\"]}"
          "]},"
          "{\"id\":\"system1\",\"t\":\"SYSTEM 1\",\"l\":["
            "{\"type\":\"sys1_info\"}"
          "],\"r\":["
            "{\"type\":\"sys1_clock\"}"
          "]},"
          "{\"id\":\"system2\",\"t\":\"SYSTEM 2\",\"l\":["
            "{\"type\":\"sys2_comfort\"}"
          "],\"r\":["
            "{\"type\":\"sys2_maint\"}"
          "]},"
          "{\"id\":\"system3\",\"t\":\"SYSTEM 3\",\"l\":["
            "{\"type\":\"sys3_net\"}"
          "],\"r\":["
            "{\"type\":\"sys3_ota\"}"
          "]}"
        "]}",
        node_tag, SLAVE_REV);

    if (total_len <= 0 || total_len >= (int)sizeof(manifest)) {
        log_lin_debug("MANIFEST", "FEHLER: Manifest zu gross!");
        return;
    }

    const int chunk_sz = 180;
    int total_chunks = (total_len + chunk_sz - 1) / chunk_sz;

    for (int idx = 0; idx < total_chunks; idx++) {
        int offset = idx * chunk_sz;
        int len = (total_len - offset > chunk_sz) ? chunk_sz : (total_len - offset);
        char part[200] = {0};
        memcpy(part, manifest + offset, len);
        char pkt[248];
        snprintf(pkt, sizeof(pkt), "MANIFEST;%s;%d/%d;%s;;", node_tag, idx, total_chunks, part);
        send_espnow_raw(pkt, false);
        vTaskDelay(pdMS_TO_TICKS(100));
    }
    char lbuf[80];
    snprintf(lbuf, sizeof(lbuf), "7-Seiten-Manifest gesendet (%d Bytes, %d Chunks)", total_len, total_chunks);
    log_lin_debug("MANIFEST", lbuf);
}








inline float get_room_ist() {
    return std::isnan(id(current_room_temp).state) ? 0.0f : id(current_room_temp).state;
}

inline float get_room_soll() {
    if (!id(truma_main_switch).state) return 0.0f;
    float t = id(current_target_room_temp).state;
    return std::isnan(t) ? 0.0f : t;
}

inline float get_water_ist() {
    return std::isnan(id(current_water_temp).state) ? 0.0f : id(current_water_temp).state;
}

inline int get_water_mode_int() {
    if (!id(truma_main_switch).state) return 0;
    float w = id(current_target_water_temp).state;
    if (std::isnan(w) || w <= 0.0f) return 0;
    if (w <= 45.0f) return 1;
    if (w <= 65.0f) return 2;
    return 3;
}

inline float water_mode_to_temp(int wm) {
    if (wm == 1) return 40.0f;
    if (wm == 2) return 60.0f;
    if (wm == 3) return 80.0f;
    return 0.0f;
}

inline int get_fan_mode_int() {
    if (!id(truma_main_switch).state) return 0;
    if (!std::isnan(id(heating_mode_sensor).state)) {
        int hm = (int)id(heating_mode_sensor).state;
        if (hm == 1) return 1;
        if (hm == 10 || hm == 2) return 2;
        if (hm == 20 || hm == 3) return 3;
    }
    if (!std::isnan(id(vent_mode_sensor).state)) {
        int v = (int)id(vent_mode_sensor).state;
        if (v == 0) return 0;
        if (v == 1 || (v >= 11 && v <= 14)) return 1;
        if (v == 2 || (v >= 15 && v <= 19)) return 2;
        return 3;
    }
    auto opt = id(fan_mode_select).current_option();
    if (opt == "eco" || opt == "ECO") return 1;
    if (opt == "high" || opt == "HIGH") return 2;
    if (opt == "boost" || opt == "BOOST") return 3;
    return 0;
}

inline void save_restore_state() {
    if (!ui_away_mode && !ui_boost_mode && !ui_nacht_active_now && !ui_timer_active_now) {
        ui_restore_main_sw = id(truma_main_switch).state;
        float r = get_room_soll();
        int f = get_fan_mode_int();
        int w = get_water_mode_int();
        ui_restore_room_temp = (r >= 5.0f) ? r : 0.0f;
        ui_restore_fan_mode = (f > 0) ? f : 0;
        ui_restore_water_mode = w;
    }
}

inline void restore_saved_state(const char* reason, bool include_water = false) {
    if (!ui_restore_main_sw) {
        id(truma_main_switch).turn_off();
        char buf[128];
        snprintf(buf, sizeof(buf), "%s -> Hauptschalter wieder AUS", reason);
        log_lin_debug("LIN TX", buf);
        return;
    }
    if (id(truma_main_switch).state) {
        int fm = (ui_restore_fan_mode > 0) ? ui_restore_fan_mode : 1;
        id(send_truma_room_temp).execute(ui_restore_room_temp, fm);
        if (include_water) {
            float wt = water_mode_to_temp(ui_restore_water_mode);
            id(send_truma_water_temp).execute(wt);
            char buf[140];
            snprintf(buf, sizeof(buf), "%s -> %.1f °C (Mode %d), Wasser %.0f °C", reason, ui_restore_room_temp, fm, wt);
            log_lin_debug("LIN TX", buf);
        } else {
            char buf[128];
            snprintf(buf, sizeof(buf), "%s -> %.1f °C (Mode %d)", reason, ui_restore_room_temp, fm);
            log_lin_debug("LIN TX", buf);
        }
    }
}

inline void on_nacht_deactivated() {
    if (ui_nacht_active_now) {
        ui_nacht_active_now = false;
        restore_saved_state("Nachtabsenkung AUS", true);
    }
}

inline void on_timer_deactivated() {
    if (ui_timer_active_now) {
        ui_timer_active_now = false;
        restore_saved_state("Timer AUS", true);
    }
}

inline void send_telemetry_to_master();

inline void apply_command(const char* key, const char* val) {
    char buf[128];
    snprintf(buf, sizeof(buf), "%s = %s", key, val);
    log_lin_debug("EMPFANGEN", buf);

    if (strcasecmp(key, "main_switch") == 0 || strcasecmp(key, "main_sw") == 0 || strcasecmp(key, "SW_0") == 0) {
        bool on = (atoi(val) == 1 || strcasecmp(val, "true") == 0 || strcasecmp(val, "on") == 0);
        if (on) {
            id(truma_main_switch).turn_on();
            log_lin_debug("LIN TX", "Hauptschalter EIN");
        } else {
            ui_away_mode = false;
            ui_boost_mode = false;
            ui_nacht_active_now = false;
            ui_timer_active_now = false;
            ui_boost_until_ms = 0;
            id(truma_main_switch).turn_off();
            log_lin_debug("LIN TX", "Hauptschalter AUS (Raum + Wasser 0)");
        }
    }
    else if (strcasecmp(key, "room_temp") == 0 || strcasecmp(key, "temp_soll") == 0 || strcasecmp(key, "r_soll") == 0 || strcasecmp(key, "SOLL_0") == 0) {
        float t = atof(val);
        ui_away_mode = false;
        ui_boost_mode = false;
        ui_nacht_active_now = false;
        ui_timer_active_now = false;
        ui_boost_until_ms = 0;
        if (t <= 0.0f) {
            id(send_truma_room_temp).execute(0.0f, 1);
            log_lin_debug("LIN TX", "Raumheizung AUS (0 °C)");
        } else if (t >= 5.0f && t <= 30.0f) {
            if (!id(truma_main_switch).state) id(truma_main_switch).turn_on();
            int fm = get_fan_mode_int();
            if (fm == 0) fm = 1;
            id(send_truma_room_temp).execute(t, fm);
            snprintf(buf, sizeof(buf), "Raum-Soll -> %.1f °C (Mode %d)", t, fm);
            log_lin_debug("LIN TX", buf);
        }
    }
    else if (strcasecmp(key, "water") == 0 || strcasecmp(key, "water_mode") == 0 || strcasecmp(key, "MODE_1") == 0) {
        int m = atoi(val);
        float w_temp = 0.0f;
        if (m == 1 || m == 40) w_temp = 40.0f;
        else if (m == 2 || m == 60) w_temp = 60.0f;
        else if (m == 3 || m == 80) w_temp = 80.0f;
        if (w_temp > 0.0f && !id(truma_main_switch).state) id(truma_main_switch).turn_on();
        id(send_truma_water_temp).execute(w_temp);
        snprintf(buf, sizeof(buf), "Warmwasser -> %.0f °C", w_temp);
        log_lin_debug("LIN TX", buf);
    }
    else if (strcasecmp(key, "fan") == 0 || strcasecmp(key, "fan_mode") == 0 || strcasecmp(key, "MODE_0") == 0) {
        int f = atoi(val);
        if (f < 0) f = 0;
        if (f > 3) f = 3;
        float r_soll = get_room_soll();
        if (f > 0 && !id(truma_main_switch).state) id(truma_main_switch).turn_on();

        if (r_soll >= 5.0f && f > 0) {
            id(send_truma_room_temp).execute(r_soll, f);
        } else {
            auto call = id(fan_mode_select).make_call();
            if (f == 0) call.set_option("off");
            else if (f == 1) call.set_option("eco");
            else if (f == 2) call.set_option("high");
            else call.set_option("boost");
            call.perform();
        }
        const char* names[] = {"OFF", "ECO", "HIGH", "BOOST"};
        snprintf(buf, sizeof(buf), "Geblaese -> %s", names[f]);
        log_lin_debug("LIN TX", buf);
    }

    else if (strcasecmp(key, "abwesend") == 0 || strcasecmp(key, "away") == 0 || strcasecmp(key, "SW_1") == 0) {
        bool turn_on = (atoi(val) == 1);
        if (turn_on) {
            save_restore_state();
            ui_away_mode = true;
            ui_boost_mode = false;
            ui_nacht_active_now = false;
            ui_timer_active_now = false;
            ui_boost_until_ms = 0;
            if (!id(truma_main_switch).state) id(truma_main_switch).turn_on();
            id(send_truma_room_temp).execute(ui_abw_temp, 1);
            snprintf(buf, sizeof(buf), "Abwesend EIN -> %.1f °C (Merkwert %.1f °C / Mode %d)", ui_abw_temp, ui_restore_room_temp, ui_restore_fan_mode);
            log_lin_debug("LIN TX", buf);
        } else {
            ui_away_mode = false;
            restore_saved_state("Abwesend AUS", false);
        }
    }
    else if (strcasecmp(key, "boost") == 0 || strcasecmp(key, "SW_2") == 0) {
        bool turn_on = (atoi(val) == 1);
        if (turn_on) {
            save_restore_state();
            ui_boost_mode = true;
            ui_away_mode = false;
            ui_nacht_active_now = false;
            ui_timer_active_now = false;
            ui_boost_until_ms = millis() + ((unsigned long)ui_bst_min * 60000UL);
            if (!id(truma_main_switch).state) id(truma_main_switch).turn_on();
            id(send_truma_room_temp).execute(ui_bst_temp, 3);
            snprintf(buf, sizeof(buf), "Boost EIN -> %.1f °C (%d Min, Merkwert %.1f °C / Mode %d)", ui_bst_temp, ui_bst_min, ui_restore_room_temp, ui_restore_fan_mode);
            log_lin_debug("LIN TX", buf);
        } else {
            ui_boost_mode = false;
            ui_boost_until_ms = 0;
            restore_saved_state("Boost AUS", false);
        }
    }
    else if (strcasecmp(key, "SW_3") == 0) {
        if (atoi(val) == 1) id(automatische_nachtabsenkung).turn_on();
        else id(automatische_nachtabsenkung).turn_off();
    }
    else if (strcasecmp(key, "SW_4") == 0) {
        if (atoi(val) == 1) id(switch_activate_timer).turn_on();
        else id(switch_activate_timer).turn_off();
    }
    else if (strcasecmp(key, "nacht_cfg") == 0) {
        int ak = 0, sh = 22, sm = 0, eh = 8, em = 0; float nt = 16.0f;
        if (sscanf(val, "%d,%d,%d,%d,%d,%f", &ak, &sh, &sm, &eh, &em, &nt) == 6) {
            if (ak) id(automatische_nachtabsenkung).turn_on();
            else id(automatische_nachtabsenkung).turn_off();
            auto c1 = id(nacht_start_zeit).make_call(); c1.set_time(sh, sm, 0); c1.perform();
            auto c2 = id(nacht_ende_zeit).make_call();  c2.set_time(eh, em, 0); c2.perform();
            auto c3 = id(nacht_absenk_temp).make_call(); c3.set_value(nt); c3.perform();
            log_lin_debug("CFG", "Nachtabsenkung vom Master aktualisiert");
        }
    }
    else if (strcasecmp(key, "timer_cfg") == 0) {
        int ak = 0, sh = 7, sm = 0, eh = 7, em = 45, fm = 2, wm = 2; float tt = 21.0f;
        if (sscanf(val, "%d,%d,%d,%d,%d,%f,%d,%d", &ak, &sh, &sm, &eh, &em, &tt, &fm, &wm) == 8) {
            auto c1 = id(timer_start).make_call(); c1.set_time(sh, sm, 0); c1.perform();
            auto c2 = id(timer_stop).make_call();  c2.set_time(eh, em, 0); c2.perform();
            auto c3 = id(timer_room_temperature).make_call(); c3.set_value(tt); c3.perform();
            const char* fopt = (fm == 1) ? "ECO" : ((fm == 3) ? "BOOST" : "HIGH");
            const char* wopt = (wm == 1) ? "ECO" : ((wm == 2) ? "HIGH" : ((wm == 3) ? "BOOST" : "OFF"));
            auto cf = id(timer_heating_mode).make_call(); cf.set_option(fopt); cf.perform();
            auto cw = id(timer_water_temperature).make_call(); cw.set_option(wopt); cw.perform();
            if (ak) id(switch_activate_timer).turn_on();
            else id(switch_activate_timer).turn_off();
            log_lin_debug("CFG", "Timer vom Master aktualisiert");
        }
    }
    else if (strcasecmp(key, "get_manifest") == 0) {
        send_manifest_chunks();
    }
    else if (strcasecmp(key, "reset_pair") == 0) {
        clear_pairing_nvs();
    }
    else if (strcasecmp(key, "test_mode") == 0 || strcasecmp(key, "ota_wifi") == 0) {
        if (atoi(val) == 1) id(test_mode_switch).turn_on();
        else id(test_mode_switch).turn_off();
    }
    else if (strcasecmp(key, "sync_clock") == 0) {
        id(sntp_time).update();
        log_lin_debug("LIN TX", "Uhrzeit-Sync angestossen");
    }
    else if (strcasecmp(key, "tg_test") == 0) {
        id(telegram_sammeltest).execute();
        log_lin_debug("TELEGRAM", "Sammeltest ausgeloest");
    }
    else if (strcasecmp(key, "sync_master") == 0) {
        send_telemetry_to_master();
    }
    else if (strcasecmp(key, "boot_part") == 0) {
        int idx = atoi(val);
        esp_partition_subtype_t sub = (idx == 0) ? ESP_PARTITION_SUBTYPE_APP_FACTORY :
                                      ((idx == 1) ? ESP_PARTITION_SUBTYPE_APP_OTA_0 : ESP_PARTITION_SUBTYPE_APP_OTA_1);
        const esp_partition_t* p = esp_partition_find_first(ESP_PARTITION_TYPE_APP, sub, nullptr);
        if (p && esp_ota_set_boot_partition(p) == ESP_OK) esp_restart();
    }
    else if (strcasecmp(key, "load_defaults") == 0 || strcasecmp(key, "reset_defaults") == 0) {
        ui_away_mode = false; ui_boost_mode = false; ui_nacht_active_now = false; ui_timer_active_now = false; ui_boost_until_ms = 0;
        ui_abw_temp = 12.0f; ui_bst_temp = 26.0f; ui_bst_min = 30;
        ui_restore_main_sw = true; ui_restore_room_temp = 21.0f; ui_restore_fan_mode = 1; ui_restore_water_mode = 0;
        id(automatische_nachtabsenkung).turn_off();
        auto nt = id(nacht_absenk_temp).make_call(); nt.set_value(16.0f); nt.perform();
        auto ns = id(nacht_start_zeit).make_call(); ns.set_time(22, 0, 0); ns.perform();
        auto ne = id(nacht_ende_zeit).make_call(); ne.set_time(8, 0, 0); ne.perform();
        id(switch_activate_timer).turn_off();
        auto tt = id(timer_room_temperature).make_call(); tt.set_value(21.0f); tt.perform();
        auto ts = id(timer_start).make_call(); ts.set_time(7, 0, 0); ts.perform();
        auto te = id(timer_stop).make_call(); te.set_time(7, 45, 0); te.perform();
        id(send_truma_water_temp).execute(0.0f);
        id(send_truma_room_temp).execute(0.0f, 1);
        log_lin_debug("SYSTEM", "Werkseinstellungen geladen");
    }
    else if (strcasecmp(key, "abw_temp") == 0) { ui_abw_temp = atof(val); }
    else if (strcasecmp(key, "bst_temp") == 0) { ui_bst_temp = atof(val); }
    else if (strcasecmp(key, "bst_min") == 0)  { ui_bst_min  = atoi(val); }
    else if (strcasecmp(key, "reboot") == 0) {
        esp_restart();
    }
}

inline std::string get_part_display(esp_partition_subtype_t sub, const char* fallback, const std::string& act_lbl, const std::string& cur_fn) {
    const esp_partition_t* p = esp_partition_find_first(ESP_PARTITION_TYPE_APP, sub, nullptr);
    if (!p) return std::string(fallback);

    const char* label = p->label;
    std::string stored = "";

    nvs_handle_t h;
    if (nvs_open("part_names", NVS_READWRITE, &h) == ESP_OK) {
        if (act_lbl == label && !cur_fn.empty()) {
            nvs_set_str(h, label, cur_fn.c_str());
            nvs_commit(h);
            stored = cur_fn;
        } else {
            size_t len = 0;
            if (nvs_get_str(h, label, nullptr, &len) == ESP_OK && len > 1) {
                char buf[96] = {0};
                if (len < sizeof(buf) && nvs_get_str(h, label, buf, &len) == ESP_OK) {
                    stored = buf;
                }
            }
        }
        nvs_close(h);
    }

    if (stored.empty()) {
        esp_app_desc_t desc;
        if (esp_ota_get_partition_description(p, &desc) == ESP_OK) {
            char info[96];
            snprintf(info, sizeof(info), "%s (%s %s)", desc.project_name, desc.date, desc.time);
            stored = info;
        }
    }

    return stored.empty() ? std::string(fallback) : (std::string(label) + " [" + stored + "]");
}

inline std::string build_status_json() {
    return esphome::json::build_json([](JsonObject root) {
        root["main_sw"] = id(truma_main_switch).state;
        root["test_mode"] = id(test_mode_switch).state;
        root["abw"] = ui_away_mode;
        root["abw_temp"] = ui_abw_temp;
        root["bst"] = ui_boost_mode;
        root["bst_temp"] = ui_bst_temp;
        root["bst_min"] = ui_bst_min;

        root["r_ist"] = get_room_ist();
        root["w_ist"] = get_water_ist();
        root["r_soll"] = get_room_soll();
        root["water"] = get_water_mode_int();
        root["fan"] = get_fan_mode_int();

        root["n_aktiv"] = id(automatische_nachtabsenkung).state;
        root["n_st_h"] = id(nacht_start_zeit).hour;
        root["n_st_m"] = id(nacht_start_zeit).minute;
        root["n_en_h"] = id(nacht_ende_zeit).hour;
        root["n_en_m"] = id(nacht_ende_zeit).minute;
        root["n_temp"] = id(nacht_absenk_temp).state;

        auto tf_opt = id(timer_heating_mode).current_option();
        int tf_idx = (tf_opt == "ECO") ? 1 : ((tf_opt == "BOOST") ? 3 : 2);
        auto tw_opt = id(timer_water_temperature).current_option();
        int tw_idx = (tw_opt == "ECO") ? 1 : ((tw_opt == "HIGH") ? 2 : ((tw_opt == "BOOST") ? 3 : 0));

        root["t_aktiv"] = id(switch_activate_timer).state;
        root["t_st_h"] = id(timer_start).hour;
        root["t_st_m"] = id(timer_start).minute;
        root["t_sp_h"] = id(timer_stop).hour;
        root["t_sp_m"] = id(timer_stop).minute;
        root["t_temp"] = id(timer_room_temperature).state;
        root["t_fmode"] = tf_idx;
        root["t_wmode"] = tw_idx;

        root["lin"] = id(cp_plus_connected).state;
        int err = std::isnan(id(truma_error_code).state) ? 0 : (int)id(truma_error_code).state;
        root["err"] = err;
        root["err_txt"] = err == 0 ? "Kein Fehler (Code 0)" : "Truma Fehler aktiv";
        int op = std::isnan(id(operating_status).state) ? 0 : (int)id(operating_status).state;
        root["op_stat"] = op;
        root["master_ok"] = (master_paired && master_online);
        root["dbg_log"] = ui_debug_log;

        esp_netif_ip_info_t ip_info;
        esp_netif_t* netif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
        if (netif && esp_netif_get_ip_info(netif, &ip_info) == ESP_OK && ip_info.ip.addr != 0) {
            char ipbuf[24];
            snprintf(ipbuf, sizeof(ipbuf), IPSTR, IP2STR(&ip_info.ip));
            root["ip"] = ipbuf;
        } else {
            root["ip"] = "0.0.0.0";
        }

        const esp_partition_t* run_p = esp_ota_get_running_partition();
        std::string act_lbl = run_p ? run_p->label : "app0";
        std::string fn = App.get_friendly_name();

        root["p_act"]  = act_lbl;
        root["p_fac"]  = get_part_display(ESP_PARTITION_SUBTYPE_APP_FACTORY, "app0 / factory (4MB)", act_lbl, fn);
        root["p_ota0"] = get_part_display(ESP_PARTITION_SUBTYPE_APP_OTA_0,   "ota_0 (4MB)",          act_lbl, fn);
        root["p_ota1"] = get_part_display(ESP_PARTITION_SUBTYPE_APP_OTA_1,   "ota_1 (4MB)",          act_lbl, fn);
    });
}

inline void send_ws_status() {
    if (!ws_server || ws_client_fd < 0) return;
    std::string json = build_status_json();
    httpd_ws_frame_t pkt = {};
    pkt.final = true;
    pkt.type = HTTPD_WS_TYPE_TEXT;
    pkt.payload = (uint8_t*)json.c_str();
    pkt.len = json.size();
    if (httpd_ws_send_frame_async(ws_server, ws_client_fd, &pkt) != ESP_OK) {
        ws_client_fd = -1;
    }
}

inline void send_telemetry_to_master() {
    if (!espnow_ready || !master_paired) return;

    int err = std::isnan(id(truma_error_code).state) ? 0 : (int)id(truma_error_code).state;
    char ip_str[24] = "0.0.0.0";
    esp_netif_ip_info_t ip_info;
    esp_netif_t* netif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
    if (netif && esp_netif_get_ip_info(netif, &ip_info) == ESP_OK && ip_info.ip.addr != 0) {
        snprintf(ip_str, sizeof(ip_str), IPSTR, IP2STR(&ip_info.ip));
    }

    const char* st_txt = !id(cp_plus_connected).state ? "LIN getrennt" :
                         (err > 0 ? "Stoerung aktiv" :
                         (id(truma_main_switch).state ? "Bereit / Aktiv" : "Ausgeschaltet"));

    auto tf_opt = id(timer_heating_mode).current_option();
    int tf_idx = (tf_opt == "ECO") ? 1 : ((tf_opt == "BOOST") ? 3 : 2);
    auto tw_opt = id(timer_water_temperature).current_option();
    int tw_idx = (tw_opt == "ECO") ? 1 : ((tw_opt == "HIGH") ? 2 : ((tw_opt == "BOOST") ? 3 : 0));

    char payload[248];
    snprintf(payload, sizeof(payload),
             "NODE:STAT;%s;%.1f;%.1f;%.1f;%d;%d;%d;%d;%d;%d;%d;%d;%s;%s;%s;"
             "%d,%d,%d,%d,%.1f;%d,%d,%d,%d,%.1f,%d,%d;;",
             node_tag,
             get_room_ist(),
             get_water_ist(),
             get_room_soll(),
             get_fan_mode_int(),
             get_water_mode_int(),
             id(truma_main_switch).state ? 1 : 0,
             ui_away_mode ? 1 : 0,
             ui_boost_mode ? 1 : 0,
             id(automatische_nachtabsenkung).state ? 1 : 0,
             id(switch_activate_timer).state ? 1 : 0,
             err,
             st_txt,
             ip_str,
             SLAVE_REV,
             id(nacht_start_zeit).hour, id(nacht_start_zeit).minute,
             id(nacht_ende_zeit).hour, id(nacht_ende_zeit).minute,
             id(nacht_absenk_temp).state,
             id(timer_start).hour, id(timer_start).minute,
             id(timer_stop).hour, id(timer_stop).minute,
             id(timer_room_temperature).state,
             tf_idx, tw_idx);

    send_espnow_raw(payload, false);
}

inline void save_remote_cfg(const char* ns, const char* k1, const char* v1, const char* k2, const char* v2) {
    nvs_handle_t h;
    if (nvs_open(ns, NVS_READWRITE, &h) == ESP_OK) {
        if (k1 && v1) nvs_set_str(h, k1, v1);
        if (k2 && v2) nvs_set_str(h, k2, v2);
        nvs_commit(h);
        nvs_close(h);
    }
}

static void on_espnow_recv(const esp_now_recv_info_t* recv_info, const uint8_t* data, int len) {
    if (!recv_info || !data || len <= 0) return;

    if (len == sizeof(TimeSyncPayload)) {
        const TimeSyncPayload* ts = (const TimeSyncPayload*)data;
        if (ts->timestamp > 1700000000 && ts->jahr >= 2024 && ts->jahr <= 2099) {
            struct timeval tv = { .tv_sec = (time_t)ts->timestamp, .tv_usec = 0 };
            settimeofday(&tv, nullptr);
            id(sync_cp_plus_clock).execute();
            if (master_paired && memcmp(master_mac, recv_info->src_addr, 6) == 0) {
                master_online = true;
                last_master_rx_ms = millis();
            }
        }
        return;
    }

    char msg[256];
    int copy_len = (len < (int)sizeof(msg) - 1) ? len : (int)sizeof(msg) - 1;
    memcpy(msg, data, copy_len);
    msg[copy_len] = '\0';

    // 1. PIN-autorisiertes Pairing-ACK vom Master (inkl. Whitelist der bekannten Master-MACs)
    if (strncmp(msg, "PAIR_ACK;", 9) == 0) {
        const uint8_t master_main[6] = {0x7C, 0x0C, 0x5F, 0xD9, 0x6B, 0x34};
        const uint8_t master_test[6] = {0xD4, 0x8A, 0xFC, 0xA8, 0x47, 0xD8};
        bool is_known_master = (memcmp(recv_info->src_addr, master_main, 6) == 0) ||
                               (memcmp(recv_info->src_addr, master_test, 6) == 0);
        if (!is_known_master) {
            log_lin_debug("PAIR", "PAIR_ACK abgelehnt (unbekannte Master-MAC)");
            return;
        }

        char* hash = msg + 9;
        char* end = strstr(hash, ";;");
        if (end) *end = '\0';
        if (verify_pair_ack(hash)) {
            esp_now_peer_info_t peer = {};
            memcpy(peer.peer_addr, recv_info->src_addr, 6);
            esp_now_del_peer(recv_info->src_addr);
            esp_now_add_peer(&peer);
            save_pairing_nvs(recv_info->src_addr);
            master_online = true;
            last_master_rx_ms = millis();
            log_lin_debug("PAIR", "PIN-Hash & Master-MAC verifiziert! Master dauerhaft gekoppelt");
            send_manifest_chunks();
            send_telemetry_to_master();
        } else {
            log_lin_debug("PAIR", "PAIR_ACK abgelehnt (ungueltiger PIN-Hash)");
        }
        return;
    }

    if (!master_paired || memcmp(master_mac, recv_info->src_addr, 6) != 0) return;
    master_online = true;
    last_master_rx_ms = millis();

    // 2. Zentrale Konfigurationsdaten vom Master (CFG_WIFI / CFG_TG)
    char prefix_wifi[32], prefix_tg[32];
    snprintf(prefix_wifi, sizeof(prefix_wifi), "%s:CFG_WIFI;", node_tag);
    snprintf(prefix_tg, sizeof(prefix_tg), "%s:CFG_TG;", node_tag);

    if (strncmp(msg, prefix_wifi, strlen(prefix_wifi)) == 0) {
        char* p1 = msg + strlen(prefix_wifi);
        char* sep = strchr(p1, ';');
        if (sep) {
            *sep = '\0';
            char* p2 = sep + 1;
            char* end = strstr(p2, ";;");
            if (end) *end = '\0';
            save_remote_cfg("truma_cfg", "wifi_ssid", p1, "wifi_pass", p2);
            log_lin_debug("CFG", "WLAN-Daten vom Master im NVS gespeichert");
        }
        return;
    }
    if (strncmp(msg, prefix_tg, strlen(prefix_tg)) == 0) {
        char* p1 = msg + strlen(prefix_tg);
        char* sep = strchr(p1, ';');
        if (sep) {
            *sep = '\0';
            char* p2 = sep + 1;
            char* end = strstr(p2, ";;");
            if (end) *end = '\0';
            save_remote_cfg("truma_cfg", "tg_token", p1, "tg_chat", p2);
            log_lin_debug("CFG", "Telegram-Daten vom Master im NVS gespeichert");
        }
        return;
    }

    // 3. Steuerbefehle: <TAG>:CMD;<KEY>;<VAL>;; oder ALL:CMD;<KEY>;<VAL>;;
    char prefix_cmd[32];
    snprintf(prefix_cmd, sizeof(prefix_cmd), "%s:CMD;", node_tag);
    if (strncmp(msg, prefix_cmd, strlen(prefix_cmd)) == 0 || strncmp(msg, "ALL:CMD;", 8) == 0) {
        char* start = strchr(msg, ';');
        if (start) {
            start++;
            char* sep = strchr(start, ';');
            if (sep) {
                *sep = '\0';
                char* val = sep + 1;
                char* end = strstr(val, ";;");
                if (end) *end = '\0';
                apply_command(start, val);
                send_telemetry_to_master();
                send_ws_status();
            }
        }
    }
    else if (strncmp(msg, "ALL:GET_MANIFEST", 16) == 0) {
        send_manifest_chunks();
    }
}

inline void init_espnow() {
    if (espnow_ready) return;
    detect_node_identity();
    load_pairing_nvs();
    if (esp_now_init() != ESP_OK) return;
    esp_now_register_recv_cb(on_espnow_recv);

    esp_now_peer_info_t bcast = {};
    memcpy(bcast.peer_addr, BROADCAST_MAC, 6);
    esp_now_add_peer(&bcast);

    if (master_paired) {
        esp_now_peer_info_t peer = {};
        memcpy(peer.peer_addr, master_mac, 6);
        esp_now_add_peer(&peer);
    }
    espnow_ready = true;
}

inline void loop_espnow() {
    if (!espnow_ready) {
        wifi_mode_t mode;
        if (esp_wifi_get_mode(&mode) == ESP_OK && mode != WIFI_MODE_NULL) init_espnow();
        return;
    }

    unsigned long now = millis();
    if (master_online && (now - last_master_rx_ms > 30000UL)) {
        master_online = false;
    }

    if (!master_paired && (now - last_pair_req_ms >= 5000UL || last_pair_req_ms == 0)) {
        last_pair_req_ms = now;
        uint32_t r1 = esp_random();
        uint32_t r2 = esp_random();
        snprintf(current_nonce, sizeof(current_nonce), "%08lX%08lX", (unsigned long)r1, (unsigned long)r2);
        char req[96];
        snprintf(req, sizeof(req), "PAIR_REQ;%s;%s;%s;;", node_tag, SLAVE_REV, current_nonce);
        send_espnow_raw(req, true);
    }

    if (ui_boost_mode && ui_boost_until_ms > 0 && (long)(now - ui_boost_until_ms) >= 0) {
        ui_boost_mode = false;
        ui_boost_until_ms = 0;
        restore_saved_state("Heiz-Boost beendet", false);
    }

    auto t_now = id(sntp_time).now();
    if (t_now.is_valid() && t_now.minute != last_schedule_checked_min) {
        last_schedule_checked_min = t_now.minute;

        if (id(automatische_nachtabsenkung).state && id(truma_main_switch).state) {
            if (t_now.hour == id(nacht_start_zeit).hour && t_now.minute == id(nacht_start_zeit).minute) {
                save_restore_state();
                ui_nacht_active_now = true;
                ui_timer_active_now = false;
                float n_t = id(nacht_absenk_temp).state;
                id(send_truma_room_temp).execute(n_t, 1);
                id(send_truma_water_temp).execute(40.0f);
                char nbuf[110];
                snprintf(nbuf, sizeof(nbuf), "Nachtabsenkung START -> %.1f °C (ECO), Wasser 40 °C (ECO)", n_t);
                log_lin_debug("AUTO", nbuf);
            }
            else if (t_now.hour == id(nacht_ende_zeit).hour && t_now.minute == id(nacht_ende_zeit).minute) {
                if (ui_nacht_active_now) {
                    ui_nacht_active_now = false;
                    restore_saved_state("Nachtabsenkung ENDE", true);
                }
            }
        }

        if (id(switch_activate_timer).state) {
            if (t_now.hour == id(timer_start).hour && t_now.minute == id(timer_start).minute) {
                save_restore_state();
                ui_timer_active_now = true;
                ui_nacht_active_now = false;
                if (!id(truma_main_switch).state) id(truma_main_switch).turn_on();

                float t_temp = id(timer_room_temperature).state;
                auto tf_opt = id(timer_heating_mode).current_option();
                int t_fm = (tf_opt == "HIGH") ? 2 : ((tf_opt == "BOOST") ? 3 : 1);

                auto tw_opt = id(timer_water_temperature).current_option();
                float t_wt = (tw_opt == "ECO") ? 40.0f : ((tw_opt == "HIGH") ? 60.0f : ((tw_opt == "BOOST") ? 80.0f : 0.0f));

                id(send_truma_room_temp).execute(t_temp, t_fm);
                id(send_truma_water_temp).execute(t_wt);

                char tbuf[128];
                snprintf(tbuf, sizeof(tbuf), "Timer START -> %.1f °C (Mode %d), Wasser %.0f °C", t_temp, t_fm, t_wt);
                log_lin_debug("AUTO", tbuf);
            }
            else if (t_now.hour == id(timer_stop).hour && t_now.minute == id(timer_stop).minute) {
                if (ui_timer_active_now) {
                    ui_timer_active_now = false;
                    id(switch_activate_timer).turn_off();
                    restore_saved_state("Timer STOPP", true);
                }
            }
        }
    }

    if (now - last_telemetry_ms >= 2000) {
        last_telemetry_ms = now;
        send_telemetry_to_master();
        send_ws_status();
    }
}

static esp_err_t handle_root(httpd_req_t* req) {
    std::string html = build_slave_index_html();
    std::string ssid = "ESPHome-Slave";
    wifi_ap_record_t ap_info;
    if (esp_wifi_sta_get_ap_info(&ap_info) == ESP_OK && ap_info.ssid[0] != 0) {
        ssid = (const char*)ap_info.ssid;
    }
    const std::string marker = "<!-- INJECT_SSID -->";
    size_t pos = 0;
    while ((pos = html.find(marker, pos)) != std::string::npos) {
        html.replace(pos, marker.length(), ssid);
        pos += ssid.length();
    }

    std::string fname = App.get_friendly_name();
    if (fname.empty()) fname = "TRUMA - HEIZUNG";
    const std::string title_marker = "<!-- INJECT_TITLE -->";
    pos = 0;
    while ((pos = html.find(title_marker, pos)) != std::string::npos) {
        html.replace(pos, title_marker.length(), fname);
        pos += fname.length();
    }

    const std::string dbg_inject =
        "<div id='lin-dbg-box' style='display:none;position:fixed;bottom:8px;left:8px;right:8px;z-index:9999;"
        "background:rgba(15,23,42,0.95);color:#38bdf8;border:1px solid #0284c7;border-radius:8px;"
        "padding:6px 10px;font-family:monospace;font-size:12px;'>"
        "<div style='display:flex;justify-content:space-between;align-items:center;margin-bottom:4px;'>"
        "<b>LIN &amp; ESP-NOW LOG (160 Zeilen)</b><div>"
        "<a href='/api/log.txt' download='truma_slave_log.txt' style='display:inline-block;background:#0284c7;color:#fff;text-decoration:none;border-radius:4px;padding:3px 8px;margin-right:6px;'>↓ TXT</a>"
        "<button onclick=\"const el=document.getElementById('lin-dbg');const big=el.style.maxHeight==='280px';el.style.maxHeight=big?'42px':'280px';this.textContent=big?'▲ Gross':'▼ Klein';\" "
        "style='background:#334155;color:#fff;border:none;border-radius:4px;padding:3px 8px;cursor:pointer;'>▲ Gross</button></div></div>"
        "<div id='lin-dbg' style='max-height:42px;overflow-y:auto;white-space:pre-line;'>LIN-Debug aktiv...</div></div>"
        "<script>(function(){const orig=window.WebSocket;window.WebSocket=function(u,p){const ws=new orig(u,p);ws.addEventListener('message',e=>{"
        "try{const d=JSON.parse(e.data);if(d.dbg_log)document.getElementById('lin-dbg').textContent=d.dbg_log;}catch(_){}});return ws;};})();</script></body>";
    size_t bpos = html.rfind("</body>");
    if (bpos != std::string::npos) html.replace(bpos, 7, dbg_inject);

    httpd_resp_set_type(req, "text/html; charset=utf-8");
    httpd_resp_send(req, html.c_str(), html.size());
    return ESP_OK;
}

static void handle_ws_json(const char* text) {
    esphome::json::parse_json(text, [](JsonObject root) -> bool {
        const char* action = root["action"] | "";
        if (strcmp(action, "ping") == 0) {
            if (ws_server && ws_client_fd >= 0) {
                const char* pong = "{\"status\":\"pong\"}";
                httpd_ws_frame_t pkt = { .final = true, .fragmented = false, .type = HTTPD_WS_TYPE_TEXT, .payload = (uint8_t*)pong, .len = strlen(pong) };
                httpd_ws_send_frame_async(ws_server, ws_client_fd, &pkt);
            }
            send_ws_status();
        }
        else if (strcmp(action, "get_status") == 0) { send_ws_status(); }
        else if (strcmp(action, "cmd") == 0) {
            const char* c = root["cmd"] | "";
            if (strlen(c) > 0 && !root["val"].isNull()) {
                char val[64] = {0};
                if (root["val"].is<const char*>()) strncpy(val, root["val"].as<const char*>(), sizeof(val) - 1);
                else if (root["val"].is<bool>()) strcpy(val, root["val"].as<bool>() ? "1" : "0");
                else snprintf(val, sizeof(val), "%.1f", root["val"].as<float>());
                apply_command(c, val);
                send_telemetry_to_master();
                send_ws_status();
            }
        }
        else if (strcmp(action, "set_comfort") == 0) {
            if (!root["abw_temp"].isNull()) ui_abw_temp = root["abw_temp"].as<float>();
            if (!root["bst_temp"].isNull()) ui_bst_temp = root["bst_temp"].as<float>();
            if (!root["bst_min"].isNull()) ui_bst_min = root["bst_min"].as<int>();
            send_ws_status();
        }
        else if (strcmp(action, "set_nacht") == 0) {
            if (!root["aktiv"].isNull()) {
                if (root["aktiv"].as<bool>()) id(automatische_nachtabsenkung).turn_on();
                else id(automatische_nachtabsenkung).turn_off();
            }
            if (!root["st_h"].isNull() && !root["st_m"].isNull()) {
                auto c = id(nacht_start_zeit).make_call();
                c.set_time(root["st_h"].as<int>(), root["st_m"].as<int>(), 0); c.perform();
            }
            if (!root["en_h"].isNull() && !root["en_m"].isNull()) {
                auto c = id(nacht_ende_zeit).make_call();
                c.set_time(root["en_h"].as<int>(), root["en_m"].as<int>(), 0); c.perform();
            }
            if (!root["temp"].isNull()) {
                auto c = id(nacht_absenk_temp).make_call();
                c.set_value(root["temp"].as<float>()); c.perform();
            }
            send_ws_status();
        }
        else if (strcmp(action, "set_timer") == 0) {
            if (!root["st_h"].isNull() && !root["st_m"].isNull()) {
                auto c = id(timer_start).make_call();
                c.set_time(root["st_h"].as<int>(), root["st_m"].as<int>(), 0); c.perform();
            }
            if (!root["sp_h"].isNull() && !root["sp_m"].isNull()) {
                auto c = id(timer_stop).make_call();
                c.set_time(root["sp_h"].as<int>(), root["sp_m"].as<int>(), 0); c.perform();
            }
            if (!root["temp"].isNull()) {
                auto c = id(timer_room_temperature).make_call();
                c.set_value(root["temp"].as<float>()); c.perform();
            }
            if (!root["wmode"].isNull()) {
                int wm = root["wmode"].as<int>();
                const char* opt = (wm == 1) ? "ECO" : ((wm == 2) ? "HIGH" : ((wm == 3) ? "BOOST" : "OFF"));
                auto c = id(timer_water_temperature).make_call(); c.set_option(opt); c.perform();
            }
            if (!root["aktiv"].isNull()) {
                if (root["aktiv"].as<bool>()) {
                    id(switch_activate_timer).turn_on();
                    log_lin_debug("AUTO", "Timer scharfgeschaltet");
                } else {
                    id(switch_activate_timer).turn_off();
                    log_lin_debug("AUTO", "Timer deaktiviert");
                }
            }
            send_ws_status();
        }
        return true;
    });
}

static esp_err_t handle_ws(httpd_req_t* req) {
    if (req->method == HTTP_GET) { ws_client_fd = httpd_req_to_sockfd(req); return ESP_OK; }
    httpd_ws_frame_t ws_pkt = {};
    ws_pkt.type = HTTPD_WS_TYPE_TEXT;
    if (httpd_ws_recv_frame(req, &ws_pkt, 0) != ESP_OK || ws_pkt.len == 0) return ESP_OK;
    char* buf = (char*)calloc(1, ws_pkt.len + 1);
    if (!buf) return ESP_ERR_NO_MEM;
    ws_pkt.payload = (uint8_t*)buf;
    if (httpd_ws_recv_frame(req, &ws_pkt, ws_pkt.len) == ESP_OK) {
        ws_client_fd = httpd_req_to_sockfd(req);
        handle_ws_json(buf);
    }
    free(buf);
    return ESP_OK;
}

static esp_err_t handle_api_status(httpd_req_t* req) {
    std::string json = build_status_json();
    httpd_resp_set_type(req, "application/json");
    httpd_resp_send(req, json.c_str(), json.size());
    return ESP_OK;
}

static esp_err_t handle_api_cmd(httpd_req_t* req) {
    char buf[160] = {0};
    int len = httpd_req_recv(req, buf, sizeof(buf) - 1);
    if (len > 0) { buf[len] = '\0'; handle_ws_json(buf); }
    httpd_resp_set_type(req, "application/json");
    httpd_resp_sendstr(req, "{\"ok\":true}");
    return ESP_OK;
}

static esp_err_t handle_ota(httpd_req_t* req) {
    char pin[32] = {0};
    if (httpd_req_get_hdr_value_str(req, "X-OTA-Pin", pin, sizeof(pin)) != ESP_OK ||
        strcmp(pin, SECRET_ADMIN_OTA_PIN) != 0) {
        httpd_resp_set_status(req, "403 Forbidden");
        httpd_resp_send(req, "Ungueltige OTA PIN", HTTPD_RESP_USE_STRLEN);
        return ESP_OK;
    }
    const esp_partition_t* update_part = esp_ota_get_next_update_partition(nullptr);
    esp_ota_handle_t ota_handle = 0;
    if (!update_part || esp_ota_begin(update_part, OTA_SIZE_UNKNOWN, &ota_handle) != ESP_OK) {
        httpd_resp_send_500(req);
        return ESP_OK;
    }
    char* buf = (char*)malloc(4096);
    int remaining = req->content_len;
    bool ok = (buf != nullptr);
    while (ok && remaining > 0) {
        int to_read = remaining > 4096 ? 4096 : remaining;
        int r = httpd_req_recv(req, buf, to_read);
        if (r <= 0) { if (r == HTTPD_SOCK_ERR_TIMEOUT) continue; ok = false; }
        else if (esp_ota_write(ota_handle, buf, r) != ESP_OK) ok = false;
        else remaining -= r;
    }
    if (buf) free(buf);
    if (!ok || esp_ota_end(ota_handle) != ESP_OK || esp_ota_set_boot_partition(update_part) != ESP_OK) {
        httpd_resp_send_500(req);
        return ESP_OK;
    }
    httpd_resp_send(req, "OK - Neustart...", HTTPD_RESP_USE_STRLEN);
    vTaskDelay(pdMS_TO_TICKS(500));
    esp_restart();
    return ESP_OK;
}

static esp_err_t handle_api_log_txt(httpd_req_t* req) {
    httpd_resp_set_type(req, "text/plain; charset=utf-8");
    httpd_resp_set_hdr(req, "Content-Disposition", "attachment; filename=\"truma_slave_log.txt\"");
    httpd_resp_send(req, ui_debug_log.c_str(), ui_debug_log.size());
    return ESP_OK;
}


static esp_err_t handle_json_ui(httpd_req_t* req) {
    std::string html = build_slave_json_html();
    std::string ssid = "ESPHome-Slave";
    wifi_ap_record_t ap_info;
    if (esp_wifi_sta_get_ap_info(&ap_info) == ESP_OK && ap_info.ssid[0] != 0) {
        ssid = (const char*)ap_info.ssid;
    }
    const std::string marker = "<!-- INJECT_SSID -->";
    size_t pos = html.find(marker);
    if (pos != std::string::npos) html.replace(pos, marker.length(), ssid);
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    httpd_resp_send(req, html.c_str(), html.size());
    return ESP_OK;
}

static esp_err_t handle_api_nav(httpd_req_t* req) {
    httpd_resp_set_type(req, "application/json; charset=utf-8");
    httpd_resp_send(req, truma_pages::NAV_JSON, strlen(truma_pages::NAV_JSON));
    return ESP_OK;
}

static esp_err_t handle_api_page(httpd_req_t* req) {
    char query[64] = {0};
    char id[24] = "heizung";
    if (httpd_req_get_url_query_str(req, query, sizeof(query)) == ESP_OK) {
        httpd_query_key_value(query, "id", id, sizeof(id));
    }
    const char* pg = truma_pages::get_page_json(id);
    httpd_resp_set_type(req, "application/json; charset=utf-8");
    httpd_resp_send(req, pg, strlen(pg));
    return ESP_OK;
}


inline void start_webserver() {
    if (ws_server != nullptr) return;
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.server_port = 80;
    config.ctrl_port = 32769;
    config.max_uri_handlers = 12;
    config.stack_size = 8192;

    if (httpd_start(&ws_server, &config) == ESP_OK) {
        httpd_uri_t u_root   = { .uri = "/",             .method = HTTP_GET,  .handler = handle_json_ui,     .user_ctx = nullptr };
        httpd_uri_t u_ws     = { .uri = "/ws",           .method = HTTP_GET,  .handler = handle_ws,          .user_ctx = nullptr, .is_websocket = true };
        httpd_uri_t u_status = { .uri = "/api/status",   .method = HTTP_GET,  .handler = handle_api_status,  .user_ctx = nullptr };
        httpd_uri_t u_cmd    = { .uri = "/api/cmd",      .method = HTTP_POST, .handler = handle_api_cmd,     .user_ctx = nullptr };
        httpd_uri_t u_log    = { .uri = "/api/log.txt",  .method = HTTP_GET,  .handler = handle_api_log_txt, .user_ctx = nullptr };
        httpd_uri_t u_ota    = { .uri = "/ota",          .method = HTTP_POST, .handler = handle_ota,         .user_ctx = nullptr };
        httpd_register_uri_handler(ws_server, &u_root);
        httpd_register_uri_handler(ws_server, &u_ws);
        httpd_register_uri_handler(ws_server, &u_status);
        httpd_register_uri_handler(ws_server, &u_cmd);
        httpd_register_uri_handler(ws_server, &u_log);
        httpd_register_uri_handler(ws_server, &u_ota);
        httpd_uri_t u_json_ui  = { .uri = "/json",      .method = HTTP_GET, .handler = handle_json_ui,  .user_ctx = nullptr };
        httpd_uri_t u_api_nav  = { .uri = "/api/nav",   .method = HTTP_GET, .handler = handle_api_nav,  .user_ctx = nullptr };
        httpd_uri_t u_api_page = { .uri = "/api/page",  .method = HTTP_GET, .handler = handle_api_page, .user_ctx = nullptr };
        httpd_register_uri_handler(ws_server, &u_json_ui);
        httpd_register_uri_handler(ws_server, &u_api_nav);
        httpd_register_uri_handler(ws_server, &u_api_page);
        ESP_LOGI(TAG, "Truma-Slave Webserver (WS + HTTP API) auf Port 80 aktiv!");
    }
}

} // namespace truma_bridge


