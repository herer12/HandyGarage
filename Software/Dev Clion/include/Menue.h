#pragma once
#include <Arduino.h>
#include <U8g2lib.h>
#include <functional>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "Konfig.h"
#include "Drehgeber.h"
#include "Belegungserkennung.h"
#include "Webclient.h"

// ============================================================================
//  Menues fuer das OLED (SSD1306 128x64) bedient mit Drehgeber (RE)
//
//    Startbildschirm  Ladebalken, der den echten Start des Systems zeigt
//    Hauptmenue       alle Plaetze mit angesteckt / frei, RE drehen = waehlen, druecken = oeffnen
//    Steckplatz       Benutzer, Energie, Steckdauer + 2 Knoepfe: Abmelden | Zurueck
//                     (ganz links drehen = Benutzerzeile, druecken = neu anmelden)
//    Anmeldung        5 s nach dem Anstecken: Benutzerliste + "Als Gast", bestaetigen,
//                     Zuordnung an den Server (200 / 300), nach 30 s ohne Eingabe Gast
//
//  Benutzung (siehe Dev.ino):
//    setup():  menue.starten();
//              menue.startFortschritt(40, "Sensoren");  ... je Startschritt
//              menue.startAbschliessen();
//    loop():   menue.aktualisieren();     // oft aufrufen, NICHT mit delay(5000) blockieren
// ============================================================================
class Menue {
 public:
  using AbmeldenCallback = std::function<void(uint8_t platz)>;

  explicit Menue(Belegungserkennung &belegung);

  // Drehgeber + Display starten, Startbildschirm mit 0 % zeigen.
  // Rueckgabe false = Display antwortet nicht (das System laeuft trotzdem weiter).
  bool starten();

  // Startbildschirm: Fortschritt 0..100 und Text des aktuellen Startschritts.
  void startFortschritt(uint8_t prozent, const char *text);

  // System ist oben: Balken auf 100 %, danach wechselt die Anzeige ins Hauptmenue.
  void startAbschliessen();

  // Eingaben lesen, Energie mitzaehlen, Anzeige auffrischen.
  void aktualisieren();

  // Benutzername pro Platz (vom Server / der Anmeldung). Standard: "Gast".
  void benutzerSetzen(uint8_t platz, const char *name);
  void benutzerLoeschen(uint8_t platz);                  // zurueck auf "Gast"

  // Wird aufgerufen, wenn im Steckplatz-Menue "Abmelden" bestaetigt wurde.
  void beiAbmelden(AbmeldenCallback callback);

  // Ohne Webclient gibt es keine Benutzer-Anmeldung (alle Plaetze bleiben "Gast").
  void webclientSetzen(Webclient &web);

  // Ereignis von FE1 (angesteckt, abgezogen, Sensor aus/wieder da) weitergeben.
  // Darf aus der Messtask aufgerufen werden: kurz, blockiert nie (Queue).
  // Verarbeitet wird es im naechsten aktualisieren(), die Anzeige springt sofort um.
  void ereignis(Ereignis e, uint8_t platz);

 private:
  enum class Ansicht : uint8_t { START, HAUPTMENUE, STECKPLATZ,
                                 BENUTZERWAHL, BESTAETIGEN, ANMELDEN, VERGEBEN };
  enum class Knopf   : uint8_t { BENUTZER, ABMELDEN, ZURUECK };

  struct PlatzInfo {
    char     benutzer[48] = "Gast";
    float    energie_Wh   = 0.0f;                 // seit dem Anstecken
    bool     belegt       = false;                // laut letztem Ereignis steckt ein Handy
    uint32_t mittelwertZeit_ms = 0;               // zuletzt eingerechneter 5-s-Mittelwert
    char     userId[40]   = "";                   // leer = Gast
    bool     zugeordnet   = false;                // Anmeldung fuer das aktuelle Handy ist erledigt

    // Anmeldung
    bool     wahlOffen    = false;                // wartet auf den Anmelde-Dialog
    uint32_t wahlAb_ms    = 0;                    // ab dann wird gefragt
    bool     hatLetzten   = false;                // fuer "wieder angesteckt innerhalb 5 s"
    uint32_t frei_ms      = 0;
    char     letzteId[40] = "";
    char     letzterName[48] = "";
  };

