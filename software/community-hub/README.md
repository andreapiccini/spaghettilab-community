# Spaghetti LAB Community Hub

Local central server for the NFC catalog, marketplace, firmware, projects, polls and
contests. Requires Node.js 22 or later; no dependencies to install.

## Run locally

From this folder: `npm start`. On Windows, `./start.ps1` starts it in the background
without an extra window and avoids a second instance on the default port.

- Admin panel: http://127.0.0.1:8790/admin
- The Flow app uses this address automatically. The server button on its home page
  lets you change it.
- Persistent data and files live in `data/`, which is excluded from Git. To back up,
  stop the service and copy the whole folder. Run only one instance per data folder.
- To stop the background process, find the Community Hub Node process by its
  `src/server.mjs` path and stop it. A foreground service stops with Ctrl+C.

The local panel automatically authenticates only requests from the local machine
with a local origin. An admin key is generated in `data/admin-token.txt`; do not
share it. Sessions expire after 24 hours and when the server restarts. Accounts and
scrypt-hashed passwords persist.

## Publishing

The panel sections manage articles/projects, NFC modules, packages, polls, contests
and submissions. Create a draft, upload the cover (PNG/JPEG/WebP) or a file (max
64 MiB), fill in the fields and select **Published** before saving. Draft files are
only available to admins. Removing an item unpublishes it and keeps its history.

Modules use the full registry/manufacturer/type key. An optional electrical pinout
must contain six pins consistent with the four configurable modes: 5V, four signals,
GND. I²C uses SDA and SCL on the first two signals. The published catalog syncs the
app's physical configuration; local project definitions take precedence.

For firmware, choose the Firmware type, set the version and target board, upload the
signed binary produced by the build, then publish. Publishing notifies connected
clients over SSE and updates the marketplace; users download the file with a SHA-256
check. Installing it on the Backbone follows the existing OTA flow, with a
compatibility check and a user choice. Publishing never starts a flash by itself.

Capability packs and device profiles can include the JSON manifest in the format
already supported by the app marketplace. The file can be downloaded from the Market
section; the manifest index also feeds the Capability Marketplace. The SHA-256 check
protects download integrity; trust in the package signature is still handled by the
existing checks.

Polls require an account: one vote per account, which can be changed while the poll
is open. Contests accept one submission per account. The Submissions section lists
the projects and lets admins award a prize, publishing the winner's public name and
title. The initial content is demo data and can be edited.

## Hosting

Configuration through environment variables:

| Variable | Default / use |
| --- | --- |
| `HUB_HOST` | `127.0.0.1`; for hosting, use the intended internal interface |
| `HUB_PORT` | `8790` |
| `HUB_DATA_DIR` | Server `data` folder; persistent volume |
| `HUB_ADMIN_TOKEN` | Required when not listening locally; long random secret |
| `HUB_LOCAL_ADMIN` | `0` disables automatic local access |
| `HUB_PUBLIC_ORIGIN` | HTTPS origin of the server, e.g. `https://hub.example.org` |
| `HUB_ALLOWED_ORIGINS` | Comma-separated client origins; default localhost and 127.0.0.1 on port 5173 |
| `HUB_SECURE_COOKIES` | `1` for Secure admin cookies behind HTTPS |

Expose it through an HTTPS reverse proxy, set the public origin and the client
origins, keep data on persistent storage and allow unbuffered SSE connections. The
client accepts HTTP only on loopback and keeps a copy of the last catalog for offline
browsing. This implementation uses an atomic JSON store for a single instance; for
several instances and large volumes, move to a shared database. Password recovery,
e-mail verification, payments and automatic desktop app updates are not included.

## API and tests

Versioned API `/api/v1`: `sync` (ETag), `nfc`, `marketplace-index`, `events` (SSE),
`files/:sha256`, `auth/*`, `account`, `polls/:id/vote`, `contests/:id/submissions`,
`admin/state`, `admin/uploads`, `admin/{modules,packages,posts,polls,contests}`,
`admin/awards`.

`npm test` checks publishing, draft protection, downloads, push, NFC uniqueness,
electrical configuration, votes, submissions, awards, concurrent writes and
persistence.
