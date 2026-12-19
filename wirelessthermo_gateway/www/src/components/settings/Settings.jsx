import React, { useState, useEffect } from 'react';
import './Settings.css';
import FirmwareUpdate from './FirmwareUpdate';

function Settings() {
  const [config, setConfig] = useState(null);
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState(null);
  const [success, setSuccess] = useState(false);
  const [successMsg, setSuccessMsg] = useState('');
  const [restarting, setRestarting] = useState(false);
  const [saveError, setSaveError] = useState(null);
  // Firmware-update password (never loaded from the gateway, only sent)
  const [updatePw, setUpdatePw] = useState({ current: '', next: '' });

  useEffect(() => {
    const fetchData = async () => {
      try {
        const response = await fetch('/api/config');
        if (!response.ok) {
          throw new Error('Network response was not ok');
        }
        const data = await response.json();
        setConfig(data);
      } catch (err) {
        setError(err.message);
      } finally {
        setLoading(false);
      }
    };

    fetchData();
  }, []);

  if (loading) {
    return <div className="loading-container">Loading...</div>;
  }

  if (error) {
    return <div className="error-message">Error: {error}</div>;
  }

  const handleChange = (e) => {
    const { name, value, type } = e.target;
    setConfig(prevConfig => ({
      ...prevConfig,
      // Firmware expects numbers, not numeric strings
      [name]: type === 'number' ? (value === '' ? '' : Number(value)) : value
    }));
  };

  const onSave = async () => {
    setSuccess(false);
    setRestarting(false);
    setSaveError(null);

    // Only send the update password when a new one was typed
    const { updatePasswordSet, ...payload } = config;
    if (updatePw.next) {
      payload.updatePassword = updatePw.next;
      if (updatePasswordSet) payload.currentUpdatePassword = updatePw.current;
    }
    
    try {
      const response = await fetch('/api/config', {
        method: 'POST',
        headers: {
          'Content-Type': 'application/json',
        },
        body: JSON.stringify(payload),
      });
      
      if (!response.ok) {
        const body = await response.json().catch(() => ({}));
        throw new Error(body.message || 'Failed to save config');
      }
      
      // Parse the response to get the message
      const data = await response.json();
      setSuccess(true);
      
      if (data.message && data.message.includes('restart')) {
        setSuccessMsg(data.message);
        setRestarting(true);
        
        // Show countdown for reconnection
        let countDown = 20; // 20 seconds for device to restart
        const statusCheckInterval = setInterval(() => {
          countDown--;
          setSuccessMsg(`Configuration saved. Device is restarting... (${countDown}s)`);
          
          // Try to reconnect after 5 seconds
          if (countDown <= 15) {
            fetch('/api/status')
              .then(response => {
                if (response.ok) {
                  clearInterval(statusCheckInterval);
                  setSuccessMsg('Device restarted successfully! Refreshing page...');
                  setTimeout(() => {
                    window.location.reload();
                  }, 1000);
                }
              })
              .catch(() => {
                // Still waiting for device to come back
              });
          }
          
          if (countDown <= 0) {
            clearInterval(statusCheckInterval);
            setSuccessMsg('Device may still be restarting. Please refresh the page manually.');
          }
        }, 1000);
      } else {
        setSuccessMsg('Settings saved successfully!');
      }
    } catch (error) {
      setSaveError('Error saving config: ' + error.message);
    }
  }

  return (
    <div className="card">
      <h2>Settings</h2>
      {success && <div className="success-message">{successMsg}</div>}
      {restarting && <div className="restarting-indicator">
        <div className="spinner"></div>
      </div>}
      {saveError && <div className="error-message">{saveError}</div>}
      {config && (
        <form className="settings-form">
          <div className="form-section">
            <h3>WiFi Settings</h3>
            <div className="form-group">
              <label htmlFor="wifiSsid">WiFi SSID:</label>
              <input 
                type="text" 
                id="wifiSsid" 
                name="wifiSsid" 
                value={config.wifiSsid} 
                onChange={handleChange}
                className="form-control"
              />
            </div>
            <div className="form-group">
              <label htmlFor="wifiPassword">WiFi Password:</label>
              <input 
                type="password" 
                id="wifiPassword" 
                name="wifiPassword" 
                value={config.wifiPassword} 
                onChange={handleChange}
                className="form-control"
              />
            </div>
          </div>
          <div className="form-section">
            <h3>MQTT Settings</h3>
            <div className="form-group form-group-checkbox">
              <input 
                type="checkbox" 
                id="mqttEnabled" 
                name="mqttEnabled" 
                checked={config.mqttEnabled} 
                onChange={(e) => setConfig({...config, mqttEnabled: e.target.checked})}
                className="form-control-checkbox"
              />
              <label htmlFor="mqttEnabled">Enable MQTT</label>
            </div>
            <div className="form-group">
              <label htmlFor="mqttHost">MQTT Host:</label>
              <input 
                type="text" 
                id="mqttHost" 
                name="mqttHost" 
                value={config.mqttHost} 
                onChange={handleChange}
                className="form-control"
                disabled={!config.mqttEnabled}
              />
            </div>
            <div className="form-group">
              <label htmlFor="mqttPort">MQTT Port:</label>
              <input 
                type="number" 
                id="mqttPort" 
                name="mqttPort" 
                value={config.mqttPort} 
                onChange={handleChange}
                className="form-control"
                disabled={!config.mqttEnabled}
              />
            </div>
            <div className="form-group">
              <label htmlFor="mqttTopicPrefix">MQTT Topic Prefix:</label>
              <input 
                type="text" 
                id="mqttTopicPrefix" 
                name="mqttTopicPrefix" 
                value={config.mqttTopicPrefix || "wirelessthermo"} 
                onChange={handleChange}
                className="form-control"
                disabled={!config.mqttEnabled}
              />
            </div>
            <div className="form-group">
              <label htmlFor="mqttUsername">MQTT Username:</label>
              <input 
                type="text" 
                id="mqttUsername" 
                name="mqttUsername" 
                value={config.mqttUsername} 
                onChange={handleChange}
                className="form-control"
                disabled={!config.mqttEnabled}
              />
            </div>
            <div className="form-group">
              <label htmlFor="mqttPassword">MQTT Password:</label>
              <input 
                type="password" 
                id="mqttPassword" 
                name="mqttPassword" 
                value={config.mqttPassword} 
                onChange={handleChange}
                className="form-control"
                disabled={!config.mqttEnabled}
              />
            </div>
          </div>
          <div className="form-section">
            <h3>Heating control</h3>
            <div className="form-group">
              <label htmlFor="controlSource">Central heating is controlled by:</label>
              <select id="controlSource" name="controlSource" value={config.controlSource || 'ha'}
                onChange={(e) => setConfig({
                  ...config,
                  controlSource: e.target.value,
                  // the controller talks over Bluetooth
                  bleEnabled: e.target.value === 'ble' ? true : config.bleEnabled
                })}
                className="form-control">
                <option value="ha">Home Assistant (MQTT commands)</option>
                <option value="ble">Bluetooth controller (wireless thermostat)</option>
              </select>
            </div>
            {(config.controlSource || 'ha') === 'ble' ? (
              <>
                <div className="form-group">
                  <label htmlFor="bleFlowMin">Flow temperature at the target (°C):</label>
                  <input type="number" id="bleFlowMin" name="bleFlowMin" value={config.bleFlowMin ?? 35}
                    onChange={handleChange} className="form-control" min="20" max="90" step="0.5" />
                </div>
                <div className="form-group">
                  <label htmlFor="bleFlowGain">Flow increase per °C the room is below target (°C):</label>
                  <input type="number" id="bleFlowGain" name="bleFlowGain" value={config.bleFlowGain ?? 10}
                    onChange={handleChange} className="form-control" min="0" max="50" step="0.5" />
                </div>
                <div className="form-group">
                  <label htmlFor="bleFlowMax">Maximum flow temperature (°C):</label>
                  <input type="number" id="bleFlowMax" name="bleFlowMax" value={config.bleFlowMax ?? 60}
                    onChange={handleChange} className="form-control" min="20" max="90" step="0.5" />
                </div>
                <p className="form-hint">
                  The gateway heats while the controller is in heating mode: from 0.2 °C below its target until
                  0.2 °C above. The further the room is below the target, the hotter the flow
                  {(() => {
                    const min = Number(config.bleFlowMin ?? 35), gain = Number(config.bleFlowGain ?? 10), max = Number(config.bleFlowMax ?? 60);
                    const f = (d) => Math.min(max, min + gain * d);
                    return ` (now: ${f(0)} °C at the target, ${f(1)} °C at 1 °C below, ${f(2)} °C at 2 °C below)`;
                  })()}.
                  Home Assistant's heating switch and setpoint are ignored; hot water stays under Home Assistant
                  control. Bluetooth is turned on.
                </p>
              </>
            ) : (
              <>
                <p className="form-hint">
                  Home Assistant turns heating on and off over MQTT.
                </p>
                <div className="form-group form-group-checkbox">
                  <input type="checkbox" id="flowFromCurve" name="flowFromCurve" checked={!!config.flowFromCurve}
                    onChange={(e) => setConfig({...config, flowFromCurve: e.target.checked})}
                    className="form-control-checkbox" />
                  <label htmlFor="flowFromCurve">Set the flow temperature from the outdoor temperature (heating curve)</label>
                </div>
                {config.flowFromCurve ? (
                  <>
                    <div className="form-group">
                      <label htmlFor="curveSlope">Curve slope (°C of flow per °C colder outside):</label>
                      <input type="number" id="curveSlope" name="curveSlope" value={config.curveSlope ?? 1}
                        onChange={handleChange} className="form-control" min="0.1" max="5" step="0.1" />
                    </div>
                    <div className="form-group">
                      <label htmlFor="curveShift">Curve shift (°C, raises or lowers the whole curve):</label>
                      <input type="number" id="curveShift" name="curveShift" value={config.curveShift ?? 0}
                        onChange={handleChange} className="form-control" min="-20" max="20" step="0.5" />
                    </div>
                    <p className="form-hint">
                      Flow = 20 + shift + slope × (20 − outdoor), between 20 °C and the max flow setpoint
                      {(() => {
                        const slope = Number(config.curveSlope ?? 1), shift = Number(config.curveShift ?? 0);
                        const max = Number(config.chMaxSetpoint ?? 75);
                        const f = (o) => Math.max(20, Math.min(max, Math.round((20 + shift + slope * (20 - o)) * 2) / 2));
                        return ` (now: ${f(10)} °C at +10 °C outside, ${f(0)} °C at 0 °C, ${f(-10)} °C at −10 °C)`;
                      })()}.
                      The outdoor temperature comes from Home Assistant (the Boiler's <em>Outdoor temperature</em> entity,
                      set by an automation). Without one in the last hour, Home Assistant's flow setpoint is used.
                      For underfloor heating a slope of 0.3–0.5 is typical, for radiators 1.0–1.5.
                    </p>
                  </>
                ) : (
                  <p className="form-hint">Home Assistant also sets the flow temperature.</p>
                )}
              </>
            )}
          </div>
          <div className="form-section">
            <h3>Boiler (OpenTherm)</h3>
            <div className="form-group">
              <label htmlFor="otInPin">OpenTherm IN pin (GPIO):</label>
              <input type="number" id="otInPin" name="otInPin" value={config.otInPin ?? 8}
                onChange={handleChange} className="form-control" min="0" max="39" />
            </div>
            <div className="form-group">
              <label htmlFor="otOutPin">OpenTherm OUT pin (GPIO):</label>
              <input type="number" id="otOutPin" name="otOutPin" value={config.otOutPin ?? 10}
                onChange={handleChange} className="form-control" min="0" max="39" />
            </div>
            <div className="form-group">
              <label htmlFor="chMaxSetpoint">Max flow setpoint (°C):</label>
              <input type="number" id="chMaxSetpoint" name="chMaxSetpoint" value={config.chMaxSetpoint ?? 75}
                onChange={handleChange} className="form-control" min="20" max="90" step="0.5" />
            </div>
            <div className="form-group">
              <label htmlFor="failsafeTimeoutMin">Fail-safe after nothing from the control source for (minutes):</label>
              <input type="number" id="failsafeTimeoutMin" name="failsafeTimeoutMin" value={config.failsafeTimeoutMin ?? 15}
                onChange={handleChange} className="form-control" min="1" max="1440" />
            </div>
            <div className="form-group">
              <label htmlFor="failsafeSetpoint">Fail-safe flow setpoint (°C, 0 = heating off):</label>
              <input type="number" id="failsafeSetpoint" name="failsafeSetpoint" value={config.failsafeSetpoint ?? 40}
                onChange={handleChange} className="form-control" min="0" max="90" step="0.5" />
            </div>
          </div>
          <div className="form-section">
            <h3>Bluetooth thermostat</h3>
            <div className="form-group form-group-checkbox">
              <input
                type="checkbox"
                id="bleEnabled"
                name="bleEnabled"
                checked={!!config.bleEnabled}
                disabled={config.controlSource === 'ble'}
                onChange={(e) => setConfig({...config, bleEnabled: e.target.checked})}
                className="form-control-checkbox"
              />
              <label htmlFor="bleEnabled">Enable BLE link to the wireless thermostat</label>
            </div>
          </div>
          <div className="form-section">
            <h3>Firmware update password</h3>
            <p className="form-hint">
              {config.updatePasswordSet
                ? 'A password is set. To change it, enter the current one and a new one.'
                : 'Not set yet: firmware updates are disabled until you set one (at least 6 characters).'}
            </p>
            {config.updatePasswordSet && (
              <div className="form-group">
                <label htmlFor="currentUpdatePassword">Current update password:</label>
                <input type="password" id="currentUpdatePassword" value={updatePw.current} autoComplete="current-password"
                  onChange={(e) => setUpdatePw({ ...updatePw, current: e.target.value })} className="form-control" />
              </div>
            )}
            <div className="form-group">
              <label htmlFor="newUpdatePassword">{config.updatePasswordSet ? 'New update password:' : 'Update password:'}</label>
              <input type="password" id="newUpdatePassword" value={updatePw.next} autoComplete="new-password"
                onChange={(e) => setUpdatePw({ ...updatePw, next: e.target.value })} className="form-control" />
            </div>
          </div>
          <button type="button" onClick={onSave}>Save Settings</button>
        </form>
      )}
      {config && <FirmwareUpdate />}
    </div>
  );
}

export default Settings;