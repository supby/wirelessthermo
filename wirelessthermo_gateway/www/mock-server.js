const express = require('express');
const app = express();
const port = process.env.MOCK_PORT || 3100;

// Parse JSON bodies
app.use(express.json());

// Sample mock data
const mockData = {
    "wifiSsid": "test wifi 123",
    "wifiPassword": "12345",
    "mqttHost": "192.168.1.1",
    "mqttPort": 1883,
    "mqttUsername": "testUser1",
    "mqttPassword": "testPassword2",
    "mqttTopicPrefix": "wirelessthermo/device01",
    "mqttEnabled": true,
    "otInPin": 8,
    "otOutPin": 10,
    "chMaxSetpoint": 75,
    "failsafeTimeoutMin": 15,
    "failsafeSetpoint": 40,
    "bleEnabled": false,
    "controlSource": "ha",
    "bleFlowMin": 35,
    "bleFlowMax": 60,
    "bleFlowGain": 10,
    "flowFromCurve": false,
    "curveSlope": 1,
    "curveShift": 0,
    "updatePasswordSet": false
};

// Simulated firmware update state (the trial is shortened to 20 s here)
let mockUpdatePassword = '';
const mockOta = { partition: 'app0', pendingVerify: false };
let bootTime = Date.now();
let offlineUntil = 0;
let trialUntil = 0;

// Mock status data
const mockStatus = {
    "deviceName": "WirelessThermo-01",
    "ipAddress": "192.168.1.100",
    "hostname": "wirelessthermo.local",
    "uptime": "3 days, 5 hours",
    "temperature": 24.5,
    "humidity": 45.2,
    "batteryLevel": 87,
    "lastReading": "2025-04-02T10:23:45Z",
    "wifiStrength": "Good",
    "firmwareVersion": "1.7.0",
    "wifiConnected": true,
    "apModeEnabled": false,
    "mqttConnected": true,
    "bleEnabled": true,
    "bleConnected": true,
    "boiler": {
        "otOnline": true,
        "chRequested": true,
        "dhwRequested": true,
        "setpointRequested": 50.0,
        "chEnabled": true,
        "dhwEnabled": true,
        "controlSetpoint": 50.0,
        "failsafe": false,
        "secondsSinceCommand": 42,
        "flowTemp": 47.5,
        "returnTemp": 39.0,
        "dhwTemp": 48.0,
        "modulation": 34,
        "flame": true,
        "chActive": true,
        "dhwActive": false,
        "fault": false,
        "oemFaultCode": null,
        "frames": 1234,
        "errors": 2
    }
};

// Mock API endpoints
app.get('/api/config', (req, res) => {
  res.json(mockData);
});

app.get('/api/status', (req, res) => {
  if (Date.now() < offlineUntil) {
    req.socket.destroy();  // gateway restarting: no answer
    return;
  }
  if (mockOta.pendingVerify && Date.now() > trialUntil) {
    mockOta.pendingVerify = false;
  }
  // Clone object to simulate changing data
  const statusData = {...mockStatus};
  statusData.uptimeSeconds = Math.round((Date.now() - bootTime) / 1000);
  statusData.ota = { ...mockOta, updatePasswordSet: mockData.updatePasswordSet };
  statusData.controlSource = mockData.controlSource;
  statusData.roomTarget = 22;
  statusData.roomMode = 'heating';
  statusData.bleEnabled = mockData.bleEnabled;
  statusData.boiler = { ...mockStatus.boiler, controlSource: mockData.controlSource,
    setpointRequested: mockData.controlSource === 'ble'
      ? Math.min(mockData.bleFlowMax, mockData.bleFlowMin + mockData.bleFlowGain * Math.max(0, 22 - statusData.temperature))
      : mockStatus.boiler.setpointRequested,
    secondsSinceCommand: mockData.controlSource === 'ble' ? 2 : mockStatus.boiler.secondsSinceCommand };
  
  // Update with some random variations
  statusData.temperature = (Math.random() * 5 + 20).toFixed(1);
  statusData.humidity = (Math.random() * 20 + 35).toFixed(1);
  statusData.batteryLevel = Math.floor(Math.random() * 15 + 75);
  statusData.lastReading = new Date().toISOString();
  
  // Random state changes for connection status (occasionally)
  if (Math.random() < 0.1) { // 10% chance to toggle WiFi status
    statusData.wifiConnected = !statusData.wifiConnected;
  }
  
  if (Math.random() < 0.05) { // 5% chance to toggle AP mode
    statusData.apModeEnabled = !statusData.apModeEnabled;
  }
  
  if (Math.random() < 0.15) { // 15% chance to toggle MQTT connection
    statusData.mqttConnected = !statusData.mqttConnected;
  }
  
  // Adjust boiler temperatures
  statusData.boiler = {...statusData.boiler};
  const curve = mockData.controlSource !== 'ble' && mockData.flowFromCurve;
  statusData.boiler.outdoorTemp = 6.6;
  statusData.boiler.curveActive = curve;
  if (curve) {
    statusData.boiler.controlSetpoint = Math.round((20 + mockData.curveShift + mockData.curveSlope * (20 - 6.6)) * 2) / 2;
  }
  statusData.boiler.flowTemp = +(Math.random() * 6 + 45).toFixed(1);
  statusData.boiler.returnTemp = +(statusData.boiler.flowTemp - 8).toFixed(1);
  statusData.boiler.modulation = Math.floor(Math.random() * 60);
  
  res.json(statusData);
});

