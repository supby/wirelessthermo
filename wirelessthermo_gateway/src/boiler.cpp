#include "boiler.h"
#include "config.h"
#include "log.h"
#include "display.h"
#include "ble.h"
#include <OpenTherm.h>

// ---- Tunables -------------------------------------------------------------

static const unsigned long CYCLE_INTERVAL_MS = 1000;    // status frame every 1 s
static const unsigned long ONLINE_TIMEOUT_MS = 10000;   // no valid frame for 10 s -> offline
static const float MIN_SETPOINT = 20.0f;                // lowest flow setpoint HA may request
static const float CH_OFF_SETPOINT = 10.0f;             // TSet sent while CH is disabled
static const float DEFAULT_SETPOINT = 45.0f;
static const uint8_t UNSUPPORTED_AFTER = 3;             // UNKNOWN_DATA_ID answers before we stop asking

// ---- State ----------------------------------------------------------------

static OpenTherm* ot = nullptr;

static BoilerState st;
static bool haveCommand = false;
static unsigned long lastCommandMs = 0;
static unsigned long lastOkMs = 0;
static bool lastFailsafe = false;

static int failsafeTimeoutMin = 15;
static float failsafeSetpoint = 40.0f;
static float configMaxSetpoint = 75.0f;
static bool controllerMode = false;      // controlSource == "ble"
static float flowMin = 35.0f;            // controller mode: flow at the target
static float flowMax = 60.0f;            //   ... upper limit
static float flowGain = 10.0f;           //   ... °C of flow per °C the room is below target
static const float ROOM_HYSTERESIS = 0.2f;

// HA mode heating curve
static bool useCurve = false;
static float curveSlope = 1.0f;
static float curveShift = 0.0f;
static float outdoorTemp = NAN;
static unsigned long outdoorMs = 0;      // millis() of the last outdoor temperature, 0 = never
static const unsigned long OUTDOOR_MAX_AGE_MS = 60UL * 60UL * 1000UL;  // older than 1 h: not used
static bool lastCurveActive = false;

static float curveFlow(float outdoor) {
    float sp = 20.0f + curveShift + curveSlope * (20.0f - outdoor);
    return roundf(sp * 2.0f) / 2.0f;  // 0.5 °C steps
}  // heat from target-0.2 °C until target+0.2 °C

// Controller mode: flow setpoint from how far the room is below its target,
// rounded to 0.5 °C so sensor noise doesn't move it on every reading
static float flowForRoom(float room, float target) {
    float below = target - room;
    if (below < 0.0f) below = 0.0f;
    float sp = flowMin + flowGain * below;
    if (sp > flowMax) sp = flowMax;
    return roundf(sp * 2.0f) / 2.0f;
}

// Read-only data IDs polled round-robin, two per cycle
struct PollItem {
    OpenThermMessageID id;
    uint8_t unknownCount;
};
static PollItem pollItems[] = {
    {OpenThermMessageID::Tboiler, 0},
    {OpenThermMessageID::RelModLevel, 0},
    {OpenThermMessageID::Tret, 0},
    {OpenThermMessageID::ASFflags, 0},
    {OpenThermMessageID::Tdhw, 0},
    {OpenThermMessageID::MaxTSet, 0},
    {OpenThermMessageID::OEMDiagnosticCode, 0},
};
static const size_t POLL_COUNT = sizeof(pollItems) / sizeof(pollItems[0]);
static size_t pollIndex = 0;

// Each cycle: STATUS, TSET, READ, READ
enum Step : uint8_t { STEP_STATUS, STEP_TSET, STEP_READ1, STEP_READ2, STEP_DONE };
static uint8_t step = STEP_DONE;
static unsigned long cycleStartMs = 0;

// ---- Helpers --------------------------------------------------------------

static PollItem* findPollItem(OpenThermMessageID id) {
    for (size_t i = 0; i < POLL_COUNT; i++) {
        if (pollItems[i].id == id) return &pollItems[i];
    }
    return nullptr;
}

float boilerMinSetpoint() {
    return MIN_SETPOINT;
}

float boilerMaxSetpoint() {
    float maxSp = configMaxSetpoint;
    // Respect the boiler's own max CH setpoint when it reports a sane one
    if (!isnan(st.maxChSetpoint) && st.maxChSetpoint >= MIN_SETPOINT && st.maxChSetpoint < maxSp) {
        maxSp = st.maxChSetpoint;
    }
    return maxSp;
}

