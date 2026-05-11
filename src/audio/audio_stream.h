#pragma once
#include <WiFiClient.h>
#include "freertos/ringbuf.h"

#ifndef API_HOST
#error "API_HOST not defined — add to credentials.ini"
#endif
#ifndef API_PORT
#error "API_PORT not defined — add to credentials.ini"
#endif
#ifndef API_PATH
#error "API_PATH not defined — add to credentials.ini"
#endif
#ifndef MQTT_BROKER
#error "MQTT_BROKER not defined — add to credentials.ini"
#endif
#ifndef MQTT_PORT
#error "MQTT_PORT not defined — add to credentials.ini"
#endif
#ifndef MQTT_USER
#error "MQTT_USER not defined — add to credentials.ini"
#endif
#ifndef MQTT_PASS
#error "MQTT_PASS not defined — add to credentials.ini"
#endif
#ifndef MQTT_DEVICE_ID
#error "MQTT_DEVICE_ID not defined — add to credentials.ini"
#endif

extern RingbufHandle_t micRingBuf;
extern RingbufHandle_t responseRingBuf;
extern volatile bool isPlayingResponse;

void sendChunk(WiFiClient &client, uint8_t *data, size_t len);
void streamAudioToAPI();
void receiveAudioResponse(WiFiClient &client);
void sendAndReceiveAudio();