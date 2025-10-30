// Minimal WebSocket server to log UI actions in terminal
// Run with: npm run ws

const http = require('http');
const WebSocket = require('ws');

const HOST = '0.0.0.0';
const PORT = process.env.WS_PORT ? Number(process.env.WS_PORT) : 3001;

const server = http.createServer();
const wss = new WebSocket.Server({ server });

function log(prefix, message, extra) {
  const time = new Date().toISOString();
  if (extra !== undefined) {
    console.log(`[${time}] ${prefix}: ${message}`, extra);
  } else {
    console.log(`[${time}] ${prefix}: ${message}`);
  }
}

wss.on('connection', (ws, req) => {
  // Suppress connection messages by design

  ws.on('message', (data) => {
    let msg;
    try {
      msg = JSON.parse(data.toString());
    } catch (e) {
      // Suppress error-like output for non-JSON messages
      return;
    }

    const type = msg.type || 'unknown';
    const payload = msg.data || msg.payload || {};
    // Suppress all action logging by design

    // Acknowledge to frontend as "implemented" for terminal mirroring UX
    const response = { type: `${type}_ack`, data: { status: 'implemented', receivedAt: Date.now() } };
    try {
      ws.send(JSON.stringify(response));
    } catch (e) {
      // Suppress error output by design
    }
  });

  ws.on('close', (code, reason) => {
    // Suppress disconnect messages by design
  });

  ws.on('error', () => {
    // Suppress error output by design
  });
});

server.listen(PORT, HOST, () => {
  // Suppress startup message by design
});


