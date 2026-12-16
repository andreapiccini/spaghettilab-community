# Local RX memory adaptation

Upstream base remains the libcanard commit in lib/DEPENDENCIES.json. The source
and header carry a local change; they are not byte-identical upstream exports.
Public source APIs, CAN framing, CRC, transfer IDs and timeouts are retained.
CanardRxSubscription's read-only internal layout changes, so dependent code must
be rebuilt. Never mix old/new binaries or directly index its internal fields.

The original subscription held128 pointers (one for every possible source),
even for empty/one-source subjects. That cost prevented192 received subjects
from coexisting with the firmware's advertised buffers and radio in2MiB PSRAM.
A sorted vector of actual states grows1/2/4/8; additional sources use linked
chunks of eight sorted states. The source ID uses original session tail padding.
All IDs0..127 remain accepted by libcanard (the bridge keeps its existing own
application node rules). The worst search is16 groups, at most64 key comparisons;
typical one-source subjects use one comparison. This replaces the upstream O(1)
index promise with a small explicit bound; CAN timing still needs board evidence.

A single unbounded contiguous vector was rejected by the real16KiB O1Heap tests:
growth required retaining old+new large allocations and could not admit all128
sources. Small chunks avoid that requirement. On the64-bit test platform a
48-byte session plus allocator overhead occupies64bytes, and an eight-state
chunk including its header occupies512bytes. Typical192 one-source sessions
thus remain within the existing16KiB arena. No outside/unaccounted allocator or
reduced source range is used. Payload buffers share the same arena as before;
resource exhaustion remains possible and fails without altering prior states.

Unsubscribe/replacement releases every pending payload, vector and chunk.
Growth preserves payload pointers, transfer timestamp/ID/toggle/interface and
CRC; unseen non-SOT frames allocate nothing. The direct tests use independently
encoded wire frames, a real16KiB O1Heap, all128 IDs, reverse insertions, replay,
ID wrap, timeout, failed vector/chunk allocation, partial payload relocation in
both vector/chunk, extent replacement and leak/invariant checks. Integration
also checks all192 application receivers before/after verifier memory pressure.
This does not certify physical CAN timing or the entire ESP SDK heap budget.
