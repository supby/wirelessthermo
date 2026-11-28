const express = require('express');
const app = express();
const port = 3000;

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
    "failsafeSetpoint": 40
};

// Mock status data
const mockStatus = {
    "deviceName": "WirelessThermo-01",
    "ipAddress": "192.168.1.100",
    "uptime": "3 days, 5 hours",
    "temperature": 24.5,
    "humidity": 45.2,
    "batteryLevel": 87,
    "lastReading": "2025-04-02T10:23:45Z",
    "wifiStrength": "Good",
    "firmwareVersion": "1.2.0",
    "wifiConnected": true,
    "apModeEnabled": false,
    "mqttConnected": true,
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
  // Clone object to simulate changing data
  const statusData = {...mockStatus};
  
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
  statusData.boiler = {...mockStatus.boiler};
  statusData.boiler.flowTemp = +(Math.random() * 6 + 45).toFixed(1);
  statusData.boiler.returnTemp = +(statusData.boiler.flowTemp - 8).toFixed(1);
  statusData.boiler.modulation = Math.floor(Math.random() * 60);
  
  res.json(statusData);
});

// Handle saving config
app.post('/api/config', (req, res) => {
  try {
    // Update mock data with the values from request body
    Object.assign(mockData, req.body);
    
    // Log the updated config (for debugging purposes)
    console.log('Config updated:', mockData);
    
    // Return success response with restart message
    res.status(200).json({ 
      status: 'success', 
      message: 'Configuration saved. Device will restart.' 
    });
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

// Hook the restart simulation into the config save endpoint
const originalPost = app.routes.post.find(r => r.path === '/api/config');
const originalHandler = originalPost.handlers[0];
originalPost.handlers[0] = (req, res) => {
  originalHandler(req, res);
  simulateRestart();
};