import React, { useState, useEffect } from 'react';
import './Status.css';

function Status() {
  const [status, setStatus] = useState(null);
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState(null);

  useEffect(() => {
    const fetchStatus = async () => {
      try {
        setLoading(true);
        const response = await fetch('/api/status');
        if (!response.ok) {
          throw new Error(`HTTP error! Status: ${response.status}`);
        }
        const data = await response.json();
        setStatus(data);
        setError(null);
      } catch (err) {
        setError('Failed to fetch status data. Please try again later.');
        console.error('Error fetching status:', err);
      } finally {
        setLoading(false);
      }
    };

    fetchStatus();
    
    // Poll for updates every 10 seconds
    const intervalId = setInterval(fetchStatus, 10000);
    
    // Clean up interval on component unmount
    return () => clearInterval(intervalId);
  }, []);

  if (loading && !status) {
    return (
      <div className="status-container">
        <h2>Device Status</h2>
        <div className="loading">Loading status data...</div>
      </div>
    );
  }

  if (error) {
    return (
      <div className="status-container">
        <h2>Device Status</h2>
        <div className="error">{error}</div>
      </div>
    );
  }

  return (
    <div className="status-container">
      <h2>Device Status</h2>
      
      {status && (
        <>
          <div className="connection-status">
            <div className={`status-indicator ${status.wifiConnected ? 'connected' : 'disconnected'}`}>
              <div className="indicator-label">WiFi</div>
              <div className="indicator-value">{status.wifiConnected ? 'Connected' : 'Disconnected'}</div>
            </div>
            
            <div className={`status-indicator ${status.apModeEnabled ? 'enabled' : 'disabled'}`}>
              <div className="indicator-label">AP Mode</div>
              <div className="indicator-value">{status.apModeEnabled ? 'Enabled' : 'Disabled'}</div>
            </div>
            
            <div className={`status-indicator ${status.mqttConnected ? 'connected' : 'disconnected'}`}>
              <div className="indicator-label">MQTT</div>
              <div className="indicator-value">{status.mqttConnected ? 'Connected' : 'Disconnected'}</div>
            </div>
          </div>
          
          <div className="boiler-status">
            <h3>Boiler Temperature</h3>
            <div className="temperature-display">
              <div className="temp-block">
                <div className="temp-label">Current</div>
                <div className="temp-value">{status.boilerActualTemp}°C</div>
              </div>
              
              <div className="temp-arrow">→</div>
              
              <div className="temp-block">
                <div className="temp-label">Target</div>
                <div className="temp-value">{status.boilerTargetTemp}°C</div>
              </div>
            </div>
            
            <div className="temperature-gauge">
              <div 
                className="temperature-fill" 
                style={{ 
                  width: `${Math.min(100, (status.boilerActualTemp / status.boilerTargetTemp) * 100)}%`,
                  backgroundColor: status.boilerActualTemp >= status.boilerTargetTemp ? 'var(--success-color)' : 'var(--warning-color)'
                }}
              ></div>
            </div>
          </div>
          
          <div className="status-grid">
            <div className="status-item">
              <div className="status-label">Device Name</div>
              <div className="status-value">{status.deviceName}</div>
            </div>
            
            <div className="status-item">
              <div className="status-label">IP Address</div>
              <div className="status-value">{status.ipAddress}</div>
            </div>
            
            <div className="status-item">
              <div className="status-label">Room Temperature</div>
              <div className="status-value highlight">{status.temperature}°C</div>
            </div>
            
            <div className="status-item">
              <div className="status-label">Humidity</div>
              <div className="status-value highlight">{status.humidity}%</div>
            </div>
            
            <div className="status-item">
              <div className="status-label">Uptime</div>
              <div className="status-value">{status.uptime}</div>
            </div>
            
            <div className="status-item">
              <div className="status-label">Firmware</div>
              <div className="status-value">{status.firmwareVersion}</div>
            </div>
            
            <div className="status-item full-width">
              <div className="status-label">Last Updated</div>
              <div className="status-value">
                {new Date(status.lastReading).toLocaleString()}
              </div>
            </div>
          </div>
        </>
      )}
    </div>
  );
}

export default Status;