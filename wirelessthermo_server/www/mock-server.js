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

// Start server
app.listen(port, () => {
  console.log(`Mock server running at http://localhost:${port}`);
});