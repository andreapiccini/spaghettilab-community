# I²C driver editor and Run Deploy

Name, protocol, device address and address bits are set in the top bar. Steps
contain only the message that follows the address: for a register, the first byte
of the message is the register, not the device's I²C address. Old address
settings inside steps do not override the shared connection.

## Left-hand tabs

**Sensor Flow block** holds the interfaces and the list of variables: an Input
stores a value in a variable or fires an action as a trigger; an Output exposes a
variable on the canvas. Canvas blocks prepare the required type. The byte format
of the input can still be configured in the details. Encoder and Decoder are no
longer available as interfaces; data from older drivers stays compatible.
Variables can be dragged into messages or referenced with `$name`. Shared
interfaces are compiled together with the actions that use them; internal
variables with numeric or HEX initial values and `$name` references are still
supported.

**Sensor actions** holds the list of named actions. **+ Action** creates an
empty action; the "Add a step to…" library inserts reads, writes and waits into
the selected action only. Rename, duplicate and delete are available in the list.
Actions are exposed on the canvas automatically, with no separate options panel.
The sensor generates a single initial block: each instance picks one action, one
input and one output, sharing a single physical instance of the device.

Open tabs keep the height of their content and the side columns scroll
independently, so interfaces, steps and libraries stay reachable. Steps can also
be selected under the action in the left column. The right-hand panels use the
same visual hierarchy as the left-hand ones.

At the top centre the editor shows the diagram of the selected action or
initialisation. When editing "Sensor Flow block", it is replaced by a schematic
preview of the pins. The configuration of the selected interface or step appears
below, in the same central column. The right column only holds the list of
internal variables, where they can be created and edited.

The timing chart stays at the top while sequences are edited. Each byte has a
minimum width; horizontal scrolling and zoom keep long messages readable. Titles
show address, write/read, byte count and the response actually received. START,
STOP, ACK and NACK stay in the bus sequence; the legend and bottom caption were
removed to save space. The chart represents the protocol; it is not a logic
analyser measurement.

**Paste sequence** accepts HEX bytes separated by spaces, commas or semicolons,
or a continuous HEX string. Pasting several bytes into one box replaces the whole
message and creates all the boxes automatically. Pasting one byte or `$variable`
changes only that box. Syntax errors never apply a partial sequence.

## Test and deploy

**Test action** runs the selection; **with Init** runs the initialisation first.
The result, the real RX responses and the decoding appear directly below the steps
of the selected action, with no popup. The chart at the top shows the received
responses. The test applies a temporary configuration and restores the previous
one. A write test needs constant messages, with no unresolved variable references.

With firmware **0.3.6**, Run Deploy:

1. Compiles the complete driver into an installable profile with actions and schema.
2. Installs and verifies the profiles before validating/applying the configuration.
3. Translates activations, timers, parameter wires and outputs into runtime rules
   and links, keeping the connection settings already on the Core.
4. Stores received parameters separately. An activation with missing parameters
   waits, with no partial transactions. With a Run wire, parameters update the
   stored values; without Run, the arrival of the parameters fires the action
   once all required ones are available.
5. Publishes real results for downstream blocks. Published variables can be used
   by other actions of the same sensor.

A profile's identity depends on its logic, not on its name or position. The
editor tracks the profiles it installed on that Core and removes old unused
versions. Profiles are saved in persistent memory and reloaded at boot. The
firmware refuses to remove profiles still referenced by the active configuration.
No external profile is removed because of its name.

## Limits checked before deploy

Messages up to 32 bytes per transaction; reads up to 8 bytes; at most 8 actions
and 8 outputs, 16 compiled operations for initialisation and 16 for all actions
together. The current Core provides 4 declarative instances in total (timers
included), 4 rules, 16 blocks and 24 runtime wires. Operations that cannot be
compiled, unknown inputs and cycles produce an explicit error.

The numeric runtime uses 64-bit integers. Scaling and encoding check overflow,
sign and byte order; multiplier and offset are integers, the divisor is a positive
integer and division truncates toward zero. The editor test can show fractional
decoding; deploy does not provide floating-point arithmetic.

## Tested on the Core

OLED at 0x3C on SDA GPIO38 / SCL GPIO37: the profile produced by the compiler sent
the complete 28-byte sequence with two canvas parameters. Validation, read-back of
the configuration and a new run after reboot all succeeded. The original
configuration was restored and the test profiles removed. A write produces no RX
bytes: an empty response is normal.

Initialisation is a separate tab under "Sensor actions". It is optional and holds
the steps run once when the program starts on the microcontroller. It does not
appear as an action on the canvas; it has its own step library and test.

Next to the address you can see the shared bus speed (100 kHz by default, 400 kHz
optional) and the SDA/SCL pins of the Module Function. Changing the speed updates
the project's physical configuration and marks it to be applied; the SDA/SCL
button opens Module Function to configure and apply the bus. The test uses the
selected speed in the temporary configuration. "8-bit" addresses in datasheets
mean the 7-bit address plus R/W, not a third I²C mode: 0xD0/0xD1 correspond to
0x68, 0x78/0x79 to 0x3C. Pull-ups and filters are not configurable in the current
physical protocol.

## Sensor instances on the canvas

The library exposes one block per sensor. The initial generation creates a single
instance; for other actions or pins, drag the same sensor again. Clicking the
block opens a popup with three choices: action, input, output. Each instance
exposes at most one input and one output. Changing a pin only disconnects the
wires of the pin that is no longer available. Instances share one physical module
and a single initialisation.

The driver preview shows all available pins as external terminals of a schematic
symbol. The canvas symbol shows the selected ones.

An input has two modes:
- **Data → variable**: stores the received value without starting I²C operations.
- **Trigger → action**: fires the action selected in the canvas instance.

The output exposes a variable as data. To acquire data and then start a
transaction, use several instances of the same sensor. Connected parameters are
shared and required: the activation waits until they are available. The generic
"Run action" trigger is available even without an explicit trigger interface.
Internal variables and `$name` references are still available. Old projects keep
their previous blocks; regenerating the driver updates the instances to the new
selection model.

## Variable names and identity

The "Internal variables" column also lists the read buffers found in older
drivers. The name takes a full row. It can be edited freely and is confirmed with
Enter or by leaving the field; empty and duplicate names are flagged. Renaming
keeps the variable ID and updates, in a single edit, every reference in the
initialisation steps, actions, I²C/SPI messages, advanced transactions and
interfaces. Action and pin IDs do not change, so canvas wires keep their identity.
