/**
 * WebSocket Chat Room
 * Real-time multi-client messaging
 * Online user count, broadcast
 */

#include <Arduino.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>
#include <deque>

const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

int userCount = 0;

// The latest messages, for somebody who joins later. Kept in memory, so a restart clears them
#define MAX_HISTORY 20
std::deque<String> history;

void onWsEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, 
               AwsEventType type, void *arg, uint8_t *data, size_t len) {
  
  if (type == WS_EVT_CONNECT) {
    userCount++;
    Serial.printf("👤 User #%u connected | Total: %d\n", client->id(), userCount);
    
    for (const String& old : history) client->text(old);
    
    // Send user count to all clients
    String msg = "{\"type\":\"userCount\",\"count\":" + String(userCount) + "}";
    ws.textAll(msg);
    
    // Welcome message
    String welcome = "{\"type\":\"system\",\"msg\":\"User " + String(client->id()) + " joined\"}";
    ws.textAll(welcome);
    
  } else if (type == WS_EVT_DISCONNECT) {
    userCount--;
    Serial.printf("👋 User #%u disconnected | Total: %d\n", client->id(), userCount);
    
    String msg = "{\"type\":\"userCount\",\"count\":" + String(userCount) + "}";
    ws.textAll(msg);
    
    String goodbye = "{\"type\":\"system\",\"msg\":\"User " + String(client->id()) + " left\"}";
    ws.textAll(goodbye);
    
  } else if (type == WS_EVT_DATA) {
    String message = "";
    for (size_t i = 0; i < len; i++) {
      message += data[i] < 0x20 ? ' ' : (char)data[i];  // Control characters would break the JSON
    }
    
    Serial.printf("💬 User #%u: %s\n", client->id(), message.c_str());
    
    // Broadcast to all clients
    JsonDocument doc;  // Escapes quotation marks and the like
    doc["type"] = "message";
    doc["user"] = client->id();
    doc["msg"] = message;
    String broadcast;
    serializeJson(doc, broadcast);
    ws.textAll(broadcast);
    
    if (broadcast.length() <= 1000) {  // The page sends at most 300 characters
      history.push_back(broadcast);
      if (history.size() > MAX_HISTORY) history.pop_front();
    }
  }
}

const char html[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Chat Room</title><style>
body{font-family:system-ui;background:#0a0a0a;color:#fff;padding:20px;margin:0}
.header{background:linear-gradient(135deg,#3b82f6,#8b5cf6);padding:20px;border-radius:15px;margin-bottom:20px}
.users{color:#10b981;font-size:18px}
#messages{height:400px;overflow-y:auto;background:#1a1a1a;padding:15px;border-radius:10px;margin:20px 0}
.message{padding:10px;margin:5px 0;border-radius:8px;background:#2a2a2a}
.system{color:#fbbf24;font-style:italic}
.user{color:#3b82f6;font-weight:bold}
.input-group{display:flex;gap:10px}
input{flex:1;padding:15px;font-size:16px;background:#1a1a1a;color:#fff;border:2px solid #3b82f6;border-radius:8px}
button{background:#10b981;color:#fff;border:none;padding:15px 30px;font-size:16px;border-radius:8px;cursor:pointer}
button:active{transform:scale(0.95)}
</style></head><body>
<div class="header">
  <h1>💬 WebSocket Chat Room</h1>
  <div class="users">👥 <span id="userCount">0</span> users online</div>
</div>
<div id="messages"></div>
<div class="input-group">
  <input type="text" id="input" maxlength="300" placeholder="Type a message..." onkeypress="if(event.key=='Enter')send()">
  <button onclick="send()">Send</button>
</div>
<script>
const ws=new WebSocket('ws://'+location.hostname+'/ws');
const messages=document.getElementById('messages');
ws.onopen=()=>console.log('✅ Connected');
ws.onclose=()=>console.log('❌ Disconnected');
ws.onmessage=e=>{
  const data=JSON.parse(e.data);
  if(data.type=='message'){
    addMsg('user','User '+data.user+':',' '+data.msg);
  }else if(data.type=='system'){
    addMsg('system',data.msg,'');
  }else if(data.type=='userCount'){
    document.getElementById('userCount').textContent=data.count;
  }
};
// Adds plain text, never HTML: otherwise a message could run code in everybody's browser
function addMsg(labelClass,label,text){
  const div=document.createElement('div');
  div.className='message';
  const span=document.createElement('span');
  span.className=labelClass;
  span.textContent=label;
  div.append(span,text);
  messages.appendChild(div);
  messages.scrollTop=messages.scrollHeight;
}
function send(){
  const input=document.getElementById('input');
  if(input.value){
    ws.send(input.value);
    input.value='';
  }
}
</script></body></html>
)rawliteral";

void setup() {
  Serial.begin(115200);
  Serial.println("\n💬 WebSocket Chat Room\n");
  
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(500);
  Serial.println("✅ WiFi: " + WiFi.localIP().toString());
  
  ws.onEvent(onWsEvent);
  server.addHandler(&ws);
  
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *r){ 
    r->send(200, "text/html", html); 
  });
  
  server.begin();
  Serial.println("💬 Chat: http://" + WiFi.localIP().toString());
  Serial.println("✅ Ready for connections\n");
}

void loop() {
  ws.cleanupClients();  // Remove disconnected clients
  delay(100);
}

/*
 * WEBSOCKET:
 * - Full-duplex communication
 * - Real-time bidirectional
 * - Low latency
 * - Efficient bandwidth
 * 
 * FEATURES:
 * - Multi-client support
 * - Broadcast messages
 * - User join/leave notifications
 * - Online user count
 * - Message history (last 20, until a restart)
 * 
 * PROTOCOL:
 * ws:// or wss:// (secure)
 * Handshake via HTTP upgrade
 * Frame-based messaging
 * Ping/pong keep-alive
 * 
 * MESSAGE TYPES:
 * - Text frames (JSON)
 * - Binary frames (data)
 * - Control frames
 * - Fragmented messages
 * 
 * IMPROVEMENTS:
 * - Username authentication
 * - Private messaging
 * - Chat rooms/channels
 * - Message persistence
 * - File sharing
 * - Emoji support
 * - Read receipts
 * - Typing indicators
 * 
 * APPLICATIONS:
 * - Chat applications
 * - Live notifications
 * - Multiplayer games
 * - Collaborative editing
 * - Real-time dashboards
 * - Stock tickers
 * - IoT control panels
 * - Video chat signaling
 * 
 * SCALING:
 * - Max ~10 clients per ESP32
 * - Use Redis for multi-server
 * - Load balancing
 * - Message queue (RabbitMQ)
 */
