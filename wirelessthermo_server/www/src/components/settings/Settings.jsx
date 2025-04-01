import React, { useState, useEffect } from 'react';
import './Settings.css';

function Settings() {
  const [config, setConfig] = useState(null);
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState(null);
  const [success, setSuccess] = useState(false);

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
    const { name, value } = e.target;
    setConfig(prevConfig => ({
      ...prevConfig,
      [name]: value
    }));
  };

  const onSave = async () => {
    setSuccess(false);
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
      setSuccess(true);
    } catch (error) {
      setError('Error saving config: ' + error.message);
    }
  }

  return (
    <div className="card">
      <h2>Settings</h2>
      {success && <div className="success-message">Settings saved successfully!</div>}
      {error && <div className="error-message">{error}</div>}
      {config && (
        <form className="settings-form">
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
          <div className="form-group">
            <label htmlFor="mqttHost">MQTT Host:</label>
            <input 
              type="text" 
              id="mqttHost" 
              name="mqttHost" 
              value={config.mqttHost} 
              onChange={handleChange}
              className="form-control"
            />
          </div>
          <div className="form-group">
            <label htmlFor="mqttPort">MQTT Port:</label>
            <input 
              type="text" 
              id="mqttPort" 
              name="mqttPort" 
              value={config.mqttPort} 
              onChange={handleChange}
              className="form-control"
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
            />
          </div>
          <button type="button" onClick={onSave}>Save Settings</button>
        </form>
      )}
    </div>
  );
}

export default Settings;