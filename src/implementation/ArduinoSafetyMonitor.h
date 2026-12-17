#ifndef ARDUINO_SAFETY_MONITOR_H
#define ARDUINO_SAFETY_MONITOR_H

#include <EEPROM.h>
#include <ESP8266WiFi.h>
#include <ArduinoJson.h>
#include "SetupWeb.h"
#include "ExtendedGPIO.h"
#include "alpaca_api/Alpaca_Device_SafetyMonitor.h"

/**
 * @file ArduinoSafetyMonitor.h
 * @brief Example implementation of SafetyMonitor device
 * 
 * This example demonstrates how to create a concrete SafetyMonitor device
 * by extending the AlpacaDeviceSafetyMonitor class and implementing the
 * safety checking logic.
 */

class ArduinoSafetyMonitor : public AlpacaDeviceSafetyMonitor {
private:
  // Dedicated range after Dome and CoverCalibrator settings.
  // Address 368: valid marker (2 bytes, uint16_t)
  // Address 370: safetySensorPin (4 bytes, int)
  static const int SM_EEPROM_VALID_ADDR      = 368;
  static const int SM_EEPROM_SENSOR_PIN_ADDR = 370;
  static const uint16_t SM_VALID_MARKER      = 0x5AFE;

  // WiFi configuration manager - NOTE: WiFi settings are managed through Dome setup page
  // WiFiConfig wifiConfig;

  // Example: Pin connected to a safety sensor
  int safetySensorPin;

  bool isSupportedSensorPin(int pin) const {
    return pin == -1 || (pin >= 0 && pin <= 16) || isMCP23017Pin(pin);
  }
  
  // Example: Safety state flags
  bool weatherSafe;
  bool powerSafe;
  bool hardwareSafe;
  bool domeSafe;
  bool hasDomeToCheck;
  
  AlpacaDeviceDome *domeToCheck; // Pointer to the dome device to check (if applicable)


  /**
   * @brief Save safetySensorPin to EEPROM
   */
  void savePinToEEPROM() {
    EEPROM.put(SM_EEPROM_SENSOR_PIN_ADDR, safetySensorPin);
    uint16_t marker = SM_VALID_MARKER;
    EEPROM.put(SM_EEPROM_VALID_ADDR, marker);
    EEPROM.commit();
  }

  /**
   * @brief Load safetySensorPin from EEPROM (if valid marker present)
   */
  void loadPinFromEEPROM() {
    uint16_t marker;
    EEPROM.get(SM_EEPROM_VALID_ADDR, marker);
    if (marker == SM_VALID_MARKER) {
      int pin;
      EEPROM.get(SM_EEPROM_SENSOR_PIN_ADDR, pin);
      if (isSupportedSensorPin(pin)) {
        safetySensorPin = pin;
        LOG_DEBUG("ArduinoSafetyMonitor loaded sensor pin from EEPROM: " + String(safetySensorPin));
      }
    }
  }

  /**
   * @brief Check all safety sensors
   * @return true if all conditions are safe
   */
  bool checkSensors() {
    // Example: Read digital sensor from pin
    // In a real implementation, you would read actual sensors
    bool sensorState = safetySensorPin < 0 ||
      ((!isMCP23017Pin(safetySensorPin) || extendedGPIO.isAvailable()) &&
       extendedDigitalRead(safetySensorPin) == HIGH);
    
    // Example: Check multiple safety conditions
    weatherSafe = checkWeatherConditions();
    powerSafe = checkPowerStatus();
    hardwareSafe = sensorState;
    domeSafe = checkDome();

    // System is safe only if all conditions are met
    return weatherSafe && powerSafe && hardwareSafe && domeSafe;
  }

    /**
   * @brief Check all Dome State safety conditions
   * @return true if all conditions are safe
   */
  bool checkDome() {

    if(hasDomeToCheck) {
      if(domeToCheck == nullptr) {
        LOG_WARN("Dome pointer is null, cannot check dome safety");
        return false;
      }else {
        LOG_DEBUG("Checking dome safety conditions for dome: " + String(domeToCheck->GetDeviceName()));
        if( domeToCheck->GetShutterStatus() == SHUTTER_ERROR) {
          LOG_WARN("Dome shutter is in error state, unsafe to operate");
          return false;
        }
      }

    }

    return true;
  }
  
  /**
   * @brief Check weather conditions
   * Example: Check for rain, wind, clouds, etc.
   */
  bool checkWeatherConditions() {
    // Example implementation
    // In real use, you might read from weather sensors or API
    
    // For demonstration: always return true
    // Replace with actual weather checking logic
    return true;
  }
  
