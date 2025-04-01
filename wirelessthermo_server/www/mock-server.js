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

// Mock API endpoints
app.get('/api/config', (req, res) => {
  res.json(mockData);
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