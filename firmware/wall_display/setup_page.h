// The page on which the display is set up from a phone, on the display's own Wi-Fi.
#pragma once
#include <DNSServer.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>
#include <esp_random.h>

#include "config.h"

struct Settings {
  String wifi, password, address, zone;
  uint16_t minutes = FIRST_MINUTES;
  bool ready() const { return !wifi.isEmpty() && !address.isEmpty(); }
};

inline void loadSettings(Settings& s) {
  Preferences store;
  store.begin("display", false);
  s.wifi = store.getString("wifi", "");
  s.password = store.getString("password", "");
  s.address = store.getString("address", FIRST_ADDRESS);
  s.zone = store.getString("zone", FIRST_ZONE);
  s.minutes = store.getUShort("minutes", FIRST_MINUTES);
  store.end();
}

inline bool saveSettings(const Settings& s) {
  Preferences store;
  if (!store.begin("display", false)) return false;
  store.putString("wifi", s.wifi);
  store.putString("password", s.password);
  store.putString("address", s.address);
  store.putString("zone", s.zone);
  const bool good = store.putUShort("minutes", s.minutes) > 0;
  store.end();
  return good;
}

// "192.168.1.50", "receiver.local" or "192.168.1.50:8080", with nothing around it
inline bool goodAddress(const String& a) {
  if (a.isEmpty() || a.length() > 80) return false;
  for (const char c : a) if (!isalnum(static_cast<unsigned char>(c)) && c != '.' && c != '-' && c != ':') return false;
  return true;
}
inline bool goodZone(const String& z) {
  if (z.length() < 4 || z.length() > 60) return false;
  for (const char c : z) if (c <= ' ' || c > '~') return false;
  return true;
}

class SetupPage {
 public:
  static constexpr const char* kWifiName = "WallDisplay";

  // Starts the Wi-Fi with a new password each time. It is only shown on the screen.
  bool begin(const Settings& now) {
    settings_ = now;
    WiFi.mode(WIFI_AP);
    const char letters[] = "abcdefghjkmnpqrstuvwxyz23456789";
    password_ = "";
    for (int i = 0; i < 10; i++) password_ += letters[esp_random() % (sizeof(letters) - 1)];
    if (!WiFi.softAP(kWifiName, password_.c_str())) return false;
    dns_.start(53, "*", WiFi.softAPIP());  // so that phones open the page by themselves
    server_.on("/", HTTP_GET, [this]() { page(""); });
    server_.on("/save", HTTP_POST, [this]() { save(); });
    server_.onNotFound([this]() {
      server_.sendHeader("Location", "http://" + WiFi.softAPIP().toString() + "/");
      server_.send(302, "text/plain", "");
    });
    server_.begin();
    return true;
  }
  const String& password() const { return password_; }
  String address() const { return WiFi.softAPIP().toString(); }

  // Call this often. Returns true once something was saved.
  bool work() {
    dns_.processNextRequest();
    server_.handleClient();
    return saved_;
  }

 private:
  static String safe(const String& text) {
    String out;
    for (const char c : text) {
      if (c == '&') out += "&amp;";
      else if (c == '<') out += "&lt;";
      else if (c == '"') out += "&quot;";
      else out += c;
    }
    return out;
  }

  static String field(const char* label, const char* name, const String& value, const char* more, const char* help) {
    return String("<label>") + label + "<input name=\"" + name + "\" value=\"" + safe(value) + "\" " + more + "></label><p>" + help + "</p>";
  }

  void page(const char* problem) {
    String p = "<!DOCTYPE html><html lang=\"en\"><meta charset=\"utf-8\"><meta name=\"viewport\" content=\"width=device-width\"><title>Wall display</title>"
               "<style>body{font:17px sans-serif;max-width:26em;margin:1em auto;padding:0 1em}label{display:block;font-weight:bold;margin-top:1em}"
               "input,button{font:inherit;box-sizing:border-box;width:100%;padding:.5em}p{margin:.3em 0;color:#555}button{margin:1.5em 0}.bad{color:#b00020}</style>"
               "<h1>Wall display</h1>";
    if (problem[0]) p += String("<p class=\"bad\">") + problem + "</p>";
    p += "<form method=\"post\" action=\"/save\">";
    p += field("Home Wi-Fi", "wifi", settings_.wifi, "maxlength=\"32\" required", "The one that the receiver is on, 2.4 GHz.");
    p += field("Its password", "password", "", "type=\"password\" maxlength=\"63\"", settings_.wifi.isEmpty() ? "" : "Leave empty to keep the old one.");
    p += field("The receiver's address", "address", settings_.address, "maxlength=\"80\" required autocapitalize=\"none\"", "On the receiver's screen, after the word Home. For example 192.168.1.50");
    p += field("Minutes between updates", "minutes", String(settings_.minutes), "type=\"number\" min=\"5\" max=\"240\" required", "A longer time makes the battery last longer.");
    p += field("Time zone", "zone", settings_.zone, "maxlength=\"60\" required", "India is IST-5:30");
    p += "<button>Save</button></form></html>";
    server_.send(problem[0] ? 400 : 200, "text/html", p);
  }

  void save() {
    Settings next = settings_;
    next.wifi = server_.arg("wifi");
    const String password = server_.arg("password");
    next.address = server_.arg("address");
    next.zone = server_.arg("zone");
    next.address.trim();
    if (next.address.startsWith("http://")) next.address.remove(0, 7);
    while (next.address.endsWith("/")) next.address.remove(next.address.length() - 1);
    next.zone.trim();
    const long minutes = server_.arg("minutes").toInt();
    if (next.wifi.isEmpty() || next.wifi.length() > 32) return page("The Wi-Fi name must have 1 to 32 letters.");
    if (!password.isEmpty() && (password.length() < 8 || password.length() > 63)) return page("The Wi-Fi password must have 8 to 63 letters.");
    if (!goodAddress(next.address)) return page("That does not look like an address.");
    if (minutes < LEAST_MINUTES || minutes > MOST_MINUTES) return page("The minutes must be from 5 to 240.");
    if (!goodZone(next.zone)) return page("That does not look like a time zone.");
    // The password of the old Wi-Fi is not for a new one.
    if (!password.isEmpty() || next.wifi != settings_.wifi) next.password = password;
    next.minutes = minutes;
    if (!saveSettings(next)) return page("The display could not keep this. Try again.");
    server_.send(200, "text/html", "<!DOCTYPE html><meta name=\"viewport\" content=\"width=device-width\"><h1>Saved</h1><p>The display now shows your sensors, or says what is wrong.</p>");
    saved_ = true;
  }

  Settings settings_;
  String password_;
  WebServer server_{80};
  DNSServer dns_;
  bool saved_ = false;
};
