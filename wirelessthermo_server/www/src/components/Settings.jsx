import React, { useState, useEffect } from 'react';

function Settings() {
  const [config, setConfig] = useState(null);
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState(null);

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
    return <div>Loading...</div>;
  }

  if (error) {
    return <div>Error: {error}</div>;
  }

  const onSave = async () => {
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
    } catch (error) {
        setError('Error saving config: ' + error.message);
    }
  }


  return (
    <div>
      <h2>Settings</h2>       {config && (
        <form>
          <div>
            <label htmlFor="wifiSsid">wifiSsid:</label>
            <input type="text" id="wifiSsid" name="wifiSsid" defaultValue={config.wifiSsid} />
          </div>
          <div>
            <label htmlFor="wifiPassword">wifiPassword:</label>
            <input type="password" id="wifiPassword" name="wifiPassword" defaultValue={config.wifiPassword} />
          </div>
          <div>
            <label htmlFor="mqttHost">mqttHost:</label>
            <input type="text" id="mqttHost" name="mqttHost" defaultValue={config.mqttHost} />
          </div>
          <div>
            <label htmlFor="mqttPort">mqttPort:</label>
            <input type="text" id="mqttPort" name="mqttPort" defaultValue={config.mqttPort} />
          </div>
          <div>
            <label htmlFor="mqttUsername">mqttUsername:</label>
            <input type="text" id="mqttUsername" name="mqttUsername" defaultValue={config.mqttUsername} />
          </div>
          <div>
            <label htmlFor="mqttPassword">mqttPassword:</label>
            <input type="password" id="mqttPassword" name="mqttPassword" defaultValue={config.mqttPassword} />
          </div>
          <button type="button" onClick={onSave}>Save</button>

        </form>
      )}
    </div>
  );
}

export default Settings;
