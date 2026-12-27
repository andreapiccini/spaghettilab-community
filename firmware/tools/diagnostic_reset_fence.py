"""Host-only fence for halted PC observers; never connects to or writes a target.

Arm after debugger attachment using its current log. Before any application TCB
read, halt both cores, read their PCs and check the appended log. Check again
before accepting the sample. Obtain bootloader ranges from the matching ELF;
this guard is not an image/boot-state verifier or a substitute for cleanup.
"""


class DiagnosticRestart(RuntimeError):
    """The observation window is invalid; do not interpret application RAM."""


class ResetFence:
    def __init__(self, initial_log: bytes, bootloader_ranges):
        if not isinstance(initial_log, bytes):
            raise TypeError("Debugger log must be bytes")
        if not initial_log or not initial_log.endswith(b"\n"):
            raise ValueError("Arm only at a complete, nonempty log boundary")
        ranges = tuple(bootloader_ranges)
        if not ranges or any(
            type(start) is not int or type(end) is not int or not 0 <= start < end <= 0x100000000
            for start, end in ranges
        ):
            raise ValueError("Require nonempty, half-open bootloader address ranges")
        self._initial_log = initial_log
        self._ranges = ranges

    def check(self, current_log: bytes, core_pcs):
        if not isinstance(current_log, bytes):
            raise TypeError("Debugger log must be bytes")
        if not current_log.startswith(self._initial_log):
            raise DiagnosticRestart("Debugger log changed or was truncated")
        if not current_log.endswith(b"\n"):
            raise DiagnosticRestart("Debugger log ends with an incomplete message")
        appended = current_log[len(self._initial_log) :].lower()
        if any(
            marker in appended
            for marker in (b"core was reset", b"debug controller was reset", b"reset cause (")
        ):
            raise DiagnosticRestart("Target reset after the observation fence")
        pcs = tuple(core_pcs)
        if len(pcs) != 2 or any(type(pc) is not int or not 0 <= pc <= 0xFFFFFFFF for pc in pcs):
            raise ValueError("Require one valid PC for each of the two halted cores")
        for core, pc in enumerate(pcs):
            if any(start <= pc < end for start, end in self._ranges):
                raise DiagnosticRestart(f"Core {core} is in bootloader code at {pc:#x}")
