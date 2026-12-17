#ifndef Aplaca_Device_h
#define Aplaca_Device_h

#include "UUID.h"
#include "DebugLog.h"
#include <EEPROM.h>

class AplacaDevice
{
private:
    String DeviceName;
    String DeviceType;
    int DeviceNumber;
    String UniqueID;
    bool HasSetup = false;
    
    // EEPROM storage for UniqueID
    // ArduinoStepper uses bytes 0-7, ArduinoFocuser uses bytes 8-15
    static const int EEPROM_UNIQUEID_ADDR = 16;  // Start address for UniqueID storage
    static const int EEPROM_UNIQUEID_LENGTH = 36; // Standard UUID length (xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx)


    String GenerateUniqueID()
    {
        GUID guid;
        guid.generate();
        return guid.toCharArray();
    }
    
    /**
     * @brief Load UniqueID from EEPROM
     * @return true if valid ID was loaded, false otherwise
     */
    bool LoadUniqueIDFromEEPROM()
    {
        char buffer[EEPROM_UNIQUEID_LENGTH + 1];
        
        // Read the UniqueID from EEPROM
        for (int i = 0; i < EEPROM_UNIQUEID_LENGTH; i++) {
            buffer[i] = EEPROM.read(EEPROM_UNIQUEID_ADDR + i);
        }
        buffer[EEPROM_UNIQUEID_LENGTH] = '\0'; // Null terminate
        
        String loadedID = String(buffer);
        
        // Validate the loaded ID (should be 36 characters and contain hyphens at positions 8, 13, 18, 23)
        if (loadedID.length() == 36 && 
            loadedID.charAt(8) == '-' && 
            loadedID.charAt(13) == '-' && 
            loadedID.charAt(18) == '-' && 
            loadedID.charAt(23) == '-') {
            
            // Additional validation: check if it contains valid hex characters
            bool valid = true;
            for (int i = 0; i < 36; i++) {
                char c = loadedID.charAt(i);
                if (i == 8 || i == 13 || i == 18 || i == 23) {
                    if (c != '-') {
                        valid = false;
                        break;
                    }
                } else {
                    if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'))) {
                        valid = false;
                        break;
                    }
                }
            }
            
            if (valid) {
                UniqueID = loadedID;
                LOG_INFO("Loaded UniqueID from EEPROM: " + UniqueID);
                return true;
            }
        }
        
        LOG_WARN("Invalid UniqueID in EEPROM, will generate new one");
        return false;
    }
    
    /**
     * @brief Save UniqueID to EEPROM
     */
    void SaveUniqueIDToEEPROM()
    {
        // Write the UniqueID to EEPROM
        int idLength = (int)UniqueID.length();
        for (int i = 0; i < EEPROM_UNIQUEID_LENGTH && i < idLength; i++) {
            EEPROM.write(EEPROM_UNIQUEID_ADDR + i, UniqueID.charAt(i));
        }
        
        // Pad with zeros if UniqueID is shorter than expected
        for (int i = idLength; i < EEPROM_UNIQUEID_LENGTH; i++) {
            EEPROM.write(EEPROM_UNIQUEID_ADDR + i, 0);
        }
        
        EEPROM.commit(); // Commit changes to EEPROM (required for ESP8266)
        LOG_INFO("Saved UniqueID to EEPROM: " + UniqueID);
    }

    void dispatchCommonDeviceRequest(AsyncWebServerRequest *request) {
        String url = request->url();
        String endpoint = url.substring(url.lastIndexOf('/') + 1);
        WebRequestMethodComposite method = request->method();

        if (method == HTTP_PUT) {
            if (endpoint == "action") return actionHandler(request);
            if (endpoint == "commandblind") return commandblindHandler(request);
            if (endpoint == "commandbool") return commandboolHandler(request);
            if (endpoint == "commandstring") return commandstringHandler(request);
            if (endpoint == "connect") return connectHandler(request);
            if (endpoint == "connected") return connectedHandler(request);
            if (endpoint == "disconnect") return disconnectHandler(request);
        } else if (method == HTTP_GET) {
            if (endpoint == "connected") return connectedHandler(request);
            if (endpoint == "connecting") return connectingHandler(request);
            if (endpoint == "description") return descriptionHandler(request);
            if (endpoint == "devicestate") return deviceStateHandler(request);
            if (endpoint == "driverinfo") return driverInfoHandler(request);
            if (endpoint == "driverversion") return driverVersionHandler(request);
            if (endpoint == "interfaceversion") return interfaceVersionHandler(request);
            if (endpoint == "name") return nameHandler(request);
            if (endpoint == "supportedactions") return supportedActionsHandler(request);
        }

        request->send(404, "text/plain", "Not Found");
    }

