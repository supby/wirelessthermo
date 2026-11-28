#ifndef BOILER_H
#define BOILER_H

#include <Arduino.h>

// OpenTherm master: drives the boiler through an OpenTherm adapter
// (Ihor Melnyk / DIYLESS style) using the ihormelnyk/OpenTherm library.
//
// Control model: Home Assistant decides CH on/off and the flow-water
// setpoint and sends them over MQTT. The gateway only executes them and
// keeps the OpenTherm bus busy (a status frame every second).
//
// Fail-safe: if no command/heartbeat has been received for
// failsafeTimeoutMin minutes (and also right after boot until the first
// command arrives), the gateway switches to the fail-safe setpoint
// (failsafeSetpoint, °C). A fail-safe setpoint of 0 means "CH off".

struct BoilerState {
    // Link
    bool otOnline;          // a valid OpenTherm response within the last 10 s
    unsigned long frames;   // successful frames since boot
    unsigned long errors;   // timed-out / invalid frames since boot

    // Requested by Home Assistant (what the HA switch/number show)
    bool chRequested;
    bool dhwRequested;
    float setpointRequested;

    // Actually sent to the boiler (after fail-safe and clamping)
    bool chEnabled;
    bool dhwEnabled;
    float controlSetpoint;

    // Fail-safe
    bool failsafeActive;
    unsigned long secondsSinceCommand;  // 0 if no command since boot

    // Read from the boiler (NAN if unknown / not supported)
    float flowTemp;         // ID 25
    float returnTemp;       // ID 28
    float dhwTemp;          // ID 26
    float modulation;       // ID 17, %
    float maxChSetpoint;    // ID 57
    bool chActive;          // ID 0 slave status
    bool dhwActive;
    bool flame;
    bool fault;
    int faultFlags;         // ID 5 high byte (application-specific fault flags), -1 if unknown
    int oemFaultCode;       // ID 5 low byte, -1 if unknown
    int oemDiagnosticCode;  // ID 115, -1 if unknown
};

void initBoiler();
void handleBoilerLoop();

// Commands (each one also counts as a heartbeat)
void boilerSetCH(bool enable);
void boilerSetDHW(bool enable);
void boilerSetSetpoint(float celsius);
void boilerHeartbeat();

BoilerState getBoilerState();

// Allowed range for the flow setpoint (from config, clamped to the
// boiler's reported max CH setpoint when known)
float boilerMinSetpoint();
float boilerMaxSetpoint();

#endif
