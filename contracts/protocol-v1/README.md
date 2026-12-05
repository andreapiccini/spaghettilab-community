# Protocol V1

The board and the host exchange small **CBOR** messages (max 2048 bytes of payload).
The same messages travel over USB serial, BLE and MQTT.

## Message format

A request is a CBOR map with four integer keys:

| Key | Request | Response |
|---:|---|---|
| 0 | protocol version (`1`) | protocol version (`1`) |
| 1 | correlation id (your choice, echoed back) | same correlation id |
| 2 | operation id | status code |
| 3 | payload (byte string, CBOR inside) | payload (byte string) |

Example: `GET_STATUS` (operation 2) with correlation id 1 and empty payload.

```
request   bf 00 01 01 01 02 02 03 40 ff
response  bf 00 01 01 01 02 00 03 40 ff     status 0 = OK
```

More examples, with their decoded form, are in [`vectors/v1/`](vectors/v1/).

## Operations

| ID | Operation | ID | Operation |
|---:|---|---:|---|
| 1 | `GET_CATALOG` | 17 | `VALIDATE_CONFIG` |
| 2 | `GET_STATUS` | 18 | `GET_AUDIT_LOG` |
| 3 | `APPLY_CONFIG` | 19 | `GET_JOB_STATUS` |
| 4 | `LIST_DISCOVERY` | 20 | `GET_TOPOLOGY` |
| 5 | `SCAN_DISCOVERY` | 21 | `GET_RESOURCES` |
| 6 | `ACCEPT_DISCOVERY` | 22 | `LIST_DEVICE_PROFILES` |
| 7 | `MODULE_COMMAND` | 23 | `GET_DEVICE_PROFILE` |
| 8 | `GET_UPDATE_STATUS` | 24 | `VALIDATE_DEVICE_PROFILE` |
| 9 | `GET_CAPABILITIES` | 25 | `INSTALL_DEVICE_PROFILE` |
| 10 | `GET_CONNECTIVITY_STATUS` | 26 | `REMOVE_DEVICE_PROFILE` |
| 11 | `ACQUIRE_CONNECTIVITY_LEASE` | 27 | `GET_FEATURES` |
| 12 | `RELEASE_CONNECTIVITY_LEASE` | 28 | `OPEN_BLE_UPDATE` |
| 13 | `OPEN_NETWORK_MAINTENANCE` | 29 | `WRITE_BLE_UPDATE` |
| 14 | `OPEN_WIFI_UPDATE` | 30 | `FINISH_BLE_UPDATE` |
| 15 | `FACTORY_RESET` | 31 | `CANCEL_BLE_UPDATE` |
| 16 | `GET_CONFIG` | | |

Status codes: `OK=0`, `INVALID_ARGUMENT=1`, `UNSUPPORTED=2`, `UNAUTHORIZED=3`,
`CONFLICT=4`, `BUSY=5`, `UNAVAILABLE=6`, `TIMEOUT=7`, `RESOURCE_EXHAUSTED=8`,
`MALFORMED_REQUEST=9`, `INTERNAL_ERROR=10`.

Events sent by the board without a request: `RECORD=1` (sensor data), `STATUS=2`,
`DISCOVERY=3`, `CONNECTIVITY=4`.

## Try it from the command line

No board needed with `--fake`:

```sh
cd firmware/backbone
make host-tools
make spaghetti ARGS='catalog --fake --json'
make spaghetti ARGS='config validate configs/lab.json --fake'
make spaghetti ARGS='--transport serial status'     # real board on USB
```

## Python

```python
# run from firmware/backbone/tools (requires: pip install cbor2)
from spaghetti_protocol import Operation, encode_request, decode_response

request = encode_request(correlation_id=1, operation=Operation.GET_STATUS)
# send `request` over the transport, read the reply bytes, then:
correlation_id, status, status_code, payload = decode_response(reply)
```

## TypeScript

```ts
import { SpaghettiClient, MqttProtocolTransport } from "@spaghettilab/protocol";

const transport = new MqttProtocolTransport(connection, {
  coreId,                 // lowercase hex device id
  clientId: "my-app",
  baseTopic: "spaghetti",
});
const client = new SpaghettiClient(transport);
```

The SDK lives in `firmware/backbone/tools/sdk/typescript/` (not published on npm).

## MQTT topics

Under `<base>/v1/cores/<core_id>/`:

| Topic | Direction |
|---|---|
| `requests/<client_id>` | host → board |
| `responses/<client_id>` | board → host |
| `state`, `catalog` | board → host, retained |
| `modules/<key>/records` | board → host, sensor data |
| `discovery` | board → host |

BLE details: [`PROTOCOL_V1_BLE.md`](../../firmware/backbone/subsys/communication/PROTOCOL_V1_BLE.md).

## Compatibility rules

Protocol V1 only grows: ids never change meaning and are never reused, new
operations get the next free id, and a breaking change means Protocol V2. When the
protocol changes, update `manifest.json`, the implementations, the vectors and the
tests together, then run:

```sh
python contracts/protocol-v1/verify_contract.py
```
