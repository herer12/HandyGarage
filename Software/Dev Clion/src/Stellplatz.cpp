#include "Stellplatz.h"
#include "Konfig.h"

Stellplatz::Stellplatz(uint8_t nummer, uint8_t inaAdresse, int pinEin)
    : _nummer(nummer), _sensor(inaAdresse), _pinEin(pinEin) {}

bool Stellplatz::starten(TwoWire &wire) {
  if (_pinEin >= 0) {
    digitalWrite(_pinEin, LOW);                   // erst Pegel setzen, dann Ausgang -> kein kurzes Einschalten
    pinMode(_pinEin, OUTPUT);
    _eingeschaltet = false;                       // Lastmanagement schaltet einzeln ein
  } else {
    _eingeschaltet = true;                        // kein Lastschalter -> Platz ist immer ein
  }
  _einAb_ms = millis();

  const bool ok = _sensor.starten(wire);
  _zustand = ok ? Zustand::FREI : Zustand::FEHLER;
  return ok;
}

Ereignis Stellplatz::messen(uint32_t jetzt) {
  const Messwert m = _sensor.messen();
  Ereignis e = Ereignis::KEINES;

  // --- Sensor antwortet nicht -------------------------------------------------
  if (!m.gueltig) {
    _letzte = m;
    if (_zustand != Zustand::FEHLER && ++_fehlZaehler >= Konfig::AUSFALL_NACH_MESSUNGEN) {
      if (_zustand == Zustand::BELEGT) {          // Steckdauer abschliessen
        _letzteDauer_ms = jetzt - _angestecktAb_ms;
        _hatLetzteDauer = true;
      }
      _zustand = Zustand::FEHLER;
      _ueberZaehler = _unterZaehler = 0;
      e = Ereignis::SENSOR_AUS;
    }
    return e;
  }

  // --- gueltige Messung: fuer den Durchschnitt sammeln -----------------------------
  _fehlZaehler = 0;
  _letzte = m;
  if (_anzahl == 0) _fensterStart_ms = jetzt;
  if (_anzahl < Konfig::MAX_MESSUNGEN) _messungen[_anzahl++] = m;

  if (_zustand == Zustand::FEHLER) {              // Sensor ist wieder da
    _zustand = Zustand::FREI;
    _ueberZaehler = _unterZaehler = 0;
    return Ereignis::SENSOR_WIEDER;
  }

  // --- Platz abgeschaltet (Lastmanagement): kein Strom, aber das Handy steckt noch ---------
  if (!_eingeschaltet) {
    _ueberZaehler = _unterZaehler = 0;
    return e;
  }
  // Direkt nach dem Einschalten handeln PD-Modul und Handy neu aus -> kurz kein Strom
  const bool einschaltSperre = (jetzt - _einAb_ms) < Konfig::EINSCHALT_SPERRE_MS;

  // --- Belegung sofort entscheiden (Hysterese + Entprellung) ------------------------
  // Ein einzelner Ausreisser loest nichts aus. Die Zeit des Ereignisses ist die erste
  // Messung der Folge, also auf 0,5 s genau.
  if (_zustand == Zustand::FREI) {
    if (m.strom_mA >= Konfig::BELEGT_AB_mA) {
      if (_ueberZaehler == 0) _ueberAb_ms = jetzt;
      if (++_ueberZaehler >= Konfig::ANGESTECKT_NACH_MESSUNGEN) {
        _zustand = Zustand::BELEGT;
        _angestecktAb_ms = _ueberAb_ms;
        _ueberZaehler = _unterZaehler = 0;
        e = Ereignis::ANGESTECKT;
      }
    } else {
      _ueberZaehler = 0;
    }
  } else if (_zustand == Zustand::BELEGT) {
    if (m.strom_mA < Konfig::FREI_UNTER_mA && !einschaltSperre) {
      if (_unterZaehler == 0) _unterAb_ms = jetzt;
      if (++_unterZaehler >= Konfig::ABGEZOGEN_NACH_MESSUNGEN) {
        _zustand = Zustand::FREI;
        _letzteDauer_ms = _unterAb_ms - _angestecktAb_ms;
        _hatLetzteDauer = true;
        _ueberZaehler = _unterZaehler = 0;
        e = Ereignis::ABGEZOGEN;
      }
    } else {
      _unterZaehler = 0;
    }
  }
  return e;
}

void Stellplatz::schalten(bool ein, uint32_t jetzt) {
  if (_pinEin < 0) return;                        // kein Lastschalter -> bleibt immer ein
  digitalWrite(_pinEin, ein ? HIGH : LOW);
  if (ein && !_eingeschaltet) {
    _einAb_ms = jetzt;
    _ueberZaehler = _unterZaehler = 0;
  }
  _eingeschaltet = ein;
}

Mittelwert Stellplatz::mittelwertBilden(uint32_t jetzt, Ereignis &ereignis) {
  ereignis = Ereignis::KEINES;
  Mittelwert w;
  w.zeit_ms = jetzt;
  if (_anzahl > 0) {
    float summeU = 0, summeI = 0, summeP = 0;
    for (uint8_t i = 0; i < _anzahl; ++i) {
      summeU += _messungen[i].spannung_V;
      summeI += _messungen[i].strom_mA;
      summeP += _messungen[i].leistung_W;
    }
    w.gueltig    = true;
    w.anzahl     = _anzahl;
    w.spannung_V = summeU / _anzahl;
    w.strom_mA   = summeI / _anzahl;
    w.leistung_W = summeP / _anzahl;
    // frei/belegt entscheidet messen() sofort, der Durchschnitt dient nur Energie und Meldungen
  }
  _anzahl = 0;                                    // Einzelmessungen verwerfen
  _mittelwert = w;
  return w;
}

Meldung Stellplatz::meldungErstellen(uint32_t jetzt) const {
  Meldung m;
  m.platz        = _nummer;
  m.zustand      = _zustand;
  m.werte        = _mittelwert;
  m.steckdauer_s = steckdauer_s(jetzt);
  m.zeit_ms      = jetzt;
  return m;
}

uint32_t Stellplatz::steckdauer_s(uint32_t jetzt) const {
  if (_zustand == Zustand::BELEGT) return (jetzt - _angestecktAb_ms) / 1000;
  return _hatLetzteDauer ? _letzteDauer_ms / 1000 : 0;
}

const char* Stellplatz::zustandText(Zustand z) {
  switch (z) {
    case Zustand::FREI:   return "frei";
    case Zustand::BELEGT: return "belegt";
    default:              return "fehler";
  }
}