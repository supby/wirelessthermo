import React, { useState, useEffect } from 'react';
import './Status.css';

function Status() {
  const [status, setStatus] = useState(null);
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState(null);
  const [lastUpdated, setLastUpdated] = useState(null);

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
        setLastUpdated(new Date());  // when this page last got data from the gateway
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

            <div className={`status-indicator ${!status.bleEnabled ? 'disabled' : (status.bleConnected ? 'connected' : 'disconnected')}`}>
              <div className="indicator-label">Bluetooth</div>
              <div className="indicator-value">
                {!status.bleEnabled ? 'Disabled' : (status.bleConnected ? 'Connected' : 'Searching')}
              </div>
            </div>
          </div>
          
          {status.boiler && (() => {
            const b = status.boiler;
            const fmt = (v, unit = '°C') => (v === null || v === undefined ? '—' : `${v}${unit}`);
            const target = b.controlSetpoint || 0;
            const fill = b.flowTemp && target ? Math.min(100, (b.flowTemp / target) * 100) : 0;
            return (
              <div className="boiler-status">
                <h3>Boiler (OpenTherm)</h3>
                <div className="connection-status">
                  <div className={`status-indicator ${b.otOnline ? 'connected' : 'disconnected'}`}>
                    <div className="indicator-label">OpenTherm</div>
                    <div className="indicator-value">{b.otOnline ? 'Connected' : 'No response'}</div>
                  </div>
                  <div className={`status-indicator ${b.chEnabled ? 'enabled' : 'disabled'}`}>
                    <div className="indicator-label">Heating</div>
                    <div className="indicator-value">{b.chEnabled ? (b.flame ? 'On, flame' : 'On') : 'Off'}</div>
                  </div>
                  <div className={`status-indicator ${b.fault || b.failsafe ? 'disconnected' : 'connected'}`}>
                    <div className="indicator-label">Mode</div>
                    <div className="indicator-value">
                      {b.fault ? `Fault${b.oemFaultCode !== null ? ' ' + b.oemFaultCode : ''}` : b.failsafe ? 'Fail-safe' : (b.controlSource === 'ble' ? 'BT controller' : 'Home Assistant')}
                    </div>
                  </div>
                </div>

                <div className="temperature-display">
                  <div className="temp-block">
                    <div className="temp-label">Flow</div>
                    <div className="temp-value">{fmt(b.flowTemp)}</div>
                  </div>
                  <div className="temp-arrow">→</div>
                  <div className="temp-block">
                    <div className="temp-label">
                      Setpoint{b.curveActive && b.outdoorTemp !== null ? ` (curve, ${fmt(b.outdoorTemp)} outside)` : ''}
                    </div>
                    <div className="temp-value">{b.chEnabled ? fmt(b.controlSetpoint) : 'off'}</div>
                  </div>
                </div>

                <div className="temperature-gauge">
                  <div
                    className="temperature-fill"
                    style={{
                      width: `${fill}%`,
                      backgroundColor: fill >= 100 ? 'var(--success-color)' : 'var(--warning-color)'
                    }}
                  ></div>
                </div>

                <div className="status-grid">
                  <div className="status-item">
                    <div className="status-label">Return</div>
                    <div className="status-value">{fmt(b.returnTemp)}</div>
                  </div>
                  <div className="status-item">
                    <div className="status-label">Modulation</div>
                    <div className="status-value">{fmt(b.modulation, '%')}</div>
                  </div>
                  <div className="status-item">
                    <div className="status-label">Hot water</div>
                    <div className="status-value">
                      {b.dhwEnabled ? 'Enabled' : 'Disabled'}{b.dhwActive ? ', heating' : ''} ({fmt(b.dhwTemp)})
                    </div>
                  </div>
                  <div className="status-item">
                    <div className="status-label">{b.controlSource === 'ble' ? 'Last controller update' : 'Last HA command'}</div>
                    <div className="status-value">
                      {b.secondsSinceCommand === 0 && b.failsafe ? 'none since boot'
                        : b.secondsSinceCommand < 60 ? `${b.secondsSinceCommand} s ago`
                        : `${Math.round(b.secondsSinceCommand / 60)} min ago`}
                    </div>
                  </div>
                </div>
              </div>
            );
          })()}

          <div className="status-grid">
            <div className="status-item">
              <div className="status-label">Device Name</div>
              <div className="status-value">{status.deviceName}</div>
            </div>
            
            <div className="status-item">
              <div className="status-label">IP Address</div>
              <div className="status-value">
                {status.ipAddress}
                {status.hostname && <><br /><a href={`http://${status.hostname}/`}>{status.hostname}</a></>}
              </div>
            </div>
            
            <div className="status-item">
              <div className="status-label">Room Temperature</div>
              <div className="status-value highlight">{status.temperature ?? '—'}°C</div>
            </div>
            
            <div className="status-item">
              <div className="status-label">Room target</div>
              <div className="status-value">
                {status.roomTarget ?? '—'}°C{status.roomMode ? ` (controller: ${status.roomMode})` : ''}
              </div>
            </div>

            <div className="status-item">
              <div className="status-label">Humidity</div>
              <div className="status-value highlight">{status.humidity ?? '—'}%</div>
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
                {lastUpdated ? lastUpdated.toLocaleString() : '—'}
              </div>
            </div>
          </div>
        </>
      )}
    </div>
  );
}

export default Status;