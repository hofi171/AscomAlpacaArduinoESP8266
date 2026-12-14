// You can also set default log level by defining macro (default: INFO)
// Levels: TRACE, DEBUG, INFO, WARN, ERROR, FATAL
#define DEBUG_LOG_LEVEL LOG_LEVEL_DEBUG
#include "DebugLog.h"

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h> //https://arduinojson.org/v5/api/

// #include <ESP8266WiFi.h>
#include <WiFiClient.h>
// #include <ESPAsyncWebServer.h>
#include <ESP8266mDNS.h>
#include <EEPROM.h>
#include <LittleFS.h>

#include "DebugLog.h"
#include "ESP32DebugData.h"
#include "ESP32DebugDataWeb.h"
#include "ExtendedGPIO.h"

#include "alpaca_api/Alpaca_Errors.h"
#include "alpaca_api/Alpaca_Management.h"
#include "alpaca_api/Alpaca_Discovery.h"
#include "WiFi_Config.h"

// Number of decimal digits to round switch values returned via the Alpaca API.
// Adjust as needed — applies to GetSwitchValue, GetMinSwitchValue,
// GetMaxSwitchValue, and GetSwitchStep.
const int SWITCH_VALUE_DECIMAL_DIGITS = 1;

#include "implementation/ArduinoFocuser.h"
#include "implementation/ArduinoSwitch.h"
#include "implementation/ArduinoDome.h"
#include "implementation/ArduinoSafetyMonitor.h"
#include "implementation/ArduinoCoverCalibrator.h"

#define HOSTNAME "Arduino-Alpaca-Dome" // Change this to your desired hostname

const char *ssid;
const char *password;
const char *hostname = HOSTNAME;

AsyncWebServer server(80); // default HTTP port for Alpaca API is 80
bool littleFsReady = false;
ExtendedGPIO extendedGPIO;

AlpacaManagement *management = new AlpacaManagement();
AlpacaDiscovery *discovery = nullptr; // Will be initialized after WiFi connection
WiFiConfig wifiConfig; // WiFi configuration manager

ESP32DebugDataWeb *debugDataWeb = nullptr;

ArduinoFocuser *focuser = nullptr;
ArduinoSwitch *switchDevice = nullptr;
ArduinoDome *dome = nullptr;
ArduinoSafetyMonitor *safetyMonitor = nullptr;
ArduinoCoverCalibrator *coverCalibrator = nullptr;

const int ledPin = 2; // GPIO2 is the built-in LED on most ESP8266 boards

// define here the devicetype
//#define IS_ALPACA_FOCUSER_DEVICE
#define IS_ALPACA_SWITCH_DEVICE
//#define IS_ALPACA_DOME_DEVICE
//#define IS_ALPACA_SAFETY_MONITOR_DEVICE
//#define IS_ALPACA_COVER_CALIBRATOR_DEVICE