// Handle saving config
app.post('/api/config', (req, res) => {
  try {
    // Update password: first set is open, a change needs the current one
    const { updatePassword, currentUpdatePassword, ...rest } = req.body;
    if (updatePassword) {
      if (updatePassword.length < 6) {
        return res.status(400).json({ status: 'error', message: 'The update password must have at least 6 characters' });
      }
      if (mockData.updatePasswordSet && currentUpdatePassword !== mockUpdatePassword) {
        return res.status(403).json({ status: 'error', message: 'Current update password is wrong' });
      }
      mockUpdatePassword = updatePassword;
      mockData.updatePasswordSet = true;
    }
    // Update mock data with the values from request body
    if (rest.controlSource !== undefined && !['ha', 'ble'].includes(rest.controlSource)) {
      return res.status(400).json({ status: 'error', message: 'controlSource must be ha or ble' });
    }
    Object.assign(mockData, rest);
    if (mockData.controlSource === 'ble') mockData.bleEnabled = true;
    
    // Log the updated config (for debugging purposes)
    console.log('Config updated:', mockData);
    
    // Return success response with restart message
    res.status(200).json({ 
      status: 'success', 
      message: 'Configuration saved. Device will restart.' 
    });
    simulateRestart();
  } catch (error) {
    // Log error and return error response
    console.error('Error saving config:', error);
    res.status(500).json({ 
      success: false, 
      message: 'Failed to save configuration',
      error: error.message
    });
  }
});

// Firmware upload: checks the password header, reads the body, then
// simulates a restart into the other slot with a short trial
app.post('/api/update', (req, res) => {
  if (!mockData.updatePasswordSet) {
    req.resume();
    return res.status(400).json({ status: 'error', message: 'Set an update password in Settings first' });
  }
  if (req.get('X-Update-Password') !== mockUpdatePassword) {
    req.resume();
    return res.status(403).json({ status: 'error', message: 'Wrong update password' });
  }
  let bytes = 0;
  req.on('data', (chunk) => { bytes += chunk.length; });
  req.on('end', () => {
    console.log(`Firmware upload: ${bytes} bytes`);
    res.json({ status: 'success', message: 'Firmware updated, restarting' });
    offlineUntil = Date.now() + 8000;
    bootTime = offlineUntil;
    trialUntil = offlineUntil + 20000;
    mockOta.partition = mockOta.partition === 'app0' ? 'app1' : 'app0';
    mockOta.pendingVerify = true;
    mockStatus.firmwareVersion = '1.3.1';
  });
});

// Variable to simulate server restarting
let isRestarting = false;
let restartTimeout = null;

// Add middleware to simulate server restart
app.use((req, res, next) => {
  if (isRestarting && req.path !== '/api/config') {
    return res.status(503).json({ error: 'Server is restarting' });
  }
  next();
});

// Start server
app.listen(port, () => {
  console.log(`Mock server running at http://localhost:${port}`);
});

// Function to simulate device restart
function simulateRestart() {
  if (restartTimeout) {
    clearTimeout(restartTimeout);
  }
  
  console.log('Simulating device restart...');
  isRestarting = true;
  
  // Simulate device coming back online after 10 seconds
  restartTimeout = setTimeout(() => {
    console.log('Device restart complete!');
    isRestarting = false;
  }, 10000);
}
