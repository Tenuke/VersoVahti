#pragma once
#include <Arduino.h>

// Turvarajat eivat ole pumppujen kasteluasetuksia. Lipukkeen lyhyt elinaika
// rajoittaa myohemmin saapuvia pyyntoja; jokainen lipuke on kertakayttoinen.
const unsigned long WEB_TICKET_MS = 5000;
const unsigned long WEB_JOB_MS = 2000;
const int WEB_TICKET_COUNT = 8;

// Sallitaan vain laitteen nykyiset IPv4-osoitteet (ei mielivaltaista Hostia).
// Tama torjuu myos DNS rebinding -pyyntoja. mDNS/valityspalvelin on jatkovaihe.
bool webHostAllowed(const String& host, const String& home, const String& ap) {
  return (home.length() && (host == home || host == home + ":80")) ||
         (ap.length() && (host == ap || host == ap + ":80"));
}

bool webOriginAllowed(const String& origin, const String& host) {
  String normalized = host;
  if (normalized.endsWith(":80"))
    normalized.remove(normalized.length() - 3);
  return origin == "http://" + normalized || origin == "http://" + normalized + ":80";
}

// Unsigned-erotus toimii myos millis-laskurin kiertyessa. Rajalla lipuke vanhenee.
bool webTicketFresh(unsigned long now, unsigned long issued) {
  return now - issued < WEB_TICKET_MS;
}

bool webJobFresh(unsigned long now, unsigned long received) {
  return now - received < WEB_JOB_MS;
}

// API-skeemat ovat litteita objekteja. Syvyysraja tarkistetaan ENNEN cJSONia,
// jotta vihamielinen sisakkainen JSON ei kuluta loop-tehtavan pinoa rekursiolla.
// Tama ei korvaa JSON-parseria: syntaksi ja tyypit tarkistetaan edelleen cJSONilla.
bool webFlatBody(const String& body) {
  bool quoted = false, escaped = false;
  int depth = 0;
  bool objectSeen = false;
  for (size_t i = 0; i < body.length(); i++) {
    char c = body[i];
    if (quoted) {
      if (escaped) {
        if (c == 'u' && body.substring(i, i + 5) == "u0000") return false;
        escaped = false;
      }
      else if (c == '\\') escaped = true;
      else if (c == '"') quoted = false;
      continue;
    }
    if (c == '"') quoted = true;
    else if (c == '[' || c == ']') return false;
    else if (c == '{') {
      if (objectSeen || ++depth != 1) return false;
      objectSeen = true;
    } else if (c == '}') {
      if (--depth != 0) return false;
    }
  }
  return objectSeen && depth == 0 && !quoted;
}

// Kaytto vain kiintean mittaisille tunnisteille. Verrataan kaikki tavut, jotta
// ensimmaisen eroavan merkin sijainti ei vaikuta silmukan pituuteen.
bool webTokenMatches(const char* expected, const String& supplied) {
  if (supplied.length() != 32 || strlen(expected) != 32)
    return false;
  unsigned char difference = 0;
  for (int i = 0; i < 32; i++)
    difference |= (unsigned char)expected[i] ^ (unsigned char)supplied[i];
  return difference == 0;
}
