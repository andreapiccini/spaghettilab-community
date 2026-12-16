# Complete-line diagnostic console

FND-07 uses the actual bench command table: hello replies OK, an unknown name
replies ERR unknown, help lists the registered names/help, and handler errors
are printed as ERR 0x.... The production hello callback and table are unchanged.
The current bench SDK configuration selects the USB Serial/JTAG console; board,
demo and binary usb_echo images do not contain the bench-ready marker.

The input buffer remains128 bytes (127 payload bytes plus terminator) and the
argument limit remains8 words. Input is accumulated byte by byte until CR or LF;
CRLF produces one command and a harmless empty line. Temporarily unavailable
stdio input is cleared and retried after one FreeRTOS tick, retaining the prefix
without dispatching it. This avoids treating a partial read as a complete command
and avoids spinning continuously on EOF/error while idle. There is no new task,
heap buffer or transport/session handshake. Partial text across read gaps is
intentional; these tests do not establish disconnect/session fencing.

Overlong input and embedded NUL invalidate the entire physical line. Bytes are
discarded through its terminator; one HAL_INVALID_PARAM response is emitted and
normal parsing resumes at the next line. A complete127-byte payload remains
valid. More than8 words rejects the whole command instead of silently dropping
arguments; help rejects extra arguments. A fragment without a line terminator
is never dispatched. Whitespace-only and blank lines still produce no response.
No HAL handler can run merely because a read buffer or word array filled up.

The actual local SDK USB VFS implementation was inspected: reads can return the
currently available prefix or EWOULDBLOCK when no byte is available. The host
fixture models transient stdio EOF/error gaps and legacy fgets partial reads;
it is not a measurement of a specific Newlib buffering schedule or physical USB.
New code retains its own prefix regardless of the stdio chunk boundary.

Ten cases compile the actual main loop and command table. Only character input,
idle scheduling and HAL command callbacks are modeled; real hello, help,
lookup, error formatting and dispatch execute. Cases check required hello/unknown
responses, exact handler/arguments/error routing, transient gaps without early
calls, unterminated input, overlong-line suffix discard/recovery,127-byte and
8-word boundaries, word overflow, embedded NUL, full actual help and console use
when CAN startup fails. Archived old main with the same table/fixture reproduces
all three focused failures: partial-prefix execution, overlong-prefix execution
and word truncation. Test stdio stops the infinite loop only after input is
exhausted; stdout is restored before assertions. No hardware callback is invoked.

Together with9 PWM/IRQ diagnostic,7 LED and9 storage cases,4/4 groups35cases
pass normal0.86s and ASan/UBSan1.36s. All four SDK builds pass:
board0x15eb10, bench0x66630, demo0x15d720, usb_echo0x36cc0. Exact image hashes
and marker checks are recorded. Only the bench loop changed, with the same
buffer/word bounds; stack peak, input latency, idle CPU load and actual serial
hello/pippo tests remain final physical acceptance. No full simulator/native
suite rerun or physical console certification is claimed here.