public:
    void registerCommonDeviceHandlers(AsyncWebServer &server) {
        LOG_DEBUG("Registering common device handlers for DeviceName: " + DeviceName + " DeviceType: " + DeviceType + " DeviceNumber: " + String(DeviceNumber));
        String basePath = String("/api/v") + String(InterfaceVersion) + "/" + DeviceType + "/" + String(DeviceNumber);
        server.on(AsyncURIMatcher::dir(basePath), HTTP_ANY,
                  [this](AsyncWebServerRequest *request) { this->dispatchCommonDeviceRequest(request); });
        LOG_INFO("Common Alpaca route registered; free heap: %u", ESP.getFreeHeap());
    }

protected:
    /**
     * @brief Called whenever a valid client ID is extracted from a request.
     *        Override in subclasses to implement activity tracking / watchdog.
     * @param clientID The ClientID extracted from the Alpaca request
     */
    virtual void onClientActivity(int /*clientID*/) {}

    /**
     * @brief Called when a client explicitly connects (PUT /connect or PUT /connected=true).
     * @param clientID The ClientID of the connecting client
     */
    virtual void onClientConnectRequest(int /*clientID*/) {}

    /**
     * @brief Called when a client explicitly disconnects (PUT /disconnect or PUT /connected=false).
     * @param clientID The ClientID of the disconnecting client
     */
    virtual void onClientDisconnectRequest(int /*clientID*/) {}

public:
    //Interface
    virtual void registerHandlers(AsyncWebServer &server)=0;

    virtual void actionHandler(AsyncWebServerRequest *request) = 0;
    virtual void commandblindHandler(AsyncWebServerRequest *request) = 0;
    virtual void commandboolHandler(AsyncWebServerRequest *request) = 0;
    virtual void commandstringHandler(AsyncWebServerRequest *request) = 0;
    virtual void connectHandler(AsyncWebServerRequest *request) = 0;
    virtual void connectedHandler(AsyncWebServerRequest *request) = 0;
    virtual void connectingHandler(AsyncWebServerRequest *request) = 0;
    virtual void descriptionHandler(AsyncWebServerRequest *request) = 0;
    virtual void deviceStateHandler(AsyncWebServerRequest *request) = 0;
    virtual void disconnectHandler(AsyncWebServerRequest *request) = 0;
    virtual void driverInfoHandler(AsyncWebServerRequest *request) = 0;
    virtual void driverVersionHandler(AsyncWebServerRequest *request) = 0;
    virtual void interfaceVersionHandler(AsyncWebServerRequest *request) = 0;
    virtual void nameHandler(AsyncWebServerRequest *request) = 0;
    virtual void supportedActionsHandler(AsyncWebServerRequest *request) = 0;
    virtual bool hasSetupHandler() {return HasSetup;  };
    virtual void setupHandler(AsyncWebServerRequest *request) = 0;

    //Constructor and getters
    AplacaDevice( String devicename, String devicetype, int devicenumber, AsyncWebServer &, bool hasSetup=false) {
        DeviceName = devicename;
        DeviceType = devicetype;
        DeviceNumber = devicenumber;
        HasSetup = hasSetup;
        
        // Try to load UniqueID from EEPROM, generate new one if invalid
        if (!LoadUniqueIDFromEEPROM()) {
            UniqueID = GenerateUniqueID();
            SaveUniqueIDToEEPROM();
            LOG_INFO("Generated new UniqueID: " + UniqueID);
        }
        
    }
    ~AplacaDevice() {}

    const String& GetDeviceName() const { return DeviceName; }
    const String& GetDeviceType() const { return DeviceType; }
    int GetDeviceNumber() const { return DeviceNumber; }
    const String& GetUniqueID() const { return UniqueID; }


    
};

#endif /* Aplaca_Device_h */