  struct EreignisEintrag {
    Ereignis ereignis;
    uint8_t  platz;
  };
  static constexpr UBaseType_t EREIGNIS_QUEUE_LAENGE = 16;

  // --- Logik ---
  void ereignisseVerarbeiten(uint32_t jetzt);     // Queue leeren: Anstecken/Abziehen
  void energieNachfuehren();
  void angesteckt(uint8_t platz, uint32_t jetzt);
  void abgezogen(uint8_t platz, uint32_t jetzt);
  void dialogNachfuehren(uint32_t jetzt);
  void dialogStarten(uint8_t platz);
  void dialogBeenden(const char *hinweis);
  void eingabeDialog(int8_t drehung, bool klick);
  void zuordnungSenden(bool gast);
  void angemeldet(bool gast);
  void hinweisZeigen(const char *text);
  void gewaehlterName(char *ziel, size_t groesse) const;
  uint8_t eintraege() const { return (uint8_t)(_benutzerAnzahl + 1); }   // + "Als Gast"
  void eingabe(int8_t drehung, bool klick);
  void scrollAnpassen();
  void abmelden(uint8_t platz);
  bool abmeldenMoeglich(uint8_t platz) const;

  // --- Zeichnen ---
  void zeichnen();
  void zeichneStart();
  void zeichneHauptmenue();
  void zeichneSteckplatz();
  void zeichneHinweis();
  void zeichneDialogTitel(bool mitZeit);
  void zeichneBenutzerwahl();
  void zeichneBestaetigen();
  void zeichneAnmelden();
  void zeichneVergeben();
  void zeichneKnopf(int x, const char *text, bool gewaehlt, bool aktiv);
  void textRechts(int xRechts, int yBasis, const char *text);
  void kuerzen(const char *quelle, char *ziel, size_t groesse, int maxBreite);
  static const char *statusText(Zustand z);

  Belegungserkennung &_belegung;
  U8G2                _u8g2;                 // SSD1306 128x64, Aufbau in starten() (eigener Wire1-Callback)
  Drehgeber           _re;
  AbmeldenCallback    _abmelden;
  Webclient          *_web = nullptr;
  QueueHandle_t       _ereignisse = nullptr;

  bool     _displayDa = false;
  Ansicht  _ansicht   = Ansicht::START;
  Knopf    _knopf     = Knopf::ZURUECK;
  uint8_t  _auswahl   = 0;        // 0-basiert, Zeile im Hauptmenue
  uint8_t  _scroll    = 0;        // erste sichtbare Zeile
  uint8_t  _aktPlatz  = 1;        // 1-basiert, geoeffneter Steckplatz

  // Startbildschirm
  uint8_t  _startProzent = 0;
  char     _startText[24] = "Start";
  bool     _startFertig  = false;
  uint32_t _startZeit_ms = 0;

  // Hinweis ("Platz 1 abgemeldet")
  bool     _hinweisAktiv   = false;
  uint32_t _hinweisBis_ms  = 0;
  char     _hinweisText[40] = "";

  // Anmelde-Dialog (immer nur fuer einen Platz, die anderen warten)
  uint8_t  _dlgPlatz    = 0;      // 0 = kein Dialog
  uint32_t _dlgBis_ms   = 0;      // Timeout der aktuellen Seite
  uint8_t  _dlgAuswahl  = 0;      // Zeile in der Benutzerliste
  uint8_t  _dlgScroll   = 0;
  uint8_t  _dlgWahl     = 0;      // gewaehlter Eintrag (== _benutzerAnzahl -> Gast)
  bool     _dlgJa       = true;   // Bestaetigen: Ja gewaehlt
  bool     _dlgGast     = false;  // laufende Zuordnung ist fuer den Gast
  bool     _listeDa     = false;  // Antwort auf die Benutzerliste ist da (oder Fehler)
  bool     _listeFehler = false;
  char     _vergebenInfo[40] = "";
  Benutzer _benutzer[Konfig::MAX_BENUTZER];
  size_t   _benutzerAnzahl = 0;

  bool     _neuZeichnen = true;
  uint32_t _letzteZeichnung_ms = 0;
  uint32_t _letzteAktivitaet_ms = 0;   // Stromsparen: Display nach Ruhezeit aus
  bool     _displayAus = false;

  PlatzInfo _info[Konfig::ANZAHL_PLAETZE];
};