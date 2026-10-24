#pragma once
namespace VoiceConfig {
// Fill on this computer when the server is ready. No cloud request with empty fields.
constexpr char WIFI_SSID[] = "";
constexpr char WIFI_PASSWORD[] = "";
constexpr char WEBSOCKET_URL[] = ""; // ws://IP:8000/xiaozhi/v1/ or wss://your-domain/...
constexpr char TOKEN[] = "";         // Device access token, if your server requires it.
// Required for wss://. Paste PEM root CA; TLS verification is never disabled.
constexpr char ROOT_CA[] = "";
constexpr int MIC_GAIN = 4; // INMP441 signed 24-bit data; saturating PCM conversion.
constexpr unsigned MAX_LISTEN_MS = 30000;
}