  /**
   * @brief Check power status
   * Example: Check UPS, voltage levels, etc.
   */
  bool checkPowerStatus() {
    // Example implementation
    // In real use, you might check UPS status, voltage levels
    
    // For demonstration: always return true
    // Replace with actual power checking logic
    return true;
  }

public:
  /**
   * @brief Constructor for ArduinoSafetyMonitor
   * @param devicename Name of the safety monitor device
   * @param devicenumber Device number for Alpaca API
   * @param description Human-readable description
   * @param server Reference to AsyncWebServer
   * @param sensorPin GPIO pin number for safety sensor (-1 to disable)
   */
  ArduinoSafetyMonitor(String devicename, int devicenumber, String description, 
                       AsyncWebServer &server, int sensorPin = -1, AlpacaDeviceDome *dome = nullptr)
    : AlpacaDeviceSafetyMonitor(devicename, devicenumber, description, server, true),
      safetySensorPin(sensorPin),
      weatherSafe(true),
      powerSafe(true),
      hardwareSafe(true),
      hasDomeToCheck(dome != nullptr),
      domeToCheck(dome) {
    
    // Load pin from EEPROM (overrides constructor argument if valid data exists)
    loadPinFromEEPROM();

    // Initialize the sensor pin if provided
    if (safetySensorPin >= 0) {
      extendedPinMode(safetySensorPin, INPUT);
      LOG_DEBUG("ArduinoSafetyMonitor initialized with sensor pin: " + String(safetySensorPin));
    }
    
    LOG_DEBUG("ArduinoSafetyMonitor created: " + devicename);
  }
  
  /**
   * @brief Override GetIsSafe to implement actual safety checking
   * @return true if all safety conditions are met, false otherwise
   */
  bool GetIsSafe() override {
    bool isSafe = checkSensors();
    
    LOG_DEBUG("Safety check - Weather: " + String(weatherSafe) +
              " Power: " + String(powerSafe) +
              " Hardware: " + String(hardwareSafe) +
              " Overall: " + String(isSafe));
    
    return isSafe;
  }
  
  // Optional: Add custom methods for detailed safety status
  bool IsWeatherSafe()  const { return weatherSafe; }
  bool IsPowerSafe()    const { return powerSafe; }
  bool IsHardwareSafe() const { return hardwareSafe; }
  bool IsDomeSafe()  const { return domeSafe; }

  /**
   * @brief Setup page — displays sensor status only
   * WiFi and network settings are configured through the Dome setup page
   */
  void setupHandler(AsyncWebServerRequest *request) override {
    // Handle POST
    if (request->method() == HTTP_POST) {
      String message;

      if (request->hasParam("sensor_pin", true)) {
        int newPin = request->getParam("sensor_pin", true)->value().toInt();
        if (isSupportedSensorPin(newPin)) {
          if (safetySensorPin >= 0) {
            extendedPinMode(safetySensorPin, INPUT);
          }
          safetySensorPin = newPin;
          if (safetySensorPin >= 0) {
            extendedPinMode(safetySensorPin, INPUT);
          }
          savePinToEEPROM();
          message += "Sensor pin saved: " + String(safetySensorPin) + "<br>";
          LOG_DEBUG("ArduinoSafetyMonitor sensor pin updated to: " + String(safetySensorPin));
        } else {
          message += "Error: Pin must be -1, GPIO 0-16, or MCP23017 100-115.<br>";
        }
      }

      String baseUrl = "/setup/v1/safetymonitor/" + String(GetDeviceNumber()) + "/setup";
      redirectSetupWithNotice(request, baseUrl, "", message.length() > 0 ? message : String("No changes submitted"));
      return;
    }

    sendSetupFile(request, "/setup/safetymonitor.html");
  }

  void sendSetupData(AsyncWebServerRequest *request) {
    bool overall = checkSensors();
    DynamicJsonBuffer jsonBuffer(256);
    JsonObject &data = jsonBuffer.createObject();
    data["device_name"] = GetDeviceName();
    data["sensor_pin"] = safetySensorPin;
    data["overall_safe"] = overall;
    data["weather_safe"] = weatherSafe;
    data["power_safe"] = powerSafe;
    data["hardware_safe"] = hardwareSafe;
    data["dome_safe"] = domeSafe;
    String payload;
    data.printTo(payload);
    request->send(200, "application/json", payload);
  }

};

#endif /* ARDUINO_SAFETY_MONITOR_H */
