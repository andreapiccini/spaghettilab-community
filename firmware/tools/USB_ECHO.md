# HAL-08 reproducible USB diagnostic

**Hardware follow-up, 16 December 2026:** the diagnostic entry now explicitly sets
MCU outputs safe, allocates a bounded four-notice Alert queue, arms the existing
protection and only then inhibits outputs/starts USB. The previous cold-boot
inhibit failed before USB initialization; actual-entry regression tests cover
that order and failures. The 10 KiB physical transfer passed on the USB-only board
without crossbar. See [HARDWARE_USB_2026-12-16.md](HARDWARE_USB_2026-12-16.md).
Statements below about no flash/physical proof describe the earlier checkpoint.

This explicit image replaces the old instruction to edit firmware_start by hand.
It is not the Flow firmware or the bench text console. Build with the same
ESP-IDF5.5.x and Python dependencies as board (verified5.5.4):

```sh
cmake --preset usb_echo
cmake --build --preset usb_echo
```

If CMake selects another Python without the project's dependencies, configure
with `-DPython3_EXECUTABLE="$PWD/.venv/bin/python"` after preparing that environment
as in README.md. The image is build/usb_echo/backbone.bin. Loading it and all
physical cable tests remain the final hardware phase; no flash has been run.
The ordinary board, bench and demo presets do not enable SBB_USB_ECHO.

The image first inhibits outputs, then owns USB through hal_usb_set_receiver.
It never starts Flow, pairing, program execution or radio. Primary and secondary
consoles must not use USB Serial/JTAG; a compile guard rejects those settings.
The preset retains the UART console. Only this diagnostic image contains the
USB echo retirement marker; the production image excludes the bench-ready marker.

After the final hardware setup, run the client in a pyserial environment:

```sh
python tools/usb_echo.py /dev/tty.usbmodemXXXX
```

The client checks10 KiB of OS-random bytes exactly. At most256bytes are in flight;
it handles partial writes and reads without repeating accepted prefixes. The
whole-run monotonic deadline defaults to5s and is configurable with --timeout.
A write timeout with unknown progress, read mismatch or disconnect fails the run;
there is no automatic reconnect or command replay. --help needs no serial module.

The target has a256byte accumulator and16 bounded USB events; it sends at most
once per round and processes at most16 events. A disconnected event, overflow,
invalid SDK count, receive/send error or2s without pending-TX progress retires the
run, unregisters the receiver and discards buffered bytes. Reset the diagnostic
before retrying after failure/disconnection. Idle before a client connects does
not consume the pending-TX deadline. Bytes already accepted by the USB driver
cannot be retracted; software tests do not certify physical delivery or cable
reconnection. It is not an OTA acceptance image and does not confirm a trial boot.

Software checks compile the actual diagnostic and actual ESP USB/platform-service
sources against declared HAL/SDK boundaries. Six echo-state cases cover exact
10KiB, partial/zero progress, disconnect/retirement, overflow, bad lengths,
timeouts and errors. Three actual USB-source cases cover install/task failures,
cleanup/retry, data/connect/disconnect/reconnect events, receiver detachment and
partial/zero writes. Four Python cases cover exact10KiB, corrupted data, deadlines,
I/O failure and invalid counts/arguments. Four actual platform-service cases
cover timer create/start ownership, callback completion and full-u32 timeout
rounding. Four bench-timer cases cover arguments, retry, repeated measurements,
stale ticks and queue errors. These are models, not USB/RTOS hardware measurements.
