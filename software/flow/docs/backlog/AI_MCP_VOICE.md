# AI integration: MCP, board control, voice and notifications

Status: requested, planned; no implementation or architecture change approved.
Request recorded on 20 December 2026. Owner: Flow/host integration, with firmware
and hardware dependencies to evaluate separately. This is future work and does
not block the current firmware v1 consolidation or resume paused board tests.

## User outcome

Allow compatible ChatGPT/Claude clients to read measurements, inspect signals
and operate Spaghetti LAB through its existing control paths. Also explore a
microphone connected to the Backbone for spoken interaction, and board feedback
when an assistant or development task finishes. These are separate capabilities:
MCP alone does not provide speech recognition, conversational audio or an
assistant task-completion event source.

The initial proposal places the MCP server on the computer running Flow or a
host bridge. The MCU continues to expose its existing firmware capabilities.
Direct MCP on the MCU, independent cloud connectivity and audio on the MCU are
alternatives to investigate, not selected architecture. Implementation must
present a concrete architecture/contract plan and await user confirmation before
changing boundaries, protocols, scheduling, resources, hardware or safety.

## Planned tasks

| ID | Task | Dependencies and acceptance |
|---|---|---|
| AI-01 | Define the host MCP integration boundary | Map the actual current firmware wire protocol to Flow's session/control layer. Check compatibility rather than assuming existing Flow Protocol V1 documentation matches the consolidated firmware. Inventory reusable commands and missing operations. Present a concrete plan, supported client/transport matrix, lifecycle, authorization and reconnect behavior for approval before implementation. No parallel direct writer to the board. |
| AI-02 | Expose read-only board tools | After AI-01: discover boards and effective capabilities; read status, available measurements and bounded signal/capture results. Report board identity, units, timestamps/freshness, quality, unavailable features and errors. Test against the real board and disconnect/timeout paths; do not invent measurements or expose absent matrix functions. |
| AI-03 | Expose controlled board actions | After AI-01/02: selected measurement/capture and program controls through the same validated firmware paths used by Flow. Distinguish observation from electrically active changes; preserve ownership, safety, limits, Stop and exclusive sessions. Define user authorization and confirmation for actions with electrical effects. No bypass or autonomous widening of firmware capabilities. |
| AI-04 | Deliver assistant/task notifications to the board | Identify an actual completion-event source (client integration, supported hook or host automation) and route it through Flow to available board feedback, initially LEDs where suitable. Verify supported behavior separately for each client. Do not equate MCP protocol notifications with guaranteed ChatGPT/Claude background task notifications. Test event correlation, duplicates, disconnect and restoration of normal indications; preserve safety/OTA indications. |
| AI-05 | Explore voice interaction through a Backbone microphone | Identify microphone model/interface, wiring, audio capture needs, buffering and bandwidth; choose where transcription, assistant interaction and optional speech output run. Evaluate host-assisted use first, and document whether a host must remain connected. Speech capture/transcription/output are distinct from MCP tools. Decide whether audio capture can use existing acquisition services or requires a new firmware/hardware proposal. No pin selection or resource reservation assumed. |
| AI-06 | Qualify integrated use and document setup | After the applicable preceding tasks: actual supported clients controlling the actual board, permissions, errors, reconnect, task feedback and optional voice. Measure CPU/RAM, latency and bandwidth with normal firmware work active. Preserve the existing firmware function/timing requirements. Publish setup, supported features, limits and recovery instructions. |

## Firmware/hardware dependencies — investigation only

Do not add an MCP parser, audio service, task, buffer, pin assignment, protocol
field or network exposure to the MCU merely to record these tasks. First reuse
existing measurement, capture, program and LED contracts where they meet the
requirements. If something is missing, create a separately scoped firmware or
hardware proposal with budgets, timing, ownership, compatibility and physical
tests; stop dependent implementation until the user approves that plan.

Microphone/voice feasibility depends on actual hardware and interface. Existing
GPIO/ADC/capture support is not proof of usable audio acquisition. Conversational
response and optional playback require their own provider/client integration
and possibly output hardware. Provider availability, authentication, connection
requirements and streaming support must be verified when implementation starts;
no standalone ChatGPT/Claude-on-MCU capability is promised.

## First next step

When Flow work resumes, start AI-01 as design/discovery after reviewing the
current firmware/Flow integration. Bring the proposed plan to the user before
coding architectural changes. The current firmware checkpoint remains paused;
see [firmware resume](../../../../firmware/tools/RESUME_2026-12-20.md).
