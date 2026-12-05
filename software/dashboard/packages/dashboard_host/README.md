# dashboard_host

Protocol V1 adapter and EdgeHost **below** `HostPort`. Flutter screens do not import
this package (only `main.dart`, for wiring).

- `ProtocolV1Adapter`: decoded records → `ExposurePoint`
- `MqttCoreTransport`: MQTT Protocol V1 (`modules/+/records`, `requests/<client>`)
- `LoopbackMqttBroker` + `SimulatedCore`: in-process Core (default **Live Core**)
- `NetworkMqttBroker`: TCP `mqtt://` (dart:io) or WebSocket `ws://` (Flutter web)
- `EdgeHost`: live `HostPort` over MQTT; layout/packs stay on an internal FakeHost
- `CloudHost`: `HostPort` over HOST_API JSON (`https://…/v1` or `cloud://loopback`)
- `CompositeHost`: demo home + live Core + added MQTT/cloud Cores
- Pack store: `installStorePack` verifies Ed25519 signatures
- Identity: `login` / `GET /v1/me`; site users; Support Grant; HTTP Bearer JWT on CloudHost

MQTT address: `mqtt://127.0.0.1:1883/<base>/v1/cores/<id>` or
`ws://127.0.0.1:9001/v1/cores/<id>`. On the web, `mqtt://` is rewritten to WebSocket
port 9001 (`make broker`).

Cloud address: `https://host.example/v1` (HTTP polling, optional JWT after login) or
`cloud://loopback` for the same JSON in-process.

V1 firmware RECORDs do not carry field values (CBOR 0–3). The host also accepts key
4 `{fieldId: value}` to update gauges; without it, commands still work and numbers
keep their last known value.

No MQTT/CBOR in Flutter screens. No automations.
