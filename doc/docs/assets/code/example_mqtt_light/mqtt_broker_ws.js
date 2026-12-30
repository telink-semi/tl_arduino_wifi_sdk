/********************************************************************************************************
 * @file    mqtt_broker_ws.js
 *
 * @par     Copyright (c) 2026, Telink Semiconductor (Shanghai) Co., Ltd. ("TELINK")
 *
 *          Licensed under the Apache License, Version 2.0 (the "License");
 *          you may not use this file except in compliance with the License.
 *          You may obtain a copy of the License at
 *
 *              http://www.apache.org/licenses/LICENSE-2.0
 *
 *          Unless required by applicable law or agreed to in writing, software
 *          distributed under the License is distributed on an "AS IS" BASIS,
 *          WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *          See the License for the specific language governing permissions and
 *          limitations under the License.
 *
 *******************************************************************************************************/

const aedes = require('aedes')();
const http = require('http');
const WebSocket = require('ws');
const os = require('os');

const PORT = 4567;
const IP = '0.0.0.0';

function getLocalIp() {
  const interfaces = os.networkInterfaces();
  for (let name of Object.keys(interfaces)) {
      for (let iface of interfaces[name]) {
          if (iface.family === 'IPv4' && !iface.internal) {
              return iface.address;
          }
      }
  }
  
  return '127.0.0.1';
}


// Create HTTP server (WebSocket server depends on HTTP server)
const httpServer = http.createServer();

// Create WebSocket server and mount it to HTTP server
const wss = new WebSocket.Server({ server: httpServer, path: '/mqtt' });

// Listen for messages from WebSocket
wss.on('message', (ws, data) => {
  // Print message in Hex format
  console.log('🟢 Received message:', data.toString('hex'));
});

wss.on('connection', (ws) => {
  // Create a duplex stream to connect WebSocket and Aedes
  const duplex = WebSocket.createWebSocketStream(ws);
  // Pass the WebSocket stream to Aedes for handling
  aedes.handle(duplex, (error) => {
    if (error) {
      console.error('❌ WebSocket processing error:', error.message);
    }
  });
});

// Start HTTP server (WebSocket server will start with it)
httpServer.listen(PORT, IP, () => {
  let address = getLocalIp();
  console.log('='.repeat(50));
  console.log('✅ MQTT broker started successfully (based on WebSocket)');
  console.log(`📍 Listening address: ${address}:${PORT}`);
  console.log(`🔗 Client connection: ws://${address}:${PORT}`);
  console.log('='.repeat(50));
});

// ===== Event listeners =====

// Client connected
aedes.on('client', (client) => {
  console.log(`🟢 Client connected: ${client.id} (from websocket)`);
  // console.log(client)
});

// Client disconnected
aedes.on('clientDisconnect', (client) => {
  console.log(`🔴 Client disconnected: ${client.id}`);
});

// Client subscribes to a topic
aedes.on('subscribe', (subscriptions, client) => {
  const topics = subscriptions.map(s => s.topic).join(', ');
  console.log(`📥 Client ${client.id} subscribed to: [${topics}]`);
});

// Client unsubscribes from a topic
aedes.on('unsubscribe', (unsubscriptions, client) => {
  console.log(`📤 Client ${client.id} unsubscribed from: [${unsubscriptions.join(', ')}]`);
});

// Message published
aedes.on('publish', (packet, client) => {
  if (client) {
    const payloadLength = packet.payload.length;
    console.log(`📤 Client ${client.id} published to "${packet.topic}": Length ${payloadLength}`);
  }
});

// Client authentication (optional)
aedes.on('clientReady', (client) => {
  console.log(`✅ Client ${client.id} is ready`);
});

// Error handling
aedes.on('clientError', (client, err) => {
  console.error(`❌ Client ${client?.id} error:`, err.message);
});

httpServer.on('error', (err) => {
  console.error('❌ Server error:', err.message);
});

// Graceful shutdown handling
process.on('SIGINT', () => {
  console.log('\n🛑 Shutting down MQTT broker...');
  
  // Close all client connections
aedes.clients.forEach(client => {
    client.close();
  });
  
  httpServer.close(() => {
    console.log('✅ MQTT broker has been safely shut down');
    process.exit(0);
  });
});

// Display current number of connections
setInterval(() => {
  const clientCount = Object.keys(aedes.clients).length;
  console.log(`📊 Current connected clients: ${clientCount}`);
}, 30000); // Every 30 seconds, display once
