---
title: ESP-IDF HTTP Client Reference
doc_type: reference
topics: embedded, cloud-api
intent: long-term
status: active
created: 2026-04-05
source_url: https://docs.espressif.com/projects/esp-idf/en/stable/esp32/api-reference/protocols/esp_http_client.html
---

# ESP-IDF HTTP Client Reference

Source: ESP-IDF documentation
Retrieved: 2026-04-05

## Overview

The `esp_http_client` component provides APIs for making HTTP/HTTPS requests from ESP-IDF applications. This is the component the TTS firmware will use to call the ElevenLabs API.

## Key API Functions

### Initialization

```c
#include "esp_http_client.h"

esp_http_client_config_t config = {
    .url = "https://api.elevenlabs.io/v1/text-to-speech/VOICE_ID",
    .method = HTTP_METHOD_POST,
    .event_handler = http_event_handler,
    .buffer_size = 2048,         // response buffer
    .buffer_size_tx = 2048,      // request buffer
    .timeout_ms = 15000,
};

esp_http_client_handle_t client = esp_http_client_init(&config);
```

### Setting Headers

```c
esp_http_client_set_header(client, "xi-api-key", api_key);
esp_http_client_set_header(client, "Content-Type", "application/json");
```

### Setting POST Body

```c
const char *post_data = "{\"text\":\"Hello\",\"model_id\":\"eleven_flash_v2_5\"}";
esp_http_client_set_post_field(client, post_data, strlen(post_data));
```

### Performing the Request

```c
esp_err_t err = esp_http_client_perform(client);
if (err == ESP_OK) {
    int status = esp_http_client_get_status_code(client);
    int content_length = esp_http_client_get_content_length(client);
}
```

### Streaming Response (chunked)

For large audio responses, use the event handler to stream chunks:

```c
esp_err_t http_event_handler(esp_http_client_event_t *evt)
{
    switch (evt->event_id) {
    case HTTP_EVENT_ON_DATA:
        // evt->data points to the chunk data
        // evt->data_len is the chunk length
        // Process or buffer the PCM audio data here
        break;
    default:
        break;
    }
    return ESP_OK;
}
```

### Cleanup

```c
esp_http_client_cleanup(client);
```

## HTTPS / TLS Considerations

The ESP32-S3 supports TLS out of the box. For HTTPS:

- **No certificate verification needed for prototyping:** Set `skip_cert_common_name_check = true` in the config
- **Production:** Embed the CA certificate and use `cert_pem` in the config
- The ESP-IDF TLS stack handles SSL/TLS negotiation automatically

```c
esp_http_client_config_t config = {
    .url = "https://api.elevenlabs.io",
    // For prototyping:
    .skip_cert_common_name_check = true,
    // For production:
    // .cert_pem = elevenlabs_root_ca_pem_start,
};
```

## Required Component

Add to `main/CMakeLists.txt`:

```cmake
REQUIRES
    esp_http_client
```

## Memory Constraints

The ESP32-S3 has ~512 KB SRAM. For receiving audio:
- Use chunked/streaming reads instead of buffering the entire response
- Write chunks to SPI flash or feed them directly to I2S as they arrive
- A typical spoken greeting of 2–3 seconds at 16 kHz mono 16-bit is only ~64–96 KB

## Timeout Recommendations

- ElevenLabs API latency: ~75 ms (Flash model) to ~2 s (Multilingual)
- Add generous buffer for network latency
- Recommended timeout: 15–30 seconds for the full request cycle
