# HAL-05 bench bus ownership and timing

`i2c B ADDR REG N` accepts B0/internal or1/user, a7-bit address, an8-bit register,
and1..32 bytes. Numbers use C base0 notation; invalid/trailing/overflowed input
is rejected before allocation/admission. Oversized counts are errors rather
than silent truncation to the existing32-byte diagnostic buffer.

The actual HAL borrows both TX and RX until the matching terminal completion.
It has no cancel/quiescence API. The bench therefore has one four-entry completion
queue and two persistent32-byte RX descriptors with their own register byte and
operation identifier. The diagnostic wait is bounded to1s. Timeout or queue
error returns to the console without releasing/reusing pending buffers. A later
command drains correlated late notices first and returns HAL_BUSY while either
descriptor remains owned. An unrelated notice does not retire another request.
No stack RX/register address remains in an abandoned asynchronous request.

Successful I2C output requires an exact-length, matching completion. Admission,
NACK and other terminal failures are returned unchanged; malformed lengths
return HAL_IO. The HAL's firmware queues,50ms SDK I/O timeout and capacities
were not changed. The1s bound belongs only to the interactive diagnostic wait;
it is not cancellation or evidence that the hardware stopped.

`bus_return_time` submits two real32-byte INA226 reads, without waiting between
them. It prints queued-admission return time and separately the first/cold
return time, then waits for both terminal results. The queued measurement checks
the intended already-started transaction path; cold setup cost remains visible.
The probe does not assert that physical wires were still busy at the second
admission. A refused second admission still retains and waits for the first.
The command returns actual transfer failure instead of the former false success.
The original <50us acceptance is a final physical timing measurement; no host
simulator duration or mocked7us figure proves it.

Eight actual-bench-source HAL-boundary cases cover strict arguments and setup,
exact printed data, admission/NACK/short/oversized results, two pending requests
before the first completion, reverse retirement, delayed TX/RX pointer lifetime,
refused second admission, queue errors, unrelated notices and partial retirement
of two timed-out descriptors. An additional native integration uses the actual
SIM HAL/engine: modeled INA226 registers produce22/60 at registerFF, an absent
device produces NACK, the probe submits two requests, and an actual delayed RX
write/notice arrives after the command timeout before safe reuse. It does not
inject a completion, set time to force retirement, or test a physical sensor.
The SIM may consume TX earlier than the ESP worker; the boundary test explicitly
retains and dereferences TX at completion, and the actual ESP source establishes
the stricter borrowed-buffer contract.

SPI/UART physical driver behavior and real scheduling remain separate acceptance work.
The target backend's separate queue-publication/task-failure defect is now
corrected with atomic reservation and private worker context; its actual-source
SDK-boundary evidence and remaining limits are in BUS_HAL.md. Physical driver
and scheduling acceptance is still separate from the bench-source tests. UART expansion wiring is unspecified
in the Vault map: GPIO43/44 in the BSP is a provisional assumption shared with
SPI/default UART console. The actual pin assignment/schema has been requested;
no wiring change or physical test is inferred or performed.
