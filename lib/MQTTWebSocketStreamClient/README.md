# MQTTWebSocketStreamClient

This was adopted from areve's [WebSocketStreamClient](https://github.com/areve/WebSocketStreamClient) and updated to
work with Mosquitto broker. 
## Bundled sources

`HttpClient`, `WebSocketClient` and `b64` are taken from
[ArduinoHttpClient](https://github.com/arduino-libraries/ArduinoHttpClient) 0.6.1 (Apache License 2.0).
`HttpClient` is modified (headers written in one call, `responseStatusCode()` is virtual) to fix
connections through Cloudflare; the library therefore does not depend on ArduinoHttpClient anymore.
