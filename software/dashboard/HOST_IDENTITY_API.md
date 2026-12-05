# Host Identity API V1

**Status:** FakeHost + HOST_API V1.9 (stub, site users, Support Grant)  
**Presentation:** [HOST_API.md](HOST_API.md)

Identity and tenancy. The Flutter app only talks to `HostPort` (`login`, `logout`,
`currentSession`, `selectSite`, site users, Support Grant). Real JWTs and org/site CRUD
belong to the production host. FakeHost issues an opaque `dev.*` token, not a JWT.

JSON **camelCase**. Errors: `offline` | `unauthorized` | `internal`.

---

## Session

```json
{
  "token": "dev.admin@demo.local.site-casa",
  "user": {
    "userId": "user-admin",
    "email": "admin@demo.local",
    "displayName": "Admin demo"
  },
  "sites": [
    {
      "siteId": "site-casa",
      "name": "Demo home",
      "orgId": "org-demo",
      "roles": ["site_admin"],
      "scopes": ["dashboard.view", "dashboard.command"]
    }
  ],
  "selectedSiteId": "site-casa",
  "expiresAt": "2026-08-18T04:00:00Z"
}
```

Expected claims for a production JWT: `sub`, `orgId`, `siteId`, `roles[]`,
`scopes[]`, `exp`. No secrets in the payload.

---

## Endpoints

| `HostPort` | REST |
|---|---|
| `login` | `POST /v1/auth/login` `{ email, password }` → session |
| `logout` | `POST /v1/auth/logout` |
| `currentSession` | `GET /v1/me` |
| `selectSite` | `POST /v1/auth/select-site` `{ siteId }` → session |
| `listSiteUsers` | `GET /v1/sites/{siteId}/users` |
| `inviteSiteUser` | `POST /v1/sites/{siteId}/invites` `{ email, role }` → invite |
| `revokeSiteUser` | `POST /v1/sites/{siteId}/users/{userId}/revoke` |
| `listSiteSessions` | `GET /v1/sites/{siteId}/sessions` |
| `listSupportGrants` | `GET /v1/sites/{siteId}/support-grants` |
| `requestSupportGrant` | `POST /v1/sites/{siteId}/support-grants` |
| `approveSupportGrant` | `POST /v1/sites/{siteId}/support-grants/{grantId}/approve` |
| `revokeSupportGrant` | `POST /v1/sites/{siteId}/support-grants/{grantId}/revoke` |

`GET /v1/me` without a valid session → `unauthorized`.

Site users require `host.user.manage`. Invite: `role` only `viewer` | `operator`
(`integrator` → `unauthorized`). A revoke cannot target the caller. Sessions are read-only.

```json
{
  "userId": "user-viewer",
  "email": "viewer@demo.local",
  "displayName": "Viewer demo",
  "role": "viewer",
  "status": "active"
}
```

`status`: `active` | `invited` | `revoked`.

### Support Grant

`spaghetti_support` can enter a site only with an unexpired `approved` grant
(`approvedBy` required). Session scopes: `dashboard.view` + `host.support.session`.
Demo duration: 8 hours. Audit: `support_request` / `support_approve` / `support_revoke`.

```json
{
  "grantId": "grant-1",
  "siteId": "site-casa",
  "requesterEmail": "admin@demo.local",
  "approvedByEmail": "admin@demo.local",
  "status": "approved",
  "scope": "read_only",
  "channel": "demo://loopback",
  "createdAt": "2026-08-20T13:00:00Z",
  "expiresAt": "2026-08-20T21:00:00Z"
}
```

`status`: `pending` | `approved` | `revoked` | `expired`.  
`scope`: `read_only` (demo). `channel` is opaque: **no permanent port**.

Production tunnel options (infrastructure choice, not in FakeHost):

| Channel | Note |
|---|---|
| Reverse SSH / WireGuard outbound | The site opens the connection outward; no 24/7 inbound |
| Tailscale ACL | Only nodes in the grant, expiry via ACL |
| HTTPS mTLS | Time-limited certificate on the grant, revoke = CRL/short TTL |

A partner on a site **already** in its portfolio uses the permanent role. On any
other site: same grant flow.

HTTP: `Authorization: Bearer <token>` header on later calls (CloudHost).

### Reserved

`CustomerOrg` / `Site` CRUD. Production tunnel.

---

## Scope

| Scope | Dashboard use |
|---|---|
| `dashboard.view` | Canvas, points, history, Cards/Schematic view |
| `dashboard.command` | Manual commands on exposed points |
| `dashboard.appearance.edit` | Theme / Appearance |
| `dashboard.layout.edit` | Edit layout and scene |
| `dashboard.marketplace` | Packs and styles |
| `host.user.manage` | Site users |
| `host.system.manage` | Add host systems |
| `host.support.grant.approve` | Support Grant |
| `host.support.session` | Grant session |
| `nodered.view` / `.edit` / `.deploy` | Node-RED |
| `partner.site.manage` / `partner.brand.manage` | Multi-site partner |

Role → scope matrix: `scopesForRole` in `dashboard_domain`. Enforcement on the host
(`FakeHost.requireScope`); the UI hides but does not authorise.

---

## Demo accounts (FakeHost)

| Email | Password | Role |
|---|---|---|
| `viewer@demo.local` | `viewer` | viewer |
| `operator@demo.local` | `operator` | operator |
| `admin@demo.local` | `admin` | site_admin |
| `partner@demo.local` | `partner` | partner_admin (Home + Greenhouse) |
| `support@demo.local` | `support` | spaghetti_support (only with an approved grant) |

`FakeHost(requireLogin: true)` starts without a session. Without the flag, the session
is `site_admin` (tests and internal hosts).
