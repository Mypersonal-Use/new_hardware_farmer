// Simple in-memory storage for events (no database needed)
let events = [];
let deviceStatus = { connected: false, lastSeen: null };

export default function handler(req, res) {
  if (req.method === 'GET') {
    // Return dashboard data
    return res.json({
      events: events.slice(-10), // Last 10 events
      deviceStatus,
      timestamp: new Date().toISOString()
    });
  }
  
  if (req.method === 'POST') {
    const { action, deviceId } = req.body;
    
    if (action === 'test_buzzer') {
      // Simulate buzzer test
      events.push({
        id: Date.now(),
        type: 'manual_test',
        action: 'buzzer_test',
        timestamp: new Date().toISOString(),
        deviceId: deviceId || 'manual'
      });
      
      return res.json({ success: true, message: 'Buzzer test activated' });
    }
    
    if (action === 'test_fence') {
      // Simulate fence test
      events.push({
        id: Date.now(),
        type: 'manual_test',
        action: 'fence_test',
        timestamp: new Date().toISOString(),
        deviceId: deviceId || 'manual'
      });
      
      return res.json({ success: true, message: 'Fence test activated' });
    }
  }
  
  res.status(405).json({ error: 'Method not allowed' });
}