import React, { useState, useEffect } from 'react';
import './Settings.css';

function Settings() {
  const [config, setConfig] = useState(null);
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState(null);
  const [success, setSuccess] = useState(false);
  const [successMsg, setSuccessMsg] = useState('');
  const [restarting, setRestarting] = useState(false);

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
    setError(null);
    
    try {
      const response = await fetch('/api/config', {
        method: 'POST',
        headers: {
          'Content-Type': 'application/json',
        },
        body: JSON.stringify(config),
      });
      
      if (!response.ok) {
        throw new Error('Failed to save config');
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
      setError('Error saving config: ' + error.message);
    }
  }

  return (
    <div className="card">
      <h2>Settings</h2>
      {success && <div className="success-message">{successMsg}</div>}
      {restarting && <div className="restarting-indicator">
        <div className="spinner"></div>
      </div>}
      {error && <div className="error-message">{error}</div>}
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
              <label htmlFor="failsafeTimeoutMin">Fail-safe after no HA command for (minutes):</label>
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
                onChange={(e) => setConfig({...config, bleEnabled: e.target.checked})}
                className="form-control-checkbox"
              />
              <label htmlFor="bleEnabled">Enable BLE link to the wireless thermostat</label>
            </div>
          </div>
          <button type="button" onClick={onSave}>Save Settings</button>
        </form>
      )}
    </div>
  );
}

export default Settings;