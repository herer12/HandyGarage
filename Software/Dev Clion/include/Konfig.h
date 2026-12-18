#pragma once
#include <Arduino.h>


namespace Konfig {

// --- I2C-Bus (4x INA219) -------------------------------------------------------
constexpr int      PIN_SDA     = 8;
constexpr int      PIN_SCL     = 9;
constexpr uint32_t I2C_TAKT_HZ = 400000;
constexpr uint16_t I2C_TIMEOUT_MS = 20;

// --- Stellplaetze ------------------------------------------------------------------
constexpr uint8_t ANZAHL_PLAETZE = 4;
// I2C-Adresse des INA219 pro Platz
constexpr uint8_t INA_ADRESSE[ANZAHL_PLAETZE] = {0x40, 0x41, 0x44, 0x45};
// GPIO des Lastschalters (P-MOSFET) pro Platz, HIGH = ein.
// -1 = kein Lastschalter verbaut -> Platz ist immer eingeschaltet (Belegungserkennung laeuft).
constexpr int PIN_PLATZ_EIN[ANZAHL_PLAETZE] = {-1, -1, -1, -1};
// Nach dem Einschalten handeln PD-Modul und Handy neu aus -> so lange kein "abgezogen"
constexpr uint32_t EINSCHALT_SPERRE_MS = 3000;

// --- Belegungserkennung (Hysterese: BELEGT_AB > FREI_UNTER) ---------------------------
constexpr float BELEGT_AB_mA   = 50.0f;       // Durchschnitt ab hier -> "belegt"
constexpr float FREI_UNTER_mA  = 10.0f;       // Durchschnitt darunter -> wieder "frei"
constexpr uint8_t AUSFALL_NACH_MESSUNGEN = 3; // so oft hintereinander keine Antwort -> Fehler
// Ereignis sofort aus den Einzelmessungen (alle 0,5 s), entprellt:
constexpr uint8_t ANGESTECKT_NACH_MESSUNGEN = 2;  // 2 x ueber BELEGT_AB  (1 s)  -> angesteckt
constexpr uint8_t ABGEZOGEN_NACH_MESSUNGEN  = 4;  // 4 x unter FREI_UNTER (2 s)  -> abgezogen

// --- Zeiten --------------------------------------------------------------------------
constexpr uint32_t MESS_INTERVALL_MS    = 500;     // eine Messung alle 0,5 s
constexpr uint32_t MITTEL_INTERVALL_MS  = 5000;    // alle 5 s der Durchschnitt (Energie, Meldungen)
constexpr uint32_t MELDUNG_INTERVALL_MS = 60000;   // alle 60 s eine Meldung

// --- Kalibrierung (gegen ein Multimeter abgleichen) ----------------------------------
constexpr float BUS_FAKTOR      = 1.0f;
constexpr float BUS_OFFSET_V    = 0.0f;
constexpr float STROM_FAKTOR    = 1.0f;
constexpr float STROM_OFFSET_mA = 0.0f;


// Wie viele Messungen bis zum naechsten Durchschnitt zwischengespeichert werden
constexpr uint8_t MAX_MESSUNGEN = (MITTEL_INTERVALL_MS / MESS_INTERVALL_MS) + 2;

// --- Messtask (FreeRTOS) -------------------------------------------------------------
static_assert(MITTEL_INTERVALL_MS  % MESS_INTERVALL_MS   == 0, "Mittel-Intervall muss ein Vielfaches des Mess-Intervalls sein");
static_assert(MELDUNG_INTERVALL_MS % MITTEL_INTERVALL_MS == 0, "Meldungs-Intervall muss ein Vielfaches des Mittel-Intervalls sein");
constexpr uint32_t MITTEL_ZYKLEN  = MITTEL_INTERVALL_MS  / MESS_INTERVALL_MS;    // 10
constexpr uint32_t MELDUNG_ZYKLEN = MELDUNG_INTERVALL_MS / MESS_INTERVALL_MS;    // 120

constexpr uint32_t TASK_STACK_BYTES = 6144;   // Reserve, weil Callbacks (z. B. Serial.printf) in der Task laufen
constexpr uint8_t  TASK_PRIORITAET  = 2;      // hoeher als loop() (1)
constexpr uint8_t  TASK_KERN        = 1;      // Core 1 (wie loop); Core 0 bleibt fuer WLAN frei

// ============================================================================
//  Menues: OLED SSD1306 128x64 (0,96") + Drehgeber (RE)
// ============================================================================

// --- OLED (I2C) -------------------------------------------------------------------
constexpr int      PIN_OLED_SDA  = 10;
constexpr int      PIN_OLED_SCL  = 11;
constexpr uint8_t  OLED_ADRESSE  = 0x3C;        
constexpr uint32_t OLED_TAKT_HZ  = 400000;

// --- Drehgeber (z. B. KY-040) ---------------------------------------------------------
constexpr int     PIN_RE_A       = 4;           // CLK
constexpr int     PIN_RE_B       = 5;           // DT
constexpr int     PIN_RE_TASTER  = 6;           // SW (schaltet nach GND)
constexpr uint8_t RE_SCHRITTE_PRO_RASTUNG = 4;  // KY-040: 4, manche Geber: 2 oder 1
constexpr bool    RE_INVERTIEREN = false;
constexpr uint32_t TASTER_ENTPRELL_MS = 30;

// --- Stromsparen -----------------------------------------------------------------------
constexpr uint32_t CPU_TAKT_MHZ        = 80;     // statt 240 MHz (WLAN laeuft ab 80 MHz)
constexpr int8_t   WLAN_TX_LEISTUNG    = 34;     // in 0,25 dBm: 34 = 8,5 dBm (Standard 78 = 19,5 dBm)
constexpr uint8_t  OLED_KONTRAST       = 60;     // 0..255, weniger Kontrast = weniger Strom
constexpr uint32_t OLED_AUS_NACH_MS    = 60000;  // Display nach 60 s ohne Bedienung/Ereignis aus (0 = nie)

// --- Anzeige ------------------------------------------------------------------------------
constexpr const char* PLATZ_NAME = "Platz";
constexpr uint32_t ANZEIGE_INTERVALL_MS = 250;  // Auffrischen der Menues
constexpr uint32_t START_ANIMATION_MS   = 80;   // Auffrischen des Startbildschirms
constexpr uint32_t START_MINDESTZEIT_MS = 2000; // Startbildschirm mindestens so lange (0 = genau so lange wie der Start)
constexpr uint32_t HINWEIS_DAUER_MS     = 1500; // "Platz 1 abgemeldet"

// --- Benutzer-Anmeldung nach dem Anstecken (Handy anstecken.md) ----------------------------
constexpr uint32_t DIALOG_VERZOEGERUNG_MS = 0;   // so lange nach "angesteckt" wird gefragt
constexpr uint32_t DIALOG_TIMEOUT_MS      = 30000;  // keine Eingabe so lange -> Gast
constexpr uint32_t ZUORDNUNG_TIMEOUT_MS   = 20000;  // Server antwortet nicht -> Gast
constexpr uint32_t GLEICHER_BENUTZER_MS   = 5000;   // wieder angesteckt innerhalb -> gleicher Benutzer

// ============================================================================
//  FE 3: Webclient (WLAN, HTTP, JSON)
// ============================================================================

// --- Identitaet (entspricht handyGarageNumber / stellplatzNumber in der Datenbank) ---
constexpr uint8_t  GARAGE_NUMMER = 1;                // jede Handygarage hat eine eigene Nummer

// --- Senden ----------------------------------------------------------------------------
constexpr uint32_t WEB_SENDE_INTERVALL_MS = 300000;  // alle 5 Minuten (Aenderungen gehen sofort raus)
constexpr uint16_t WEB_PUFFER_EINTRAEGE   = 120;     // Ringpuffer; ist er voll, faellt der aelteste Eintrag weg

// --- WLAN ------------------------------------------------------------------------------
constexpr uint32_t WLAN_START_TIMEOUT_MS  = 15000;   // so lange wartet der Start auf das WLAN
constexpr uint32_t WLAN_NEUVERSUCH_MS     = 15000;   // alle 15 s neu verbinden, solange WLAN fehlt

// --- HTTP ------------------------------------------------------------------------------
constexpr uint16_t HTTP_VERBINDUNG_TIMEOUT_MS = 5000;
constexpr uint16_t HTTP_ANTWORT_TIMEOUT_MS    = 8000;
constexpr size_t   MAX_ANTWORT_BYTES          = 4096; // groessere Antworten werden verworfen
constexpr uint8_t  MAX_BENUTZER               = 20;   // Laenge der Benutzerliste im ESP

// --- Wiederholung bei Fehlern (Backoff verdoppelt sich bis zum Maximum) ----------------
constexpr uint32_t BACKOFF_START_MS       = 2000;
constexpr uint32_t BACKOFF_MAX_MS         = 300000;
constexpr uint32_t RETRY_AFTER_STANDARD_S = 60;       // falls bei 429 kein Retry-After kommt

// --- Webclient-Task (Core 0 bleibt fuer WLAN, TLS braucht viel Stack) ----------------
constexpr uint32_t WEB_TASK_STACK_BYTES = 16384;
constexpr uint8_t  WEB_TASK_PRIORITAET  = 1;
constexpr uint8_t  WEB_TASK_KERN        = 0;

// --- API-Endpunkte: NOCH FESTZULEGEN (Server.md 5.1) -------------------------------------
// Nur hier aendern, sonst nirgends. "/health" gibt es schon (ohne Key, nur UP/DOWN).
constexpr const char* PFAD_GESUNDHEIT    = "/health";
constexpr const char* PFAD_MESSUNG       = "/api/handygarage/measurements";       // Sensordaten + Zeitmeldung
constexpr const char* PFAD_BENUTZERLISTE = "/api/handygarage/users";
constexpr const char* PFAD_ZUORDNEN      = "/api/handygarage/assignments";      // 200 oder 300
constexpr const char* PFAD_ABMELDEN      = "/api/handygarage/logout";
constexpr const char* METHODE_MESSUNG       = "POST";
constexpr const char* METHODE_BENUTZERLISTE = "GET";
constexpr const char* METHODE_ZUORDNEN      = "POST";
constexpr const char* METHODE_ABMELDEN      = "POST";

}  // namespace Konfig