void setup()
{
  
  AddDebugData(INFO_MSG, 0);

  LOG_INFO("Start Setup");
  pinMode(ledPin, OUTPUT);
  LOG_INFO("Pin mode set for LED pin %d", ledPin);
  Serial.begin(115200);
  EEPROM.begin(2048);

  littleFsReady = LittleFS.begin();
  if (!littleFsReady) {
    LOG_ERROR("LittleFS mount failed; setup pages will be unavailable");
  } else {
    server.serveStatic("/assets/", LittleFS, "/assets/").setCacheControl("max-age=86400");
    LOG_INFO("LittleFS mounted");
  }

  // GPIO4/GPIO5 
  if (extendedGPIO.begin(4, 5)) {
    LOG_INFO("MCP23017 initialized at I2C address 0x20");
  } else {
    LOG_WARN("MCP23017 not found at I2C address 0x20; expander pins are unavailable");
  }
  
  // Load WiFi credentials from EEPROM (if available)
  String wifiSSID;
  String wifiPassword;
  
  if (wifiConfig.loadFromEEPROM() && wifiConfig.hasConfig()) {
    wifiSSID = wifiConfig.getSSID();
    wifiPassword = wifiConfig.getPassword();
    LOG_INFO("Using WiFi credentials from EEPROM");
  
  
  WiFi.mode(WIFI_STA);
  WiFi.hostname(hostname); // Set the device hostname
  WiFi.begin(wifiSSID.c_str(), wifiPassword.c_str());

  // Wait for connection with timeout
  LOG_INFO("Wait for connection");
  int timeout_counter = 0;
  const int timeout_limit = 20; // 10 seconds timeout (20 * 500ms)
  
  while (WiFi.status() != WL_CONNECTED && timeout_counter < timeout_limit)
  {
    delay(500);
    LOG_INFO(".");
    timeout_counter++;
  }
}
  else {
    LOG_WARN("No valid WiFi credentials found in EEPROM. Please connect to the device's Access Point and configure WiFi settings.");
    AddDebugData(WARN_NO_WIFI_CREDENTIALS, 0);
    wifiSSID = ""; // Empty SSID will trigger AP mode
  }
  // Check if connection was successful
  if (WiFi.status() == WL_CONNECTED) {
    LOG_INFO("");
    LOG_INFO("Connected to %s", wifiSSID.c_str());
    LOG_INFO("IP address: %s", WiFi.localIP().toString().c_str());
    LOG_INFO("Hostname: %s.local", hostname);

  } else {
    // Connection failed - start AP mode
    LOG_WARN("Failed to connect to WiFi network: %s", wifiSSID.c_str());
    LOG_INFO("Starting Access Point mode...");
    AddDebugData(WARN_WIFI_FAILED_TO_CONNECT, 0);
    WiFi.mode(WIFI_AP);
    
    // Create AP name from hostname
    String apSSID = String(hostname);
    
    // Start AP without password
    bool apStarted = WiFi.softAP(apSSID.c_str());
    
    if (apStarted) {
      IPAddress apIP = WiFi.softAPIP();
      LOG_INFO("Access Point started successfully");
      LOG_INFO("AP SSID: %s", apSSID.c_str());
      LOG_INFO("AP IP address: %s", apIP.toString().c_str());
      LOG_INFO("Connect to '%s' WiFi network and access at http://%s", apSSID.c_str(), apIP.toString().c_str());
    } else {
      LOG_ERROR("Failed to start Access Point");
    }
  }

  try
  {
    
    LOG_INFO("Start Debug Web->registerDebugDataHandler(server);");
    debugDataWeb = new ESP32DebugDataWeb();
    debugDataWeb->registerWebHandlers(server);    
    LOG_INFO("Done Debug Web->registerDebugDataHandler(server);");

    LOG_INFO("Start management->registerManagementHandlers(server);");
    management->registerManagementHandlers(server);
    LOG_INFO("Done management->registerManagementHandlers(server);");

    // ### DEVICE TYPE ARDUINO FOCUSER DEVICE ###
    #ifdef IS_ALPACA_FOCUSER_DEVICE
    LOG_INFO("Start focuser = new ArduinoFocuser(...);");
    focuser = new ArduinoFocuser(HOSTNAME, 0, "Arduino Alpaca Focuser based on ESP8266", server);
    LOG_INFO("Done focuser = new ArduinoFocuser(...);");
    server.on("/api/ui/focuser/data", HTTP_GET, [](AsyncWebServerRequest *request) {
      if (focuser == nullptr) {
        request->send(503, "application/json", "{\"error\":\"Focuser is unavailable\"}");
        return;
      }
      focuser->sendSetupData(request);
    });

    LOG_INFO("Start management->registerDevice(...);");
    management->registerDevice(server, focuser->GetDeviceName(), focuser->GetDeviceType(), focuser->GetDeviceNumber(), focuser);
    LOG_INFO("Done management->registerDevice(...);");
    #endif

    // ### DEVICE TYPE ARDUINO SWITCH DEVICE ###
    #ifdef IS_ALPACA_SWITCH_DEVICE
    LOG_INFO("Start switchDevice = new ArduinoSwitch(...);");
    switchDevice = new ArduinoSwitch(HOSTNAME, 0, "Arduino Alpaca Switch based on ESP8266", server, 11, false);
    LOG_INFO("Done switchDevice = new ArduinoSwitch(...);");
    server.on("/api/ui/switch/data", HTTP_GET, [](AsyncWebServerRequest *request) {
      if (switchDevice == nullptr) {
        request->send(503, "application/json", "{\"error\":\"Switch is unavailable\"}");
        return;
      }
      switchDevice->sendSetupData(request);
    });
    server.on("/api/ui/switch/status", HTTP_GET, [](AsyncWebServerRequest *request) {
      if (switchDevice == nullptr) {
        request->send(503, "application/json", "{\"error\":\"Switch is unavailable\"}");
        return;
      }
      switchDevice->sendSetupStatus(request);
    });
    server.on("/api/ui/switch/debug", HTTP_GET, [](AsyncWebServerRequest *request) {
      if (switchDevice == nullptr) {
        request->send(503, "application/json", "{\"error\":\"Switch is unavailable\"}");
        return;
      }
      switchDevice->sendDebugData(request);
    });
    
    LOG_INFO("Start management->registerDevice(...);");
    management->registerDevice(server, switchDevice->GetDeviceName(), switchDevice->GetDeviceType(), switchDevice->GetDeviceNumber(), switchDevice);
    LOG_INFO("Done management->registerDevice(...);");
    #endif

    // ### DEVICE TYPE ARDUINO DOME DEVICE ###
    #ifdef IS_ALPACA_DOME_DEVICE
    LOG_INFO("Start dome = new ArduinoDome(...);");
    // pin 5= shutter open drive, pin 4= shutter close drive, pin 3= shutter open sensor, pin 2= shutter close sensor
    dome = new ArduinoDome(HOSTNAME, 0, "Arduino Alpaca Dome based on ESP8266", server, true, false, -1, -1, -1, 5, 4, 3, 2, -1); 
    LOG_INFO("Done dome = new ArduinoDome(...);");
    server.on("/api/ui/dome/data", HTTP_GET, [](AsyncWebServerRequest *request) {
      if (dome == nullptr) {
        request->send(503, "application/json", "{\"error\":\"Dome device is unavailable\"}");
        return;
      }
      dome->sendSetupData(request);
    });

    LOG_INFO("Start management->registerDevice(...) dome;");
    management->registerDevice(server, dome->GetDeviceName(), dome->GetDeviceType(), dome->GetDeviceNumber(), dome);
    LOG_INFO("Done management->registerDevice(...) dome;");
    #endif

    // ### DEVICE TYPE ARDUINO Safety Monitor DEVICE ###
    #ifdef IS_ALPACA_SAFETY_MONITOR_DEVICE
    LOG_INFO("Start safetyMonitor = new ArduinoSafetyMonitor(...);");
    safetyMonitor = new ArduinoSafetyMonitor(HOSTNAME, 0, "Arduino Alpaca Safety Monitor based on ESP8266", server, -1, dome); // Pass dome pointer to safety monitor
    LOG_INFO("Done safetyMonitor = new ArduinoSafetyMonitor(...);");
    server.on("/api/ui/safetymonitor/data", HTTP_GET, [](AsyncWebServerRequest *request) {
      if (safetyMonitor == nullptr) {
        request->send(503, "application/json", "{\"error\":\"Safety Monitor is unavailable\"}");
        return;
      }
      safetyMonitor->sendSetupData(request);
    });

    LOG_INFO("Start management->registerDevice(...) safetyMonitor;");
    management->registerDevice(server, safetyMonitor->GetDeviceName(), safetyMonitor->GetDeviceType(), safetyMonitor->GetDeviceNumber(), safetyMonitor);
    LOG_INFO("Done management->registerDevice(...) safetyMonitor;");
    #endif

    // ### DEVICE TYPE ARDUINO Cover Calibrator DEVICE ###
    #ifdef IS_ALPACA_COVER_CALIBRATOR_DEVICE
    LOG_INFO("Start coverCalibrator = new ArduinoCoverCalibrator(...);");
    // Default initialization: relay on pin 12, servo on pin 13 (cover control), no sensors
    // Use defaults for relay_pin=-1, cover_open_pin=-1, cover_close_pin=-1, relay_inverted=false, use_servo=false
    coverCalibrator = new ArduinoCoverCalibrator(HOSTNAME, 0, "Arduino Alpaca Cover Calibrator based on ESP8266", server);
    LOG_INFO("Done coverCalibrator = new ArduinoCoverCalibrator(...);");
    server.on("/api/ui/covercalibrator/data", HTTP_GET, [](AsyncWebServerRequest *request) {
      if (coverCalibrator == nullptr) {
        request->send(503, "application/json", "{\"error\":\"Cover Calibrator is unavailable\"}");
        return;
      }
      coverCalibrator->sendSetupData(request);
    });

    LOG_INFO("Start management->registerDevice(...) coverCalibrator;");
    management->registerDevice(server, coverCalibrator->GetDeviceName(), coverCalibrator->GetDeviceType(), coverCalibrator->GetDeviceNumber(), coverCalibrator);
    LOG_INFO("Done management->registerDevice(...) coverCalibrator;");
    #endif
  
  }
  catch (const std::exception &e)
  {
    LOG_ERROR("Error in management setup: %s", e.what());
  }

  try
  {
    LOG_INFO("Start server.begin();");
    server.begin();
    LOG_INFO("Done server.begin();");
    LOG_INFO("HTTP server started");
  }
  catch (const std::exception &e)
  {
    LOG_ERROR("Error starting server: %s", e.what());
  }

  // Start Alpaca Discovery - must be after WiFi is fully connected
  try
  {
    LOG_INFO("Start discovery->begin();");
    delay(100); // Small delay to ensure WiFi is stable
    discovery = new AlpacaDiscovery(80);
    if (discovery->begin())
    {
      LOG_INFO("Alpaca Discovery initialized successfully");
    }
    else
    {
      LOG_ERROR("Failed to initialize Alpaca Discovery");
    }
  }
  catch (const std::exception &e)
  {
    LOG_ERROR("Error in discovery: %s", e.what());
  }
}