static float clampSetpoint(float sp) {
    if (isnan(sp)) return DEFAULT_SETPOINT;
    if (sp < MIN_SETPOINT) return MIN_SETPOINT;
    float maxSp = boilerMaxSetpoint();
    if (sp > maxSp) return maxSp;
    return sp;
}

// Decide what is actually sent to the boiler
static void updateEffective() {
    // Read the controller data before taking `now`: it is updated from the
    // BLE task, and a timestamp newer than `now` would underflow the age
    ThermostatData room = controllerMode ? getBLEData() : ThermostatData{};
    unsigned long now = millis();
    unsigned long timeoutMs = (unsigned long)failsafeTimeoutMin * 60000UL;

    if (controllerMode) {
        unsigned long ageMs = room.valid ? now - room.lastUpdateMs : 0;
        st.secondsSinceCommand = ageMs / 1000;
        bool readings = !isnan(room.currentTemp) && !isnan(room.targetTemp);
        st.failsafeActive = !room.valid || ageMs > timeoutMs || !readings;
        if (!st.failsafeActive) {
            // The gateway decides itself, with a margin around the target
            // (the controller's own relay has none, which makes the boiler
            // short-cycle). Inside the margin the last decision holds.
            bool demand = st.chRequested;
            if (room.mode != 1) {
                demand = false;  // controller off or cooling
            } else if (room.currentTemp <= room.targetTemp - ROOM_HYSTERESIS) {
                demand = true;
            } else if (room.currentTemp >= room.targetTemp + ROOM_HYSTERESIS) {
                demand = false;
            }
            st.setpointRequested = flowForRoom(room.currentTemp, room.targetTemp);
            if (demand != st.chRequested) {
                LOG_INFO_F("Heat %s: room %.1f C, target %.1f C, flow %.1f C", demand ? "ON" : "OFF",
                           room.currentTemp, room.targetTemp, st.setpointRequested);
            }
            st.chRequested = demand;
        }
    } else {
        st.secondsSinceCommand = haveCommand ? (now - lastCommandMs) / 1000 : 0;
        st.failsafeActive = !haveCommand || (now - lastCommandMs) > timeoutMs;
    }

    // Heating curve: HA mode only, and only with a recent outdoor temperature
    bool outdoorFresh = outdoorMs != 0 && (now - outdoorMs) <= OUTDOOR_MAX_AGE_MS;
    st.outdoorTemp = outdoorFresh ? outdoorTemp : NAN;
    st.curveActive = !controllerMode && useCurve && outdoorFresh;
    if (st.curveActive != lastCurveActive) {
        lastCurveActive = st.curveActive;
        if (st.curveActive) {
            LOG_INFO_F("Flow from the heating curve: outdoor %.1f C -> %.1f C", outdoorTemp, curveFlow(outdoorTemp));
        } else if (useCurve && !controllerMode) {
            LOG_WARNING("No outdoor temperature in the last hour: using HA's flow setpoint");
        }
    }

    bool ch;
    float sp;
    if (st.failsafeActive) {
        ch = failsafeSetpoint > 0.0f;
        sp = failsafeSetpoint;
    } else {
        ch = st.chRequested;
        sp = st.curveActive ? curveFlow(st.outdoorTemp) : st.setpointRequested;
    }

    st.chEnabled = ch;
    // Controller mode: hot water is always allowed (nothing there to turn it off)
    st.dhwEnabled = controllerMode ? true : st.dhwRequested;
    st.controlSetpoint = ch ? clampSetpoint(sp) : CH_OFF_SETPOINT;

    if (st.failsafeActive != lastFailsafe) {
        lastFailsafe = st.failsafeActive;
        if (st.failsafeActive) {
            const char* why = controllerMode
                ? (room.valid ? "no data from the controller" : "no controller data since boot")
                : (haveCommand ? "no command from HA" : "no command since boot");
            LOG_WARNING_F("Boiler fail-safe ACTIVE (%s): CH %s, setpoint %.1f C", why,
                          ch ? "on" : "off", st.controlSetpoint);
        } else {
            LOG_INFO_F("Boiler fail-safe cleared, following %s",
                       controllerMode ? "the BLE controller" : "Home Assistant");
        }
    }
}

