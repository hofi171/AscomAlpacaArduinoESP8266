#ifndef ESP32DebugData_H
#define ESP32DebugData_H

struct ESP32DebugData
{
unsigned long milliseconds=0; // 4 bytes
unsigned int ErrorCode=0;   // 4 bytes
unsigned int Parameter1=0;     // 4 bytes
unsigned int Parameter2=0;     // 4 bytes
unsigned int Parameter3=0;     // 4 bytes
unsigned int Parameter4=0;     // 4 bytes
};

enum ESP32DebugErrorCodes
{
    ERROR_NONE=0,
    INFO_MSG=1,
    WARN_NO_WIFI_CREDENTIALS=5,
    WARN_WIFI_FAILED_TO_CONNECT=6,
    ERROR_INVALID_SWITCH_ID=10,
    ERROR_SWITCH_NOT_WRITABLE=20,
    ERROR_SWITCH_NOT_READABLE=30,
    ERROR_SWITCH_NOT_CONFIGURED=40,
    ERROR_SWITCH_NOT_INITIALIZED=50,
    ERROR_SWITCH_ALREADY_INITIALIZED=60,
    ERROR_SWITCH_ALREADY_CONFIGURED=70,
    ERROR_SWITCH_ALREADY_WRITTEN=80,
    ERROR_SWITCH_ALREADY_READ=90,
    ERROR_SWITCH_READ_ONLY=100,
    ERROR_SWITCH_WRITE_ONLY=110,
    ERROR_FOCUSER_INVALID_POSITION=120,
    WARN_FOCUSER_TEMERATURE_SENSOR_INVALID=130,
    WARN_FOCUSER_TEMERATURE_SENSOR_CONFLICT=140,
    ERROR_DHT_READ_FAILURE=200,
    ERROR_NTC_INVALID_PARAMETERS=300,
    ERROR_NTC_INVALID_ADC_READING=310,
    ERROR_NTC_INVALID_DENOMINATOR=320,
    ERROR_NTC_INVALID_RESISTANCE=330,
    ERROR_NTC_INVALID_INVERSE_TEMPERATURE=340,
};

 static const uint32_t DebugBufferSize = 64; // Size of debug data buffer
  static ESP32DebugData debugDataBuffer[DebugBufferSize]; // Circular buffer for debug data

 static void AddDebugData( unsigned int errorCode, unsigned int param1=0, unsigned int param2=0, unsigned int param3=0, unsigned int param4=0) {
    static uint32_t debugIndex = 0;
    debugDataBuffer[debugIndex].milliseconds = millis();
    debugDataBuffer[debugIndex].ErrorCode = errorCode;
    debugDataBuffer[debugIndex].Parameter1 = param1;
    debugDataBuffer[debugIndex].Parameter2 = param2;
    debugDataBuffer[debugIndex].Parameter3 = param3;
    debugDataBuffer[debugIndex].Parameter4 = param4;

    debugIndex = (debugIndex + 1) % DebugBufferSize; // Wrap around
  }



#endif // ESP32DebugData_H