# @spaghettilab/processing-block-catalog

Authoring catalog of the functional blocks of the Device Processing Graph (S074).

`GET_CATALOG` still only exposes Module Drivers. This package is the host source for
Blocks/Rules/schedules/events until the protocol lists them. The shipped `typeId`s
match the firmware drivers (`spaghetti_blocks/`, Rule `threshold`); they are not
invented UI names.

The AppBlocks library is mapped only where a Spaghetti LAB equivalent exists. The
Features tab is not in this dump and stays `runtime: "feature"`. Unbounded loops,
HTTP/sockets and displays without hardware on the Core stay `out-of-scope` or
`node-red`. Vendor-only blocks are not included in the catalog.
