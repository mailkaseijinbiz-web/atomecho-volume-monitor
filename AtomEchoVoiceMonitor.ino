#include <M5Atom.h>
#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <driver/i2s.h>

// ================= USER CONFIG =================
const char* ssid = "SSID-MKmPL4";
const char* password = "hYjxjH9S";
// ===============================================

WebServer server(80);
WebSocketsServer webSocket = WebSocketsServer(81);

// I2S Config for Atom Echo (SPM1423)
#define CONFIG_I2S_BCK_PIN 19
#define CONFIG_I2S_LRCK_PIN 33
#define CONFIG_I2S_DATA_PIN 22
#define CONFIG_I2S_DATA_IN_PIN 23

#define SPEAK_I2S_NUMBER I2S_NUM_0

#define MODE_MIC 0
#define MODE_SPK 1
#define DATA_SIZE 1024

// Web App HTML
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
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
                    const vol = data.volume; // 0 - 100 roughly
                    volumeEl.innerText = vol;
                    
                    // Visual updates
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

void InitI2S() {
    i2s_config_t i2s_config = {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX | I2S_MODE_PDM),
        .sample_rate = 16000,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
        .channel_format = I2S_CHANNEL_FMT_ALL_RIGHT,
        .communication_format = I2S_COMM_FORMAT_I2S,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count = 2,
        .dma_buf_len = 128,
    };

    i2s_pin_config_t pin_config;
    pin_config.bck_io_num = CONFIG_I2S_BCK_PIN;
    pin_config.ws_io_num = CONFIG_I2S_LRCK_PIN;
    pin_config.data_out_num = -1;
    pin_config.data_in_num = CONFIG_I2S_DATA_IN_PIN;

    i2s_driver_install(SPEAK_I2S_NUMBER, &i2s_config, 0, NULL);
    i2s_set_pin(SPEAK_I2S_NUMBER, &pin_config);
    i2s_set_clk(SPEAK_I2S_NUMBER, 16000, I2S_BITS_PER_SAMPLE_16BIT, I2S_CHANNEL_MONO);
}

void setup() {
    M5.begin(true, false, true); // Serial, I2C, RGB
    Serial.begin(115200);
    delay(10);
    
    // Connect to Wi-Fi
    Serial.println();
    Serial.println("Connecting to WiFi...");
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
        M5.dis.drawpix(0, 0xff0000); // Red waiting
    }
    Serial.println("");
    Serial.println("WiFi connected");
    Serial.println("IP address: ");
    Serial.println(WiFi.localIP());
    M5.dis.drawpix(0, 0x00ff00); // Green connected

    // Init I2S Mic
    InitI2S();

    // Start Web Server
    server.on("/", []() {
        server.send(200, "text/html", index_html);
    });
    server.begin();

    // Start WebSocket
    webSocket.begin();
    webSocket.onEvent([](uint8_t num, WStype_t type, uint8_t * payload, size_t length) {
        // Handle events if needed
    });
}

int16_t micData[128];
unsigned long lastBroadcast = 0;

void loop() {
    M5.update();
    webSocket.loop();
    server.handleClient();

    size_t bytesRead = 0;
    i2s_read(SPEAK_I2S_NUMBER, (char *)micData, 128 * 2, &bytesRead, portMAX_DELAY);

    if (bytesRead > 0) {
        uint64_t sum = 0;
        for (int i = 0; i < bytesRead / 2; i++) {
            sum += (micData[i] * micData[i]);
        }
        float rms = sqrt(sum / (bytesRead / 2));
        
        // Normalize/Scale nicely for UI (0-100 range roughly)
        // Adjust sensitivity here
        int volume = (int)(rms / 5.0); 
        if(volume > 100) volume = 100;
        
        // Simple smoothing or throttling to avoid saturating network
        if (millis() - lastBroadcast > 50) {
            String json = "{\"volume\":" + String(volume) + "}";
            webSocket.broadcastTXT(json);
            lastBroadcast = millis();
            
            // Local visual feedback (brightness)
            uint8_t brightness = map(volume, 0, 100, 0, 255);
            M5.dis.setBrightness(brightness);
            M5.dis.drawpix(0, 0x0000ff); // Blue flash proportional to volume
        }
    }
}