void loop(void)
{
  static unsigned long lastMcpStatusLogMs = 0;
  unsigned long currentTimeMs = millis();
  if (currentTimeMs - lastMcpStatusLogMs >= 10000UL) {
    lastMcpStatusLogMs = currentTimeMs;
    LOG_INFO("MCP23017 status: %s", extendedGPIO.isAvailable() ? "Connected" : "Disconnected");
  }

  // ### DEVICE TYPE ARDUINO FOCUSER DEVICE ###
  #ifdef IS_ALPACA_FOCUSER_DEVICE
  if (focuser != nullptr)
  {
    focuser->update();
  }
  #endif

  // ### DEVICE TYPE ARDUINO SWITCH DEVICE ###
  #ifdef IS_ALPACA_SWITCH_DEVICE
  if (switchDevice != nullptr)
  {
    switchDevice->update();
  }
  #endif

  // ### DEVICE TYPE ARDUINO DOME DEVICE ###
  #ifdef IS_ALPACA_DOME_DEVICE  
  if (dome != nullptr)
  {
  dome->update(); // Update dome state (handles movement and shutter control)
  }
  #endif

  // ### DEVICE TYPE ARDUINO Cover Calibrator DEVICE ###
  #ifdef IS_ALPACA_COVER_CALIBRATOR_DEVICE
    if (coverCalibrator != nullptr){
  coverCalibrator->update(); // Update cover calibrator state (handles cover and relay control)
  }
  #endif

  // Handle Alpaca Discovery requests
  if (discovery != nullptr)
  {
    discovery->handleDiscovery();
  }
  //delay(2); // Small delay to prevent watchdog timer issues
}
