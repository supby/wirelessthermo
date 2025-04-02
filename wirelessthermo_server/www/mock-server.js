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
    "mqttPort": "1863",
    "mqttUsername": "testUser1",
    "mqttPassword": "testPassword2",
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
    "boilerActualTemp": 62.8,
    "boilerTargetTemp": 65.0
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
  statusData.boilerActualTemp = (Math.random() * 10 + 60).toFixed(1);
  const targetVariation = Math.random() < 0.3 ? Math.random() * 5 - 2.5 : 0; // 30% chance to adjust target
  statusData.boilerTargetTemp = (65.0 + targetVariation).toFixed(1);
  
  res.json(statusData);
});

// Handle saving config
app.post('/api/config', (req, res) => {
  try {
    // Update mock data with the values from request body
    Object.assign(mockData, req.body);
    
    // Log the updated config (for debugging purposes)
    console.log('Config updated:', mockData);
    
    // Return success response
    res.status(200).json({ 
      success: true, 
      message: 'Configuration saved successfully' 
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

// Start server
app.listen(port, () => {
  console.log(`Mock server running at http://localhost:${port}`);
});