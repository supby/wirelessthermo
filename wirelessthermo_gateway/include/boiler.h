#ifndef BOILER_H
#define BOILER_H

#include <Arduino.h>

// OpenTherm master: drives the boiler through an OpenTherm adapter
// (Ihor Melnyk / DIYLESS style) using the ihormelnyk/OpenTherm library.
//
// Control model (config controlSource):
//  - "ha": Home Assistant decides CH on/off and the flow-water setpoint and
//    sends them over MQTT. The gateway only executes them.
//  - "ble": the gateway heats from the wireless thermostat controller's
//    room temperature and target (controller in heating mode): CH on at
//    0.2 °C below the target, off at 0.2 °C above. The flow setpoint is
//    bleFlowMin + bleFlowGain x (target - room), at most bleFlowMax.
//    Hot water is always on. HA's CH, hot water and setpoint commands are
//    ignored.
// Either way the gateway keeps the OpenTherm bus busy (a status frame
// every second).
//
// Fail-safe: if nothing has been heard from the control source (HA command
// or heartbeat, or a controller notification) for failsafeTimeoutMin
// minutes, and also right after boot until the first one arrives, the
// gateway switches to the fail-safe setpoint (failsafeSetpoint, °C).
// A fail-safe setpoint of 0 means "CH off".

struct BoilerState {
    // Link
    bool otOnline;          // a valid OpenTherm response within the last 10 s
    unsigned long frames;   // successful frames since boot
    unsigned long errors;   // timed-out / invalid frames since boot

    // HA mode heating curve: outdoor temperature from HA (NAN if none in the
    // last hour) and whether the flow comes from the curve right now
    float outdoorTemp;
    bool curveActive;

    // Who is in control: false = Home Assistant, true = BLE controller
    bool controllerControl;

    // Requested by the control source (what the HA switch/number show)
    bool chRequested;
    bool dhwRequested;
    float setpointRequested;

    // Actually sent to the boiler (after fail-safe and clamping)
    bool chEnabled;
    bool dhwEnabled;
    float controlSetpoint;

    // Fail-safe
    bool failsafeActive;
    unsigned long secondsSinceCommand;  // since the last HA command / controller update; 0 if none since boot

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

// Outdoor temperature from Home Assistant (not a heartbeat). Used for the
// heating curve in HA mode only; controller mode ignores it.
void boilerSetOutdoorTemp(float celsius);

BoilerState getBoilerState();

// Allowed range for the flow setpoint (from config, clamped to the
// boiler's reported max CH setpoint when known)
float boilerMinSetpoint();
float boilerMaxSetpoint();

#endif
