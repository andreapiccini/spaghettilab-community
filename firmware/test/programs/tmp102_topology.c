/* DRV-01 test/demo fixture. Class ids are opaque to firmware. */
#include "device_registry.h"
#include "hal_types.h"
const DeviceDescription sbb_demo_topology[] = {{.device_id = 7,
                                                .class_id = 1,
                                                .driver_chapter = 1,
                                                .bus = BUS_I2C_USER,
                                                .address = 0x48,
                                                .rows = {0xff, 0xff, 0xff},
                                                .first_topic_network = 0x200,
                                                .topic_count = 1}};
const uint8_t sbb_demo_topology_count = 1;