static void onResponse(unsigned long response, OpenThermResponseStatus status) {
    OpenThermMessageID id = OpenTherm::getDataID(response);

    if (status != OpenThermResponseStatus::SUCCESS) {
        st.errors++;
        if (status == OpenThermResponseStatus::INVALID && OpenTherm::parity(response) == 0) {
            // A well-formed answer that is not an ACK
            OpenThermMessageType type = OpenTherm::getMessageType(response);
            PollItem* item = findPollItem(id);
            if (item && type == OpenThermMessageType::UNKNOWN_DATA_ID && item->unknownCount < UNSUPPORTED_AFTER) {
                item->unknownCount++;
                if (item->unknownCount == UNSUPPORTED_AFTER) {
                    LOG_INFO_F("OpenTherm data ID %d not supported by boiler, no longer polled", (int)id);
                }
            }
            lastOkMs = millis();  // the boiler is talking to us
        }
        return;
    }

    st.frames++;
    lastOkMs = millis();

    switch (id) {
        case OpenThermMessageID::Status: {
            st.fault = OpenTherm::isFault(response);
            st.chActive = OpenTherm::isCentralHeatingActive(response);
            st.dhwActive = OpenTherm::isHotWaterActive(response);
            st.flame = OpenTherm::isFlameOn(response);
            break;
        }
        case OpenThermMessageID::Tboiler:
            st.flowTemp = OpenTherm::getFloat(response);
            break;
        case OpenThermMessageID::Tret:
            st.returnTemp = OpenTherm::getFloat(response);
            break;
        case OpenThermMessageID::Tdhw:
            st.dhwTemp = OpenTherm::getFloat(response);
            break;
        case OpenThermMessageID::RelModLevel:
            st.modulation = OpenTherm::getFloat(response);
            break;
        case OpenThermMessageID::MaxTSet:
            st.maxChSetpoint = OpenTherm::getFloat(response);
            break;
        case OpenThermMessageID::ASFflags:
            st.faultFlags = (response >> 8) & 0xFF;
            st.oemFaultCode = response & 0xFF;
            break;
        case OpenThermMessageID::OEMDiagnosticCode:
            st.oemDiagnosticCode = OpenTherm::getUInt(response);
            break;
        default:
            break;  // TSet write ACK etc.
    }
}

static unsigned long nextReadRequest() {
    for (size_t tries = 0; tries < POLL_COUNT; tries++) {
        PollItem& item = pollItems[pollIndex];
        pollIndex = (pollIndex + 1) % POLL_COUNT;
        if (item.unknownCount < UNSUPPORTED_AFTER) {
            return OpenTherm::buildRequest(OpenThermMessageType::READ_DATA, item.id, 0);
        }
    }
    return 0;
}

// ---- Public API -----------------------------------------------------------

void initBoiler() {
    Config cfg = getCurrentConfig();
    failsafeTimeoutMin = constrain(cfg.failsafeTimeoutMin, 1, 1440);
    failsafeSetpoint = cfg.failsafeSetpoint;
    configMaxSetpoint = constrain(cfg.chMaxSetpoint, MIN_SETPOINT, 90.0f);
    if (failsafeSetpoint > 0.0f && failsafeSetpoint < MIN_SETPOINT) failsafeSetpoint = MIN_SETPOINT;
    controllerMode = cfg.controlSource == "ble";
    flowMin = constrain(cfg.bleFlowMin, MIN_SETPOINT, 90.0f);
    flowMax = constrain(cfg.bleFlowMax, flowMin, 90.0f);
    flowGain = constrain(cfg.bleFlowGain, 0.0f, 50.0f);
    useCurve = cfg.flowFromCurve;
    curveSlope = constrain(cfg.curveSlope, 0.1f, 5.0f);
    curveShift = constrain(cfg.curveShift, -20.0f, 20.0f);
    if (controllerMode && !cfg.bleEnabled) {
        LOG_ERROR("Control source is the BLE controller but BLE is disabled: staying in fail-safe");
    }

    st = BoilerState{};
    st.controllerControl = controllerMode;
    st.outdoorTemp = NAN;
    st.curveActive = false;
    st.otOnline = false;
    st.chRequested = false;
    st.dhwRequested = true;   // DHW stays available unless HA turns it off (always on in controller mode)
    st.setpointRequested = DEFAULT_SETPOINT;
    st.flowTemp = st.returnTemp = st.dhwTemp = st.modulation = st.maxChSetpoint = NAN;
    st.faultFlags = st.oemFaultCode = st.oemDiagnosticCode = -1;
    updateEffective();

    LOG_INFO_F("Initializing OpenTherm master (in=GPIO%d, out=GPIO%d), fail-safe %d min -> %.1f C",
               cfg.otInPin, cfg.otOutPin, failsafeTimeoutMin, failsafeSetpoint);
    LOG_INFO_F("Central heating controlled by %s", controllerMode ? "the BLE controller" : "Home Assistant");

    if (cfg.otInPin == SDA_PIN || cfg.otInPin == SLC_PIN || cfg.otOutPin == SDA_PIN || cfg.otOutPin == SLC_PIN) {
        LOG_ERROR_F("OpenTherm pins (%d/%d) clash with the OLED I2C pins (%d/%d)",
                    cfg.otInPin, cfg.otOutPin, SDA_PIN, SLC_PIN);
    }

    ot = new OpenTherm(cfg.otInPin, cfg.otOutPin);
    ot->begin(onResponse);
}

