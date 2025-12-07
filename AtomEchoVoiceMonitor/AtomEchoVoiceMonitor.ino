#include <M5Unified.h>
#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <HTTPClient.h>

// ================= USER CONFIG =================
const char* ssid = "SSID-MKmPL4";
const char* password = "hYjxjH9S";
const char* triggerUrl = "https://script.google.com/macros/s/AKfycbxsD7vqS-m5cJYgDXjykaZD57fM1OPaka4Ko40lUL0I-6W_3n0mQZQRhoyv7oCASHZeGg/exec";
// ===============================================

WebServer server(80);
WebSocketsServer webSocket = WebSocketsServer(81);

// Web App HTML
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="ja">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Atom Echo ボリュームモニター</title>
    <style>
        body { font-family: "Hiragino Kaku Gothic ProN", "Hiragino Sans", "Segoe UI", Roboto, Helvetica, Arial, sans-serif; background: #111; color: #eee; display: flex; flex-direction: column; align-items: center; justify-content: center; height: 100vh; margin: 0; }
        h1 { font-weight: 300; margin-bottom: 40px; }
        .gauge-container { width: 300px; height: 300px; position: relative; display: flex; align-items: center; justify-content: center; }
        .circle-bg { position: absolute; width: 100%; height: 100%; border-radius: 50%; border: 10px solid #333; box-sizing: border-box; }
        .value-text { z-index: 10; font-size: 3rem; font-weight: bold; }
        .mic-icon { margin-top: 20px; width: 24px; height: 24px; fill: #666; }
        .status { margin-top: 20px; font-size: 0.8rem; color: #888; }
        
        /* Dynamic Ring */
        .ring {
            position: absolute;
            top: 50%; left: 50%;
            transform: translate(-50%, -50%);
            width: 280px; height: 280px;
            border-radius: 50%;
            background: radial-gradient(circle, rgba(0,255,128,0.2) 0%, rgba(0,0,0,0) 70%);
            opacity: 0;
            transition: width 0.1s ease, height 0.1s ease, opacity 0.1s;
        }
    </style>
</head>
<body>
    <h1>ボリュームモニター</h1>
    
    <div class="gauge-container">
        <div class="circle-bg"></div>
        <div class="ring" id="ring"></div>
        <div class="value-text" id="volume">0</div>
    </div>
    <div class="mic-icon">
        <svg viewBox="0 0 24 24"><path d="M12 14c1.66 0 3-1.34 3-3V5c0-1.66-1.34-3-3-3S9 3.66 9 5v6c0 1.66 1.34 3 3 3z"/><path d="M17 11c0 2.76-2.24 5-5 5s-5-2.24-5-5H5c0 3.53 2.61 6.43 6 6.92V21h2v-3.08c3.39-.49 6-3.39 6-6.92h-2z"/></svg>
    </div>
    <div class="status" id="status">接続中...</div>

    <script>
        const volumeEl = document.getElementById('volume');
        const ringEl = document.getElementById('ring');
        const statusEl = document.getElementById('status');
        
        function connect() {
            const ws = new WebSocket('ws://' + window.location.hostname + ':81');
            
            ws.onopen = () => {
                statusEl.innerText = '接続完了';
                statusEl.style.color = '#0f0';
            };
            
            ws.onmessage = (event) => {
                try {
                    const data = JSON.parse(event.data);
                    const vol = data.volume; 
                    volumeEl.innerText = vol;
                    
                    const scale = 1 + (vol / 50); 
                    const opacity = Math.min(vol / 40, 1);
                    ringEl.style.width = (280 * scale) + 'px';
                    ringEl.style.height = (280 * scale) + 'px';
                    ringEl.style.opacity = opacity;
                    ringEl.style.background = `radial-gradient(circle, hsl(${120 - vol}, 100%, 50%, 0.4) 0%, rgba(0,0,0,0) 70%)`;
                    
                } catch (e) { console.error(e); }
            };
            
            ws.onclose = () => {
                statusEl.innerText = '切断されました。再接続中...';
                statusEl.style.color = '#f00';
                setTimeout(connect, 2000);
            };
        }
        
        connect();
    </script>
</body>
</html>
)rawliteral";

void setup() {
    auto cfg = M5.config();
    M5.begin(cfg);
    
    Serial.begin(115200);
    delay(10);
    
    Serial.println("\nBooting Atom Echo Volume Monitor (M5Unified)...");

    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.println("\nWiFi connected");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());

    // Configure and initialize microphone
    auto mic_cfg = M5.Mic.config();
    mic_cfg.sample_rate = 16000;
    mic_cfg.stereo = false;
    mic_cfg.over_sampling = 2;
    mic_cfg.magnification = 16;
    mic_cfg.noise_filter_level = 0;
    M5.Mic.config(mic_cfg);
    
    M5.Mic.begin();
    
    Serial.printf("Mic enabled: %d\n", M5.Mic.isEnabled());
    
    server.on("/", []() {
        server.send(200, "text/html", index_html);
    });
    server.begin();

    webSocket.begin();
    webSocket.onEvent([](uint8_t num, WStype_t type, uint8_t * payload, size_t length) {});
    
    M5.Display.setBrightness(50);
    M5.Display.fillScreen(TFT_GREEN); // Green = Ready
    
    Serial.println("Ready!");
}

int16_t micBuffer[1024];  // Increased buffer size
unsigned long lastBroadcast = 0;
unsigned long lastDebug = 0;
unsigned long lastTrigger = 0;
bool triggerSent = false;
unsigned long ledOffTime = 0;

void loop() {
    M5.update();
    webSocket.loop();
    server.handleClient();

    // Turn off LED after 1 second
    if (ledOffTime > 0 && millis() > ledOffTime) {
        M5.Display.fillScreen(TFT_BLACK);
        ledOffTime = 0;
    }

    // Record audio using M5Unified Mic API
    if (M5.Mic.isEnabled()) {
        size_t bytesRead = M5.Mic.record(micBuffer, 1024, 16000);
        
        if (bytesRead > 0) {
            // Calculate RMS
            float sum = 0;
            size_t sampleCount = bytesRead / 2;  // 16-bit samples
            for (size_t i = 0; i < 1024; i++) {
                sum += (micBuffer[i] * micBuffer[i]);
            }
            float rms = sqrt(sum) * 100.0f / 12000.0f;
            
            int volume = (int)(rms / 2.0);  // Increased sensitivity
            //if(volume > 100) volume = 100;
            
            // Trigger HTTP request when volume > 100
            if (volume > 100 && !triggerSent) {
                HTTPClient http;
                http.begin(triggerUrl);
                int httpCode = http.GET();
                Serial.printf("[TRIGGER] Volume: %d, HTTP Code: %d\n", volume, httpCode);
                http.end();
                triggerSent = true;
                lastTrigger = millis();
                
                // Flash green LED for 1 second
                M5.Display.fillScreen(TFT_GREEN);
                ledOffTime = millis() + 1000;
            }
            
            // Reset trigger after 5 seconds
            if (triggerSent && (millis() - lastTrigger > 5000)) {
                triggerSent = false;
            }
            
            // Debug print every 0.1 sec
            if (millis() - lastDebug > 100) {
                 Serial.printf("[M5Unified] bytesRead: %d, Raw[0]: %d, RMS: %.2f, Vol: %d\n", bytesRead, micBuffer[0], rms, volume);
                 lastDebug = millis();
            }

            if (millis() - lastBroadcast > 50) {
                String json = "{\"volume\":" + String(volume) + "}";
                webSocket.broadcastTXT(json);
                lastBroadcast = millis();
            }
        }
    }
}
