#ifndef SETUP_WEB_H
#define SETUP_WEB_H

#include <ESPAsyncWebServer.h>
#include <LittleFS.h>
#include "DebugLog.h"

extern bool littleFsReady;

inline void sendSetupFile(AsyncWebServerRequest *request, const char *path) {
  if (!littleFsReady || !LittleFS.exists(path)) {
    LOG_ERROR("Setup asset is unavailable in LittleFS: %s", path);
    request->send(503, "text/plain", "Setup page unavailable: LittleFS asset missing");
    return;
  }
  request->send(LittleFS, path, "text/html");
}

inline void redirectSetupWithNotice(AsyncWebServerRequest *request, const String &url,
                                    const String &querySuffix, const String &notice) {
  String redirectUrl = url + querySuffix;
  redirectUrl += querySuffix.length() > 0 ? "&notice=" : "?notice=";
  static const char hex[] = "0123456789ABCDEF";
  for (size_t i = 0; i < notice.length(); ++i) {
    uint8_t c = static_cast<uint8_t>(notice[i]);
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
        (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~') {
      redirectUrl += static_cast<char>(c);
    } else {
      redirectUrl += '%';
      redirectUrl += hex[c >> 4];
      redirectUrl += hex[c & 0x0F];
    }
  }
  request->redirect(redirectUrl);
}

#endif