void handleBoilerLoop() {
    if (!ot) return;

    ot->process();

    unsigned long now = millis();
    st.otOnline = lastOkMs != 0 && (now - lastOkMs) < ONLINE_TIMEOUT_MS;
    updateEffective();

    // Log link changes, and remind every 60 s while the boiler is silent
    static bool loggedOnline = false;
    static unsigned long lastOfflineLog = 0;
    if (st.otOnline != loggedOnline) {
        loggedOnline = st.otOnline;
        if (st.otOnline) {
            LOG_INFO("OpenTherm: boiler is responding");
        } else {
            LOG_WARNING_F("OpenTherm: boiler stopped responding (frames %lu, errors %lu)", st.frames, st.errors);
        }
        lastOfflineLog = now;
    } else if (!st.otOnline && now > ONLINE_TIMEOUT_MS && now - lastOfflineLog >= 60000) {
        lastOfflineLog = now;
        LOG_WARNING_F("OpenTherm: no response from boiler on in=GPIO%d/out=GPIO%d (frames %lu, errors %lu)",
                      getCurrentConfig().otInPin, getCurrentConfig().otOutPin, st.frames, st.errors);
    }

    if (!ot->isReady()) return;

    if (step == STEP_DONE) {
        if (now - cycleStartMs < CYCLE_INTERVAL_MS) return;
        cycleStartMs = now;
        step = STEP_STATUS;
    }

    unsigned long request = 0;
    switch (step) {
        case STEP_STATUS:
            request = OpenTherm::buildSetBoilerStatusRequest(st.chEnabled, st.dhwEnabled, false, false, false);
            break;
        case STEP_TSET:
            request = OpenTherm::buildSetBoilerTemperatureRequest(st.controlSetpoint);
            break;
        case STEP_READ1:
        case STEP_READ2:
            request = nextReadRequest();
            break;
    }
    step++;

    if (request != 0) {
        ot->sendRequestAync(request);
    }
}

void boilerHeartbeat() {
    haveCommand = true;
    lastCommandMs = millis();
    updateEffective();
}

void boilerSetOutdoorTemp(float celsius) {
    if (isnan(celsius) || celsius < -60.0f || celsius > 60.0f) {
        LOG_WARNING_F("Outdoor temperature %.1f C ignored (out of range)", celsius);
        return;
    }
    outdoorTemp = celsius;
    outdoorMs = millis();
    if (outdoorMs == 0) outdoorMs = 1;  // 0 means "never"
    LOG_DEBUG_F("Outdoor temperature %.1f C", celsius);
    updateEffective();
}

void boilerSetCH(bool enable) {
    if (controllerMode) {
        LOG_INFO_F("Boiler CH %s from HA ignored: the BLE controller is in control", enable ? "ON" : "OFF");
        return;
    }
    st.chRequested = enable;
    LOG_INFO_F("Boiler CH %s requested", enable ? "ON" : "OFF");
    boilerHeartbeat();
}

void boilerSetDHW(bool enable) {
    if (controllerMode) {
        LOG_INFO_F("Boiler DHW %s from HA ignored: hot water is always on in controller mode", enable ? "ON" : "OFF");
        return;
    }
    st.dhwRequested = enable;
    LOG_INFO_F("Boiler DHW %s requested", enable ? "ON" : "OFF");
    boilerHeartbeat();
}

void boilerSetSetpoint(float celsius) {
    if (isnan(celsius)) return;
    if (controllerMode) {
        LOG_INFO_F("Boiler flow setpoint %.1f C from HA ignored: the BLE controller is in control", celsius);
        return;
    }
    st.setpointRequested = clampSetpoint(celsius);
    LOG_INFO_F("Boiler flow setpoint %.1f C requested (applied %.1f)", celsius, st.setpointRequested);
    boilerHeartbeat();
}

BoilerState getBoilerState() {
    return st;
}
