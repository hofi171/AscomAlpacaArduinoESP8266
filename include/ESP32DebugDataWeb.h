#ifndef CCD1C07C_F2A6_4749_AC84_07148CBEE208
#define CCD1C07C_F2A6_4749_AC84_07148CBEE208

#ifndef MAX_NAME_LENGTH 
#define MAX_NAME_LENGTH 25
#endif 

#include <ESPAsyncWebServer.h>
#include "DebugLog.h"
#include "ESP32DebugData.h"

class ESP32DebugDataWeb
{
    private:


public:

void handleDebugData(AsyncWebServerRequest *request)
{
    if (ESP.getFreeHeap() < 8000) {
        static const char lowMemoryPage[] PROGMEM =
            "<html><body><h2>Debug page temporarily unavailable</h2>"
            "<p>Device memory is low. Please retry in a few seconds.</p></body></html>";
        request->send_P(503, "text/html", lowMemoryPage);
        return;
    }

    AsyncResponseStream *response = request->beginResponseStream("text/html", 256);
    if (response == nullptr) {
        request->send(503, "text/plain", "Insufficient memory to create debug response");
        return;
    }
    response->print("<html><head><title>Debug Data</title></head><body>");
    response->print("<h1>Debug Data</h1>");

    bool hasDebugData = false;

    for (uint32_t bufferItem = 0; bufferItem < DebugBufferSize; bufferItem++) {
        const ESP32DebugData &data = debugDataBuffer[bufferItem];

        if (data.milliseconds > 0) {
        if(!hasDebugData) {
            response->print("<table border=\"1\" cellspacing=\"0\" cellpadding=\"0\"><tr>");
            response->print("<td>Time</td><td>Error Code</td><td>Parameter 1</td><td>Parameter 2</td><td>Parameter 3</td><td>Parameter 4</td></tr>");
            
        }
        hasDebugData = true;
        
        response->print("<td>");
        response->print(data.milliseconds);
        response->print("</td><td>");
        response->print(data.ErrorCode);
        response->print("</td><td>");
        response->print(data.Parameter1);
        response->print("</td><td>");
        response->print(data.Parameter2);
        response->print("</td><td>");
        response->print(data.Parameter3);
        response->print("</td><td>");
        response->print(data.Parameter4);
        response->print("</td></tr>");
        }
    }

    if (!hasDebugData) {
        response->print("<p>No debug data available.</p>");
    }else{
        
        response->print("</table>");
        response->print("Current Time: ");
        response->print(millis());
        response->print("ms</p>");
    }

    response->print("</body></html>");
    request->send(response);
}

public:
    ESP32DebugDataWeb() {}
    ~ESP32DebugDataWeb() {}

    void registerWebHandlers(AsyncWebServer &server)
    {
        LOG_DEBUG("Registering debug web handler");
        server.on("/debug", HTTP_GET, [this](AsyncWebServerRequest *request){ this->handleDebugData(request); });
       
    }



};


#endif /* CCD1C07C_F2A6_4749_AC84_07148CBEE208 */
