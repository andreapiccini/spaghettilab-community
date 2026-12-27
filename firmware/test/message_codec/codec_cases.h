/** Nonzero field fixtures from the protocol table. Backlog: COM-01. */
#pragma once

static void fillCase(sbb_Frame *frame, unsigned tag, unsigned variant)
{
    memset(frame, 0, sizeof *frame);
    frame->which_body = (pb_size_t)tag;
    if (variant == 0)
    {
        switch (tag)
        {
            case 10:
                frame->body.hello.protocol_version = 124;
                break;
            case 11:
                frame->body.info.unique_id = 0x123456789ABCDEULL;
                strcpy(frame->body.info.hardware, "sample");
                strcpy(frame->body.info.firmware_version, "sample");
                frame->body.info.isa_major = 127;
                frame->body.info.isa_minor = 128;
                frame->body.info.api_level = 129;
                frame->body.info.max_package_bytes = 130;
                frame->body.info.max_protothreads = 131;
                frame->body.info.max_topics = 132;
                frame->body.info.protocol_version = 133;
                break;
            case 12:
                frame->body.load_begin.total_size = 124;
                memset(frame->body.load_begin.sha256, 0xA5, sizeof frame->body.load_begin.sha256);
                frame->body.load_begin.isa_major = 126;
                frame->body.load_begin.isa_minor = 127;
                frame->body.load_begin.api_level = 128;
                strcpy(frame->body.load_begin.name, "sample");
                break;
            case 13:
                frame->body.load_chunk.index = 124;
                frame->body.load_chunk.data.size = 4;
                memcpy(frame->body.load_chunk.data.bytes, "A\0BC", 4);
                frame->body.load_chunk.crc32 = 126;
                break;
            case 14:
                break;
            case 15:
                frame->body.ack.next_index = 124;
                break;
            case 16:
                frame->body.result.ok = true;
                frame->body.result.error = 125;
                frame->body.result.position = 126;
                strcpy(frame->body.result.detail, "sample");
                break;
            case 17:
                break;
            case 18:
                break;
            case 19:
                frame->body.delete.confirm = true;
                break;
            case 20:
                frame->body.status.program_state = 124;
                frame->body.status.board_mode = 125;
                frame->body.status.running_count = 1;
                frame->body.status.running[0] = 126;
                frame->body.status.cpu_load = 1.25f;
                frame->body.status.slowest_turn_us = 128;
                break;
            case 21:
                frame->body.topology.version = 124;
                frame->body.topology.boards_count = 1;
                frame->body.topology.boards[0].unique_id = 0x123456789ABCDEULL;
                strcpy(frame->body.topology.boards[0].name, "sample");
                frame->body.topology.devices_count = 1;
                frame->body.topology.devices[0].device_id = 124;
                frame->body.topology.devices[0].class_id = 125;
                frame->body.topology.devices[0].board = 0x123456789ABCDEULL;
                frame->body.topology.devices[0].driver_chapter = 127;
                frame->body.topology.devices[0].bus = 128;
                frame->body.topology.devices[0].address = 129;
                frame->body.topology.devices[0].rows_count = 1;
                frame->body.topology.devices[0].rows[0] = 130;
                frame->body.topology.devices[0].topics_count = 1;
                frame->body.topology.devices[0].topics[0] = 131;
                frame->body.topology.shared_count = 1;
                frame->body.topology.shared[0].network = 124;
                frame->body.topology.shared[0].owner_board = 0x123456789ABCDEULL;
                frame->body.topology.shared[0].subscribers_count = 1;
                frame->body.topology.shared[0].subscribers[0] = 0x123456789ABCDEULL;
                frame->body.topology.shared[0].can_channel = 127;
                break;
            case 22:
                frame->body.topology_diff.missing_count = 1;
                frame->body.topology_diff.missing[0] = 0x123456789ABCDEULL;
                frame->body.topology_diff.incompatible_count = 1;
                frame->body.topology_diff.incompatible[0] = 0x123456789ABCDEULL;
                frame->body.topology_diff.extra_count = 1;
                frame->body.topology_diff.extra[0] = 0x123456789ABCDEULL;
                break;
            case 23:
                frame->body.set_rows.rows_count = 1;
                frame->body.set_rows.rows[0].row = 124;
                frame->body.set_rows.rows[0].mode = 125;
                break;
            case 24:
                break;
            case 25:
                frame->body.rows_state.rows_count = 1;
                frame->body.rows_state.rows[0].row = 124;
                frame->body.rows_state.rows[0].mode = 125;
                frame->body.rows_state.rows[0].state = 126;
                frame->body.rows_state.rows[0].net = 127;
                frame->body.rows_state.rows[0].last_error = 128;
                frame->body.rows_state.rows[0].volts = 1.25f;
                break;
            case 26:
                frame->body.fault.code = 124;
                frame->body.fault.rows = 125;
                frame->body.fault.current_ma = -12345;
                break;
            case 27:
                frame->body.subscribe.network = 124;
                frame->body.subscribe.max_rate_hz = 125;
                frame->body.subscribe.deadband = 1.25f;
                frame->body.subscribe.threshold = 1.25f;
                frame->body.subscribe.unsubscribe = true;
                break;
            case 28:
                frame->body.values.items_count = 1;
                frame->body.values.items[0].network = 124;
                frame->body.values.items[0].which_data = 2;
                frame->body.values.items[0].data.int_value = -12345;
                frame->body.values.items[0].time_us = 0x123456789ABCDEULL;
                frame->body.values.items[0].quality = 129;
                break;
            case 29:
                frame->body.event.network = 124;
                frame->body.event.which_data = 2;
                frame->body.event.data.int_value = -12345;
                frame->body.event.time_us = 0x123456789ABCDEULL;
                frame->body.event.quality = 129;
                break;
            case 30:
                frame->body.write.network = 124;
                frame->body.write.which_data = 2;
                frame->body.write.data.int_value = -12345;
                break;
            case 31:
                frame->body.emit.network = 124;
                frame->body.emit.which_data = 2;
                frame->body.emit.data.int_value = -12345;
                break;
            case 32:
                frame->body.capture.rows = 124;
                frame->body.capture.analog = true;
                frame->body.capture.rate_hz = 126;
                frame->body.capture.duration_ms = 127;
                frame->body.capture.trigger_row = 128;
                frame->body.capture.trigger_kind = 129;
                frame->body.capture.trigger_level = 1.25f;
                frame->body.capture.pre_percent = 131;
                break;
            case 33:
                frame->body.samples.capture_id = 124;
                frame->body.samples.index = 125;
                frame->body.samples.last = true;
                frame->body.samples.data.size = 4;
                memcpy(frame->body.samples.data.bytes, "A\0BC", 4);
                frame->body.samples.trigger_sample = 128;
                break;
            case 34:
                frame->body.log.records.size = 4;
                memcpy(frame->body.log.records.bytes, "A\0BC", 4);
                frame->body.log.lost = 125;
                break;
            case 35:
                frame->body.set_log_levels.levels.size = 4;
                memcpy(frame->body.set_log_levels.levels.bytes, "A\0BC", 4);
                break;
            case 36:
                break;
            case 37:
                frame->body.black_box.records.size = 4;
                memcpy(frame->body.black_box.records.bytes, "A\0BC", 4);
                frame->body.black_box.reset_reason = 125;
                frame->body.black_box.boot_count = 126;
                break;
            case 38:
                frame->body.breakpoint.protothread = 124;
                frame->body.breakpoint.position = 125;
                frame->body.breakpoint.condition.size = 4;
                memcpy(frame->body.breakpoint.condition.bytes, "A\0BC", 4);
                frame->body.breakpoint.count = 127;
                frame->body.breakpoint.log_only = true;
                break;
            case 39:
                frame->body.remove_breakpoint.id = 124;
                break;
            case 40:
                frame->body.watchpoint.network = 124;
                frame->body.watchpoint.compare = 125;
                frame->body.watchpoint.value = 1.25f;
                frame->body.watchpoint.action = 127;
                frame->body.watchpoint.has_capture = true;
                frame->body.watchpoint.capture.rows = 124;
                frame->body.watchpoint.capture.analog = true;
                frame->body.watchpoint.capture.rate_hz = 126;
                frame->body.watchpoint.capture.duration_ms = 127;
                frame->body.watchpoint.capture.trigger_row = 128;
                frame->body.watchpoint.capture.trigger_kind = 129;
                frame->body.watchpoint.capture.trigger_level = 1.25f;
                frame->body.watchpoint.capture.pre_percent = 131;
                break;
            case 41:
                frame->body.step.protothread = 124;
                break;
            case 42:
                frame->body.resume.protothread = 124;
                break;
            case 43:
                frame->body.pause.protothread = 124;
                break;
            case 44:
                frame->body.stopped_at.protothread = 124;
                frame->body.stopped_at.position = 125;
                frame->body.stopped_at.reason = 126;
                break;
            case 45:
                frame->body.read_variables.protothread = 124;
                break;
            case 46:
                frame->body.variables.stack_count = 1;
                frame->body.variables.stack[0] = 124;
                frame->body.variables.locals_count = 1;
                frame->body.variables.locals[0] = 125;
                frame->body.variables.globals_count = 1;
                frame->body.variables.globals[0] = 126;
                break;
            case 47:
                frame->body.read_setting.key = 124;
                frame->body.read_setting.value.size = 4;
                memcpy(frame->body.read_setting.value.bytes, "A\0BC", 4);
                break;
            case 48:
                frame->body.write_setting.key = 124;
                frame->body.write_setting.value.size = 4;
                memcpy(frame->body.write_setting.value.bytes, "A\0BC", 4);
                break;
            case 49:
                frame->body.factory_reset.confirm = true;
                break;
            case 50:
                frame->body.firmware_begin.total_size = 124;
                memset(frame->body.firmware_begin.sha256,
                       0xA5,
                       sizeof frame->body.firmware_begin.sha256);
                strcpy(frame->body.firmware_begin.hardware, "sample");
                strcpy(frame->body.firmware_begin.version, "sample");
                break;
            case 51:
                frame->body.firmware_chunk.index = 124;
                frame->body.firmware_chunk.data.size = 4;
                memcpy(frame->body.firmware_chunk.data.bytes, "A\0BC", 4);
                frame->body.firmware_chunk.crc32 = 126;
                break;
            case 52:
                break;
            case 53:
                break;
            case 54:
                frame->body.pong.time_us = 0x123456789ABCDEULL;
                break;
            case 55:
                frame->body.power.vport_v = 1.25f;
                frame->body.power.vport_a = 1.25f;
                frame->body.power.source = 126;
                frame->body.power.enabled = true;
                frame->body.power.user_limit_ma = 128;
                frame->body.power.fixed_limit_ma = 129;
                break;
            case 56:
                frame->body.restart.safe_mode = true;
                break;
            case 57:
                break;
            case 58:
                frame->body.board_list.boards_count = 1;
                frame->body.board_list.boards[0].unique_id = 0x123456789ABCDEULL;
                frame->body.board_list.boards[0].node = 125;
                strcpy(frame->body.board_list.boards[0].name, "sample");
                strcpy(frame->body.board_list.boards[0].firmware, "sample");
                frame->body.board_list.boards[0].isa_major = 128;
                frame->body.board_list.boards[0].isa_minor = 129;
                frame->body.board_list.boards[0].api_level = 130;
                frame->body.board_list.boards[0].state = 131;
                frame->body.board_list.boards[0].quota_ma = 132;
                break;
            case 59:
                frame->body.error.code = 124;
                strcpy(frame->body.error.text, "sample");
                break;
            case 60:
                frame->body.recorder.networks_count = 1;
                frame->body.recorder.networks[0] = 124;
                frame->body.recorder.duration_s = 125;
                frame->body.recorder.start = true;
                break;
            case 61:
                frame->body.read_recorder.from_index = 124;
                break;
            case 62:
                frame->body.exit_safe_mode.confirm = true;
                break;
            default:
                break;
        }
    }
    else if (variant == 1)
    {
        switch (tag)
        {
            case 10:
                frame->body.hello.protocol_version = 124;
                break;
            case 11:
                frame->body.info.unique_id = 0x123456789ABCDEULL;
                strcpy(frame->body.info.hardware, "sample");
                strcpy(frame->body.info.firmware_version, "sample");
                frame->body.info.isa_major = 127;
                frame->body.info.isa_minor = 128;
                frame->body.info.api_level = 129;
                frame->body.info.max_package_bytes = 130;
                frame->body.info.max_protothreads = 131;
                frame->body.info.max_topics = 132;
                frame->body.info.protocol_version = 133;
                break;
            case 12:
                frame->body.load_begin.total_size = 124;
                memset(frame->body.load_begin.sha256, 0xA5, sizeof frame->body.load_begin.sha256);
                frame->body.load_begin.isa_major = 126;
                frame->body.load_begin.isa_minor = 127;
                frame->body.load_begin.api_level = 128;
                strcpy(frame->body.load_begin.name, "sample");
                break;
            case 13:
                frame->body.load_chunk.index = 124;
                frame->body.load_chunk.data.size = 4;
                memcpy(frame->body.load_chunk.data.bytes, "A\0BC", 4);
                frame->body.load_chunk.crc32 = 126;
                break;
            case 14:
                break;
            case 15:
                frame->body.ack.next_index = 124;
                break;
            case 16:
                frame->body.result.ok = true;
                frame->body.result.error = 125;
                frame->body.result.position = 126;
                strcpy(frame->body.result.detail, "sample");
                break;
            case 17:
                break;
            case 18:
                break;
            case 19:
                frame->body.delete.confirm = true;
                break;
            case 20:
                frame->body.status.program_state = 124;
                frame->body.status.board_mode = 125;
                frame->body.status.running_count = 1;
                frame->body.status.running[0] = 126;
                frame->body.status.cpu_load = 1.25f;
                frame->body.status.slowest_turn_us = 128;
                break;
            case 21:
                frame->body.topology.version = 124;
                frame->body.topology.boards_count = 1;
                frame->body.topology.boards[0].unique_id = 0x123456789ABCDEULL;
                strcpy(frame->body.topology.boards[0].name, "sample");
                frame->body.topology.devices_count = 1;
                frame->body.topology.devices[0].device_id = 124;
                frame->body.topology.devices[0].class_id = 125;
                frame->body.topology.devices[0].board = 0x123456789ABCDEULL;
                frame->body.topology.devices[0].driver_chapter = 127;
                frame->body.topology.devices[0].bus = 128;
                frame->body.topology.devices[0].address = 129;
                frame->body.topology.devices[0].rows_count = 1;
                frame->body.topology.devices[0].rows[0] = 130;
                frame->body.topology.devices[0].topics_count = 1;
                frame->body.topology.devices[0].topics[0] = 131;
                frame->body.topology.shared_count = 1;
                frame->body.topology.shared[0].network = 124;
                frame->body.topology.shared[0].owner_board = 0x123456789ABCDEULL;
                frame->body.topology.shared[0].subscribers_count = 1;
                frame->body.topology.shared[0].subscribers[0] = 0x123456789ABCDEULL;
                frame->body.topology.shared[0].can_channel = 127;
                break;
            case 22:
                frame->body.topology_diff.missing_count = 1;
                frame->body.topology_diff.missing[0] = 0x123456789ABCDEULL;
                frame->body.topology_diff.incompatible_count = 1;
                frame->body.topology_diff.incompatible[0] = 0x123456789ABCDEULL;
                frame->body.topology_diff.extra_count = 1;
                frame->body.topology_diff.extra[0] = 0x123456789ABCDEULL;
                break;
            case 23:
                frame->body.set_rows.rows_count = 1;
                frame->body.set_rows.rows[0].row = 124;
                frame->body.set_rows.rows[0].mode = 125;
                break;
            case 24:
                break;
            case 25:
                frame->body.rows_state.rows_count = 1;
                frame->body.rows_state.rows[0].row = 124;
                frame->body.rows_state.rows[0].mode = 125;
                frame->body.rows_state.rows[0].state = 126;
                frame->body.rows_state.rows[0].net = 127;
                frame->body.rows_state.rows[0].last_error = 128;
                frame->body.rows_state.rows[0].volts = 1.25f;
                break;
            case 26:
                frame->body.fault.code = 124;
                frame->body.fault.rows = 125;
                frame->body.fault.current_ma = -12345;
                break;
            case 27:
                frame->body.subscribe.network = 124;
                frame->body.subscribe.max_rate_hz = 125;
                frame->body.subscribe.deadband = 1.25f;
                frame->body.subscribe.threshold = 1.25f;
                frame->body.subscribe.unsubscribe = true;
                break;
            case 28:
                frame->body.values.items_count = 1;
                frame->body.values.items[0].network = 124;
                frame->body.values.items[0].which_data = 3;
                frame->body.values.items[0].data.real_value = 1.25f;
                frame->body.values.items[0].time_us = 0x123456789ABCDEULL;
                frame->body.values.items[0].quality = 129;
                break;
            case 29:
                frame->body.event.network = 124;
                frame->body.event.which_data = 3;
                frame->body.event.data.real_value = 1.25f;
                frame->body.event.time_us = 0x123456789ABCDEULL;
                frame->body.event.quality = 129;
                break;
            case 30:
                frame->body.write.network = 124;
                frame->body.write.which_data = 3;
                frame->body.write.data.real_value = 1.25f;
                break;
            case 31:
                frame->body.emit.network = 124;
                frame->body.emit.which_data = 3;
                frame->body.emit.data.real_value = 1.25f;
                break;
            case 32:
                frame->body.capture.rows = 124;
                frame->body.capture.analog = true;
                frame->body.capture.rate_hz = 126;
                frame->body.capture.duration_ms = 127;
                frame->body.capture.trigger_row = 128;
                frame->body.capture.trigger_kind = 129;
                frame->body.capture.trigger_level = 1.25f;
                frame->body.capture.pre_percent = 131;
                break;
            case 33:
                frame->body.samples.capture_id = 124;
                frame->body.samples.index = 125;
                frame->body.samples.last = true;
                frame->body.samples.data.size = 4;
                memcpy(frame->body.samples.data.bytes, "A\0BC", 4);
                frame->body.samples.trigger_sample = 128;
                break;
            case 34:
                frame->body.log.records.size = 4;
                memcpy(frame->body.log.records.bytes, "A\0BC", 4);
                frame->body.log.lost = 125;
                break;
            case 35:
                frame->body.set_log_levels.levels.size = 4;
                memcpy(frame->body.set_log_levels.levels.bytes, "A\0BC", 4);
                break;
            case 36:
                break;
            case 37:
                frame->body.black_box.records.size = 4;
                memcpy(frame->body.black_box.records.bytes, "A\0BC", 4);
                frame->body.black_box.reset_reason = 125;
                frame->body.black_box.boot_count = 126;
                break;
            case 38:
                frame->body.breakpoint.protothread = 124;
                frame->body.breakpoint.position = 125;
                frame->body.breakpoint.condition.size = 4;
                memcpy(frame->body.breakpoint.condition.bytes, "A\0BC", 4);
                frame->body.breakpoint.count = 127;
                frame->body.breakpoint.log_only = true;
                break;
            case 39:
                frame->body.remove_breakpoint.id = 124;
                break;
            case 40:
                frame->body.watchpoint.network = 124;
                frame->body.watchpoint.compare = 125;
                frame->body.watchpoint.value = 1.25f;
                frame->body.watchpoint.action = 127;
                frame->body.watchpoint.has_capture = true;
                frame->body.watchpoint.capture.rows = 124;
                frame->body.watchpoint.capture.analog = true;
                frame->body.watchpoint.capture.rate_hz = 126;
                frame->body.watchpoint.capture.duration_ms = 127;
                frame->body.watchpoint.capture.trigger_row = 128;
                frame->body.watchpoint.capture.trigger_kind = 129;
                frame->body.watchpoint.capture.trigger_level = 1.25f;
                frame->body.watchpoint.capture.pre_percent = 131;
                break;
            case 41:
                frame->body.step.protothread = 124;
                break;
            case 42:
                frame->body.resume.protothread = 124;
                break;
            case 43:
                frame->body.pause.protothread = 124;
                break;
            case 44:
                frame->body.stopped_at.protothread = 124;
                frame->body.stopped_at.position = 125;
                frame->body.stopped_at.reason = 126;
                break;
            case 45:
                frame->body.read_variables.protothread = 124;
                break;
            case 46:
                frame->body.variables.stack_count = 1;
                frame->body.variables.stack[0] = 124;
                frame->body.variables.locals_count = 1;
                frame->body.variables.locals[0] = 125;
                frame->body.variables.globals_count = 1;
                frame->body.variables.globals[0] = 126;
                break;
            case 47:
                frame->body.read_setting.key = 124;
                frame->body.read_setting.value.size = 4;
                memcpy(frame->body.read_setting.value.bytes, "A\0BC", 4);
                break;
            case 48:
                frame->body.write_setting.key = 124;
                frame->body.write_setting.value.size = 4;
                memcpy(frame->body.write_setting.value.bytes, "A\0BC", 4);
                break;
            case 49:
                frame->body.factory_reset.confirm = true;
                break;
            case 50:
                frame->body.firmware_begin.total_size = 124;
                memset(frame->body.firmware_begin.sha256,
                       0xA5,
                       sizeof frame->body.firmware_begin.sha256);
                strcpy(frame->body.firmware_begin.hardware, "sample");
                strcpy(frame->body.firmware_begin.version, "sample");
                break;
            case 51:
                frame->body.firmware_chunk.index = 124;
                frame->body.firmware_chunk.data.size = 4;
                memcpy(frame->body.firmware_chunk.data.bytes, "A\0BC", 4);
                frame->body.firmware_chunk.crc32 = 126;
                break;
            case 52:
                break;
            case 53:
                break;
            case 54:
                frame->body.pong.time_us = 0x123456789ABCDEULL;
                break;
            case 55:
                frame->body.power.vport_v = 1.25f;
                frame->body.power.vport_a = 1.25f;
                frame->body.power.source = 126;
                frame->body.power.enabled = true;
                frame->body.power.user_limit_ma = 128;
                frame->body.power.fixed_limit_ma = 129;
                break;
            case 56:
                frame->body.restart.safe_mode = true;
                break;
            case 57:
                break;
            case 58:
                frame->body.board_list.boards_count = 1;
                frame->body.board_list.boards[0].unique_id = 0x123456789ABCDEULL;
                frame->body.board_list.boards[0].node = 125;
                strcpy(frame->body.board_list.boards[0].name, "sample");
                strcpy(frame->body.board_list.boards[0].firmware, "sample");
                frame->body.board_list.boards[0].isa_major = 128;
                frame->body.board_list.boards[0].isa_minor = 129;
                frame->body.board_list.boards[0].api_level = 130;
                frame->body.board_list.boards[0].state = 131;
                frame->body.board_list.boards[0].quota_ma = 132;
                break;
            case 59:
                frame->body.error.code = 124;
                strcpy(frame->body.error.text, "sample");
                break;
            case 60:
                frame->body.recorder.networks_count = 1;
                frame->body.recorder.networks[0] = 124;
                frame->body.recorder.duration_s = 125;
                frame->body.recorder.start = true;
                break;
            case 61:
                frame->body.read_recorder.from_index = 124;
                break;
            case 62:
                frame->body.exit_safe_mode.confirm = true;
                break;
            default:
                break;
        }
    }
    else if (variant == 2)
    {
        switch (tag)
        {
            case 10:
                frame->body.hello.protocol_version = 124;
                break;
            case 11:
                frame->body.info.unique_id = 0x123456789ABCDEULL;
                strcpy(frame->body.info.hardware, "sample");
                strcpy(frame->body.info.firmware_version, "sample");
                frame->body.info.isa_major = 127;
                frame->body.info.isa_minor = 128;
                frame->body.info.api_level = 129;
                frame->body.info.max_package_bytes = 130;
                frame->body.info.max_protothreads = 131;
                frame->body.info.max_topics = 132;
                frame->body.info.protocol_version = 133;
                break;
            case 12:
                frame->body.load_begin.total_size = 124;
                memset(frame->body.load_begin.sha256, 0xA5, sizeof frame->body.load_begin.sha256);
                frame->body.load_begin.isa_major = 126;
                frame->body.load_begin.isa_minor = 127;
                frame->body.load_begin.api_level = 128;
                strcpy(frame->body.load_begin.name, "sample");
                break;
            case 13:
                frame->body.load_chunk.index = 124;
                frame->body.load_chunk.data.size = 4;
                memcpy(frame->body.load_chunk.data.bytes, "A\0BC", 4);
                frame->body.load_chunk.crc32 = 126;
                break;
            case 14:
                break;
            case 15:
                frame->body.ack.next_index = 124;
                break;
            case 16:
                frame->body.result.ok = true;
                frame->body.result.error = 125;
                frame->body.result.position = 126;
                strcpy(frame->body.result.detail, "sample");
                break;
            case 17:
                break;
            case 18:
                break;
            case 19:
                frame->body.delete.confirm = true;
                break;
            case 20:
                frame->body.status.program_state = 124;
                frame->body.status.board_mode = 125;
                frame->body.status.running_count = 1;
                frame->body.status.running[0] = 126;
                frame->body.status.cpu_load = 1.25f;
                frame->body.status.slowest_turn_us = 128;
                break;
            case 21:
                frame->body.topology.version = 124;
                frame->body.topology.boards_count = 1;
                frame->body.topology.boards[0].unique_id = 0x123456789ABCDEULL;
                strcpy(frame->body.topology.boards[0].name, "sample");
                frame->body.topology.devices_count = 1;
                frame->body.topology.devices[0].device_id = 124;
                frame->body.topology.devices[0].class_id = 125;
                frame->body.topology.devices[0].board = 0x123456789ABCDEULL;
                frame->body.topology.devices[0].driver_chapter = 127;
                frame->body.topology.devices[0].bus = 128;
                frame->body.topology.devices[0].address = 129;
                frame->body.topology.devices[0].rows_count = 1;
                frame->body.topology.devices[0].rows[0] = 130;
                frame->body.topology.devices[0].topics_count = 1;
                frame->body.topology.devices[0].topics[0] = 131;
                frame->body.topology.shared_count = 1;
                frame->body.topology.shared[0].network = 124;
                frame->body.topology.shared[0].owner_board = 0x123456789ABCDEULL;
                frame->body.topology.shared[0].subscribers_count = 1;
                frame->body.topology.shared[0].subscribers[0] = 0x123456789ABCDEULL;
                frame->body.topology.shared[0].can_channel = 127;
                break;
            case 22:
                frame->body.topology_diff.missing_count = 1;
                frame->body.topology_diff.missing[0] = 0x123456789ABCDEULL;
                frame->body.topology_diff.incompatible_count = 1;
                frame->body.topology_diff.incompatible[0] = 0x123456789ABCDEULL;
                frame->body.topology_diff.extra_count = 1;
                frame->body.topology_diff.extra[0] = 0x123456789ABCDEULL;
                break;
            case 23:
                frame->body.set_rows.rows_count = 1;
                frame->body.set_rows.rows[0].row = 124;
                frame->body.set_rows.rows[0].mode = 125;
                break;
            case 24:
                break;
            case 25:
                frame->body.rows_state.rows_count = 1;
                frame->body.rows_state.rows[0].row = 124;
                frame->body.rows_state.rows[0].mode = 125;
                frame->body.rows_state.rows[0].state = 126;
                frame->body.rows_state.rows[0].net = 127;
                frame->body.rows_state.rows[0].last_error = 128;
                frame->body.rows_state.rows[0].volts = 1.25f;
                break;
            case 26:
                frame->body.fault.code = 124;
                frame->body.fault.rows = 125;
                frame->body.fault.current_ma = -12345;
                break;
            case 27:
                frame->body.subscribe.network = 124;
                frame->body.subscribe.max_rate_hz = 125;
                frame->body.subscribe.deadband = 1.25f;
                frame->body.subscribe.threshold = 1.25f;
                frame->body.subscribe.unsubscribe = true;
                break;
            case 28:
                frame->body.values.items_count = 1;
                frame->body.values.items[0].network = 124;
                frame->body.values.items[0].which_data = 4;
                frame->body.values.items[0].data.bytes_value.size = 4;
                memcpy(frame->body.values.items[0].data.bytes_value.bytes, "A\0BC", 4);
                frame->body.values.items[0].time_us = 0x123456789ABCDEULL;
                frame->body.values.items[0].quality = 129;
                break;
            case 29:
                frame->body.event.network = 124;
                frame->body.event.which_data = 4;
                frame->body.event.data.bytes_value.size = 4;
                memcpy(frame->body.event.data.bytes_value.bytes, "A\0BC", 4);
                frame->body.event.time_us = 0x123456789ABCDEULL;
                frame->body.event.quality = 129;
                break;
            case 30:
                frame->body.write.network = 124;
                frame->body.write.which_data = 4;
                frame->body.write.data.bytes_value.size = 4;
                memcpy(frame->body.write.data.bytes_value.bytes, "A\0BC", 4);
                break;
            case 31:
                frame->body.emit.network = 124;
                frame->body.emit.which_data = 4;
                frame->body.emit.data.bytes_value.size = 4;
                memcpy(frame->body.emit.data.bytes_value.bytes, "A\0BC", 4);
                break;
            case 32:
                frame->body.capture.rows = 124;
                frame->body.capture.analog = true;
                frame->body.capture.rate_hz = 126;
                frame->body.capture.duration_ms = 127;
                frame->body.capture.trigger_row = 128;
                frame->body.capture.trigger_kind = 129;
                frame->body.capture.trigger_level = 1.25f;
                frame->body.capture.pre_percent = 131;
                break;
            case 33:
                frame->body.samples.capture_id = 124;
                frame->body.samples.index = 125;
                frame->body.samples.last = true;
                frame->body.samples.data.size = 4;
                memcpy(frame->body.samples.data.bytes, "A\0BC", 4);
                frame->body.samples.trigger_sample = 128;
                break;
            case 34:
                frame->body.log.records.size = 4;
                memcpy(frame->body.log.records.bytes, "A\0BC", 4);
                frame->body.log.lost = 125;
                break;
            case 35:
                frame->body.set_log_levels.levels.size = 4;
                memcpy(frame->body.set_log_levels.levels.bytes, "A\0BC", 4);
                break;
            case 36:
                break;
            case 37:
                frame->body.black_box.records.size = 4;
                memcpy(frame->body.black_box.records.bytes, "A\0BC", 4);
                frame->body.black_box.reset_reason = 125;
                frame->body.black_box.boot_count = 126;
                break;
            case 38:
                frame->body.breakpoint.protothread = 124;
                frame->body.breakpoint.position = 125;
                frame->body.breakpoint.condition.size = 4;
                memcpy(frame->body.breakpoint.condition.bytes, "A\0BC", 4);
                frame->body.breakpoint.count = 127;
                frame->body.breakpoint.log_only = true;
                break;
            case 39:
                frame->body.remove_breakpoint.id = 124;
                break;
            case 40:
                frame->body.watchpoint.network = 124;
                frame->body.watchpoint.compare = 125;
                frame->body.watchpoint.value = 1.25f;
                frame->body.watchpoint.action = 127;
                frame->body.watchpoint.has_capture = true;
                frame->body.watchpoint.capture.rows = 124;
                frame->body.watchpoint.capture.analog = true;
                frame->body.watchpoint.capture.rate_hz = 126;
                frame->body.watchpoint.capture.duration_ms = 127;
                frame->body.watchpoint.capture.trigger_row = 128;
                frame->body.watchpoint.capture.trigger_kind = 129;
                frame->body.watchpoint.capture.trigger_level = 1.25f;
                frame->body.watchpoint.capture.pre_percent = 131;
                break;
            case 41:
                frame->body.step.protothread = 124;
                break;
            case 42:
                frame->body.resume.protothread = 124;
                break;
            case 43:
                frame->body.pause.protothread = 124;
                break;
            case 44:
                frame->body.stopped_at.protothread = 124;
                frame->body.stopped_at.position = 125;
                frame->body.stopped_at.reason = 126;
                break;
            case 45:
                frame->body.read_variables.protothread = 124;
                break;
            case 46:
                frame->body.variables.stack_count = 1;
                frame->body.variables.stack[0] = 124;
                frame->body.variables.locals_count = 1;
                frame->body.variables.locals[0] = 125;
                frame->body.variables.globals_count = 1;
                frame->body.variables.globals[0] = 126;
                break;
            case 47:
                frame->body.read_setting.key = 124;
                frame->body.read_setting.value.size = 4;
                memcpy(frame->body.read_setting.value.bytes, "A\0BC", 4);
                break;
            case 48:
                frame->body.write_setting.key = 124;
                frame->body.write_setting.value.size = 4;
                memcpy(frame->body.write_setting.value.bytes, "A\0BC", 4);
                break;
            case 49:
                frame->body.factory_reset.confirm = true;
                break;
            case 50:
                frame->body.firmware_begin.total_size = 124;
                memset(frame->body.firmware_begin.sha256,
                       0xA5,
                       sizeof frame->body.firmware_begin.sha256);
                strcpy(frame->body.firmware_begin.hardware, "sample");
                strcpy(frame->body.firmware_begin.version, "sample");
                break;
            case 51:
                frame->body.firmware_chunk.index = 124;
                frame->body.firmware_chunk.data.size = 4;
                memcpy(frame->body.firmware_chunk.data.bytes, "A\0BC", 4);
                frame->body.firmware_chunk.crc32 = 126;
                break;
            case 52:
                break;
            case 53:
                break;
            case 54:
                frame->body.pong.time_us = 0x123456789ABCDEULL;
                break;
            case 55:
                frame->body.power.vport_v = 1.25f;
                frame->body.power.vport_a = 1.25f;
                frame->body.power.source = 126;
                frame->body.power.enabled = true;
                frame->body.power.user_limit_ma = 128;
                frame->body.power.fixed_limit_ma = 129;
                break;
            case 56:
                frame->body.restart.safe_mode = true;
                break;
            case 57:
                break;
            case 58:
                frame->body.board_list.boards_count = 1;
                frame->body.board_list.boards[0].unique_id = 0x123456789ABCDEULL;
                frame->body.board_list.boards[0].node = 125;
                strcpy(frame->body.board_list.boards[0].name, "sample");
                strcpy(frame->body.board_list.boards[0].firmware, "sample");
                frame->body.board_list.boards[0].isa_major = 128;
                frame->body.board_list.boards[0].isa_minor = 129;
                frame->body.board_list.boards[0].api_level = 130;
                frame->body.board_list.boards[0].state = 131;
                frame->body.board_list.boards[0].quota_ma = 132;
                break;
            case 59:
                frame->body.error.code = 124;
                strcpy(frame->body.error.text, "sample");
                break;
            case 60:
                frame->body.recorder.networks_count = 1;
                frame->body.recorder.networks[0] = 124;
                frame->body.recorder.duration_s = 125;
                frame->body.recorder.start = true;
                break;
            case 61:
                frame->body.read_recorder.from_index = 124;
                break;
            case 62:
                frame->body.exit_safe_mode.confirm = true;
                break;
            default:
                break;
        }
    }
}

static void assertCase(const sbb_Frame *expected, const sbb_Frame *actual, unsigned tag,
                       unsigned variant)
{
    if (variant == 0)
    {
        switch (tag)
        {
            case 10:
                TEST_ASSERT_EQUAL(expected->body.hello.protocol_version,
                                  actual->body.hello.protocol_version);
                break;
            case 11:
                TEST_ASSERT_EQUAL_UINT64(expected->body.info.unique_id,
                                         actual->body.info.unique_id);
                TEST_ASSERT_EQUAL_STRING(expected->body.info.hardware, actual->body.info.hardware);
                TEST_ASSERT_EQUAL_STRING(expected->body.info.firmware_version,
                                         actual->body.info.firmware_version);
                TEST_ASSERT_EQUAL(expected->body.info.isa_major, actual->body.info.isa_major);
                TEST_ASSERT_EQUAL(expected->body.info.isa_minor, actual->body.info.isa_minor);
                TEST_ASSERT_EQUAL(expected->body.info.api_level, actual->body.info.api_level);
                TEST_ASSERT_EQUAL(expected->body.info.max_package_bytes,
                                  actual->body.info.max_package_bytes);
                TEST_ASSERT_EQUAL(expected->body.info.max_protothreads,
                                  actual->body.info.max_protothreads);
                TEST_ASSERT_EQUAL(expected->body.info.max_topics, actual->body.info.max_topics);
                TEST_ASSERT_EQUAL(expected->body.info.protocol_version,
                                  actual->body.info.protocol_version);
                break;
            case 12:
                TEST_ASSERT_EQUAL(expected->body.load_begin.total_size,
                                  actual->body.load_begin.total_size);
                TEST_ASSERT_EQUAL_UINT8_ARRAY(expected->body.load_begin.sha256,
                                              actual->body.load_begin.sha256,
                                              sizeof expected->body.load_begin.sha256);
                TEST_ASSERT_EQUAL(expected->body.load_begin.isa_major,
                                  actual->body.load_begin.isa_major);
                TEST_ASSERT_EQUAL(expected->body.load_begin.isa_minor,
                                  actual->body.load_begin.isa_minor);
                TEST_ASSERT_EQUAL(expected->body.load_begin.api_level,
                                  actual->body.load_begin.api_level);
                TEST_ASSERT_EQUAL_STRING(expected->body.load_begin.name,
                                         actual->body.load_begin.name);
                break;
            case 13:
                TEST_ASSERT_EQUAL(expected->body.load_chunk.index, actual->body.load_chunk.index);
                TEST_ASSERT_EQUAL(expected->body.load_chunk.data.size,
                                  actual->body.load_chunk.data.size);
                TEST_ASSERT_EQUAL_UINT8_ARRAY(expected->body.load_chunk.data.bytes,
                                              actual->body.load_chunk.data.bytes,
                                              expected->body.load_chunk.data.size);
                TEST_ASSERT_EQUAL(expected->body.load_chunk.crc32, actual->body.load_chunk.crc32);
                break;
            case 14:
                break;
            case 15:
                TEST_ASSERT_EQUAL(expected->body.ack.next_index, actual->body.ack.next_index);
                break;
            case 16:
                TEST_ASSERT_EQUAL(expected->body.result.ok, actual->body.result.ok);
                TEST_ASSERT_EQUAL(expected->body.result.error, actual->body.result.error);
                TEST_ASSERT_EQUAL(expected->body.result.position, actual->body.result.position);
                TEST_ASSERT_EQUAL_STRING(expected->body.result.detail, actual->body.result.detail);
                break;
            case 17:
                break;
            case 18:
                break;
            case 19:
                TEST_ASSERT_EQUAL(expected->body.delete.confirm, actual->body.delete.confirm);
                break;
            case 20:
                TEST_ASSERT_EQUAL(expected->body.status.program_state,
                                  actual->body.status.program_state);
                TEST_ASSERT_EQUAL(expected->body.status.board_mode, actual->body.status.board_mode);
                TEST_ASSERT_EQUAL(expected->body.status.running_count,
                                  actual->body.status.running_count);
                TEST_ASSERT_EQUAL(expected->body.status.running[0], actual->body.status.running[0]);
                TEST_ASSERT_EQUAL_FLOAT(expected->body.status.cpu_load,
                                        actual->body.status.cpu_load);
                TEST_ASSERT_EQUAL(expected->body.status.slowest_turn_us,
                                  actual->body.status.slowest_turn_us);
                break;
            case 21:
                TEST_ASSERT_EQUAL(expected->body.topology.version, actual->body.topology.version);
                TEST_ASSERT_EQUAL(expected->body.topology.boards_count,
                                  actual->body.topology.boards_count);
                TEST_ASSERT_EQUAL_UINT64(expected->body.topology.boards[0].unique_id,
                                         actual->body.topology.boards[0].unique_id);
                TEST_ASSERT_EQUAL_STRING(expected->body.topology.boards[0].name,
                                         actual->body.topology.boards[0].name);
                TEST_ASSERT_EQUAL(expected->body.topology.devices_count,
                                  actual->body.topology.devices_count);
                TEST_ASSERT_EQUAL(expected->body.topology.devices[0].device_id,
                                  actual->body.topology.devices[0].device_id);
                TEST_ASSERT_EQUAL(expected->body.topology.devices[0].class_id,
                                  actual->body.topology.devices[0].class_id);
                TEST_ASSERT_EQUAL_UINT64(expected->body.topology.devices[0].board,
                                         actual->body.topology.devices[0].board);
                TEST_ASSERT_EQUAL(expected->body.topology.devices[0].driver_chapter,
                                  actual->body.topology.devices[0].driver_chapter);
                TEST_ASSERT_EQUAL(expected->body.topology.devices[0].bus,
                                  actual->body.topology.devices[0].bus);
                TEST_ASSERT_EQUAL(expected->body.topology.devices[0].address,
                                  actual->body.topology.devices[0].address);
                TEST_ASSERT_EQUAL(expected->body.topology.devices[0].rows_count,
                                  actual->body.topology.devices[0].rows_count);
                TEST_ASSERT_EQUAL(expected->body.topology.devices[0].rows[0],
                                  actual->body.topology.devices[0].rows[0]);
                TEST_ASSERT_EQUAL(expected->body.topology.devices[0].topics_count,
                                  actual->body.topology.devices[0].topics_count);
                TEST_ASSERT_EQUAL(expected->body.topology.devices[0].topics[0],
                                  actual->body.topology.devices[0].topics[0]);
                TEST_ASSERT_EQUAL(expected->body.topology.shared_count,
                                  actual->body.topology.shared_count);
                TEST_ASSERT_EQUAL(expected->body.topology.shared[0].network,
                                  actual->body.topology.shared[0].network);
                TEST_ASSERT_EQUAL_UINT64(expected->body.topology.shared[0].owner_board,
                                         actual->body.topology.shared[0].owner_board);
                TEST_ASSERT_EQUAL(expected->body.topology.shared[0].subscribers_count,
                                  actual->body.topology.shared[0].subscribers_count);
                TEST_ASSERT_EQUAL_UINT64(expected->body.topology.shared[0].subscribers[0],
                                         actual->body.topology.shared[0].subscribers[0]);
                TEST_ASSERT_EQUAL(expected->body.topology.shared[0].can_channel,
                                  actual->body.topology.shared[0].can_channel);
                break;
            case 22:
                TEST_ASSERT_EQUAL(expected->body.topology_diff.missing_count,
                                  actual->body.topology_diff.missing_count);
                TEST_ASSERT_EQUAL_UINT64(expected->body.topology_diff.missing[0],
                                         actual->body.topology_diff.missing[0]);
                TEST_ASSERT_EQUAL(expected->body.topology_diff.incompatible_count,
                                  actual->body.topology_diff.incompatible_count);
                TEST_ASSERT_EQUAL_UINT64(expected->body.topology_diff.incompatible[0],
                                         actual->body.topology_diff.incompatible[0]);
                TEST_ASSERT_EQUAL(expected->body.topology_diff.extra_count,
                                  actual->body.topology_diff.extra_count);
                TEST_ASSERT_EQUAL_UINT64(expected->body.topology_diff.extra[0],
                                         actual->body.topology_diff.extra[0]);
                break;
            case 23:
                TEST_ASSERT_EQUAL(expected->body.set_rows.rows_count,
                                  actual->body.set_rows.rows_count);
                TEST_ASSERT_EQUAL(expected->body.set_rows.rows[0].row,
                                  actual->body.set_rows.rows[0].row);
                TEST_ASSERT_EQUAL(expected->body.set_rows.rows[0].mode,
                                  actual->body.set_rows.rows[0].mode);
                break;
            case 24:
                break;
            case 25:
                TEST_ASSERT_EQUAL(expected->body.rows_state.rows_count,
                                  actual->body.rows_state.rows_count);
                TEST_ASSERT_EQUAL(expected->body.rows_state.rows[0].row,
                                  actual->body.rows_state.rows[0].row);
                TEST_ASSERT_EQUAL(expected->body.rows_state.rows[0].mode,
                                  actual->body.rows_state.rows[0].mode);
                TEST_ASSERT_EQUAL(expected->body.rows_state.rows[0].state,
                                  actual->body.rows_state.rows[0].state);
                TEST_ASSERT_EQUAL(expected->body.rows_state.rows[0].net,
                                  actual->body.rows_state.rows[0].net);
                TEST_ASSERT_EQUAL(expected->body.rows_state.rows[0].last_error,
                                  actual->body.rows_state.rows[0].last_error);
                TEST_ASSERT_EQUAL_FLOAT(expected->body.rows_state.rows[0].volts,
                                        actual->body.rows_state.rows[0].volts);
                break;
            case 26:
                TEST_ASSERT_EQUAL(expected->body.fault.code, actual->body.fault.code);
                TEST_ASSERT_EQUAL(expected->body.fault.rows, actual->body.fault.rows);
                TEST_ASSERT_EQUAL(expected->body.fault.current_ma, actual->body.fault.current_ma);
                break;
            case 27:
                TEST_ASSERT_EQUAL(expected->body.subscribe.network, actual->body.subscribe.network);
                TEST_ASSERT_EQUAL(expected->body.subscribe.max_rate_hz,
                                  actual->body.subscribe.max_rate_hz);
                TEST_ASSERT_EQUAL_FLOAT(expected->body.subscribe.deadband,
                                        actual->body.subscribe.deadband);
                TEST_ASSERT_EQUAL_FLOAT(expected->body.subscribe.threshold,
                                        actual->body.subscribe.threshold);
                TEST_ASSERT_EQUAL(expected->body.subscribe.unsubscribe,
                                  actual->body.subscribe.unsubscribe);
                break;
            case 28:
                TEST_ASSERT_EQUAL(expected->body.values.items_count,
                                  actual->body.values.items_count);
                TEST_ASSERT_EQUAL(expected->body.values.items[0].network,
                                  actual->body.values.items[0].network);
                TEST_ASSERT_EQUAL(expected->body.values.items[0].which_data,
                                  actual->body.values.items[0].which_data);
                TEST_ASSERT_EQUAL(expected->body.values.items[0].data.int_value,
                                  actual->body.values.items[0].data.int_value);
                TEST_ASSERT_EQUAL_UINT64(expected->body.values.items[0].time_us,
                                         actual->body.values.items[0].time_us);
                TEST_ASSERT_EQUAL(expected->body.values.items[0].quality,
                                  actual->body.values.items[0].quality);
                break;
            case 29:
                TEST_ASSERT_EQUAL(expected->body.event.network, actual->body.event.network);
                TEST_ASSERT_EQUAL(expected->body.event.which_data, actual->body.event.which_data);
                TEST_ASSERT_EQUAL(expected->body.event.data.int_value,
                                  actual->body.event.data.int_value);
                TEST_ASSERT_EQUAL_UINT64(expected->body.event.time_us, actual->body.event.time_us);
                TEST_ASSERT_EQUAL(expected->body.event.quality, actual->body.event.quality);
                break;
            case 30:
                TEST_ASSERT_EQUAL(expected->body.write.network, actual->body.write.network);
                TEST_ASSERT_EQUAL(expected->body.write.which_data, actual->body.write.which_data);
                TEST_ASSERT_EQUAL(expected->body.write.data.int_value,
                                  actual->body.write.data.int_value);
                break;
            case 31:
                TEST_ASSERT_EQUAL(expected->body.emit.network, actual->body.emit.network);
                TEST_ASSERT_EQUAL(expected->body.emit.which_data, actual->body.emit.which_data);
                TEST_ASSERT_EQUAL(expected->body.emit.data.int_value,
                                  actual->body.emit.data.int_value);
                break;
            case 32:
                TEST_ASSERT_EQUAL(expected->body.capture.rows, actual->body.capture.rows);
                TEST_ASSERT_EQUAL(expected->body.capture.analog, actual->body.capture.analog);
                TEST_ASSERT_EQUAL(expected->body.capture.rate_hz, actual->body.capture.rate_hz);
                TEST_ASSERT_EQUAL(expected->body.capture.duration_ms,
                                  actual->body.capture.duration_ms);
                TEST_ASSERT_EQUAL(expected->body.capture.trigger_row,
                                  actual->body.capture.trigger_row);
                TEST_ASSERT_EQUAL(expected->body.capture.trigger_kind,
                                  actual->body.capture.trigger_kind);
                TEST_ASSERT_EQUAL_FLOAT(expected->body.capture.trigger_level,
                                        actual->body.capture.trigger_level);
                TEST_ASSERT_EQUAL(expected->body.capture.pre_percent,
                                  actual->body.capture.pre_percent);
                break;
            case 33:
                TEST_ASSERT_EQUAL(expected->body.samples.capture_id,
                                  actual->body.samples.capture_id);
                TEST_ASSERT_EQUAL(expected->body.samples.index, actual->body.samples.index);
                TEST_ASSERT_EQUAL(expected->body.samples.last, actual->body.samples.last);
                TEST_ASSERT_EQUAL(expected->body.samples.data.size, actual->body.samples.data.size);
                TEST_ASSERT_EQUAL_UINT8_ARRAY(expected->body.samples.data.bytes,
                                              actual->body.samples.data.bytes,
                                              expected->body.samples.data.size);
                TEST_ASSERT_EQUAL(expected->body.samples.trigger_sample,
                                  actual->body.samples.trigger_sample);
                break;
            case 34:
                TEST_ASSERT_EQUAL(expected->body.log.records.size, actual->body.log.records.size);
                TEST_ASSERT_EQUAL_UINT8_ARRAY(expected->body.log.records.bytes,
                                              actual->body.log.records.bytes,
                                              expected->body.log.records.size);
                TEST_ASSERT_EQUAL(expected->body.log.lost, actual->body.log.lost);
                break;
            case 35:
                TEST_ASSERT_EQUAL(expected->body.set_log_levels.levels.size,
                                  actual->body.set_log_levels.levels.size);
                TEST_ASSERT_EQUAL_UINT8_ARRAY(expected->body.set_log_levels.levels.bytes,
                                              actual->body.set_log_levels.levels.bytes,
                                              expected->body.set_log_levels.levels.size);
                break;
            case 36:
                break;
            case 37:
                TEST_ASSERT_EQUAL(expected->body.black_box.records.size,
                                  actual->body.black_box.records.size);
                TEST_ASSERT_EQUAL_UINT8_ARRAY(expected->body.black_box.records.bytes,
                                              actual->body.black_box.records.bytes,
                                              expected->body.black_box.records.size);
                TEST_ASSERT_EQUAL(expected->body.black_box.reset_reason,
                                  actual->body.black_box.reset_reason);
                TEST_ASSERT_EQUAL(expected->body.black_box.boot_count,
                                  actual->body.black_box.boot_count);
                break;
            case 38:
                TEST_ASSERT_EQUAL(expected->body.breakpoint.protothread,
                                  actual->body.breakpoint.protothread);
                TEST_ASSERT_EQUAL(expected->body.breakpoint.position,
                                  actual->body.breakpoint.position);
                TEST_ASSERT_EQUAL(expected->body.breakpoint.condition.size,
                                  actual->body.breakpoint.condition.size);
                TEST_ASSERT_EQUAL_UINT8_ARRAY(expected->body.breakpoint.condition.bytes,
                                              actual->body.breakpoint.condition.bytes,
                                              expected->body.breakpoint.condition.size);
                TEST_ASSERT_EQUAL(expected->body.breakpoint.count, actual->body.breakpoint.count);
                TEST_ASSERT_EQUAL(expected->body.breakpoint.log_only,
                                  actual->body.breakpoint.log_only);
                break;
            case 39:
                TEST_ASSERT_EQUAL(expected->body.remove_breakpoint.id,
                                  actual->body.remove_breakpoint.id);
                break;
            case 40:
                TEST_ASSERT_EQUAL(expected->body.watchpoint.network,
                                  actual->body.watchpoint.network);
                TEST_ASSERT_EQUAL(expected->body.watchpoint.compare,
                                  actual->body.watchpoint.compare);
                TEST_ASSERT_EQUAL_FLOAT(expected->body.watchpoint.value,
                                        actual->body.watchpoint.value);
                TEST_ASSERT_EQUAL(expected->body.watchpoint.action, actual->body.watchpoint.action);
                TEST_ASSERT_EQUAL(expected->body.watchpoint.has_capture,
                                  actual->body.watchpoint.has_capture);
                TEST_ASSERT_EQUAL(expected->body.watchpoint.capture.rows,
                                  actual->body.watchpoint.capture.rows);
                TEST_ASSERT_EQUAL(expected->body.watchpoint.capture.analog,
                                  actual->body.watchpoint.capture.analog);
                TEST_ASSERT_EQUAL(expected->body.watchpoint.capture.rate_hz,
                                  actual->body.watchpoint.capture.rate_hz);
                TEST_ASSERT_EQUAL(expected->body.watchpoint.capture.duration_ms,
                                  actual->body.watchpoint.capture.duration_ms);
                TEST_ASSERT_EQUAL(expected->body.watchpoint.capture.trigger_row,
                                  actual->body.watchpoint.capture.trigger_row);
                TEST_ASSERT_EQUAL(expected->body.watchpoint.capture.trigger_kind,
                                  actual->body.watchpoint.capture.trigger_kind);
                TEST_ASSERT_EQUAL_FLOAT(expected->body.watchpoint.capture.trigger_level,
                                        actual->body.watchpoint.capture.trigger_level);
                TEST_ASSERT_EQUAL(expected->body.watchpoint.capture.pre_percent,
                                  actual->body.watchpoint.capture.pre_percent);
                break;
            case 41:
                TEST_ASSERT_EQUAL(expected->body.step.protothread, actual->body.step.protothread);
                break;
            case 42:
                TEST_ASSERT_EQUAL(expected->body.resume.protothread,
                                  actual->body.resume.protothread);
                break;
            case 43:
                TEST_ASSERT_EQUAL(expected->body.pause.protothread, actual->body.pause.protothread);
                break;
            case 44:
                TEST_ASSERT_EQUAL(expected->body.stopped_at.protothread,
                                  actual->body.stopped_at.protothread);
                TEST_ASSERT_EQUAL(expected->body.stopped_at.position,
                                  actual->body.stopped_at.position);
                TEST_ASSERT_EQUAL(expected->body.stopped_at.reason, actual->body.stopped_at.reason);
                break;
            case 45:
                TEST_ASSERT_EQUAL(expected->body.read_variables.protothread,
                                  actual->body.read_variables.protothread);
                break;
            case 46:
                TEST_ASSERT_EQUAL(expected->body.variables.stack_count,
                                  actual->body.variables.stack_count);
                TEST_ASSERT_EQUAL(expected->body.variables.stack[0],
                                  actual->body.variables.stack[0]);
                TEST_ASSERT_EQUAL(expected->body.variables.locals_count,
                                  actual->body.variables.locals_count);
                TEST_ASSERT_EQUAL(expected->body.variables.locals[0],
                                  actual->body.variables.locals[0]);
                TEST_ASSERT_EQUAL(expected->body.variables.globals_count,
                                  actual->body.variables.globals_count);
                TEST_ASSERT_EQUAL(expected->body.variables.globals[0],
                                  actual->body.variables.globals[0]);
                break;
            case 47:
                TEST_ASSERT_EQUAL(expected->body.read_setting.key, actual->body.read_setting.key);
                TEST_ASSERT_EQUAL(expected->body.read_setting.value.size,
                                  actual->body.read_setting.value.size);
                TEST_ASSERT_EQUAL_UINT8_ARRAY(expected->body.read_setting.value.bytes,
                                              actual->body.read_setting.value.bytes,
                                              expected->body.read_setting.value.size);
                break;
            case 48:
                TEST_ASSERT_EQUAL(expected->body.write_setting.key, actual->body.write_setting.key);
                TEST_ASSERT_EQUAL(expected->body.write_setting.value.size,
                                  actual->body.write_setting.value.size);
                TEST_ASSERT_EQUAL_UINT8_ARRAY(expected->body.write_setting.value.bytes,
                                              actual->body.write_setting.value.bytes,
                                              expected->body.write_setting.value.size);
                break;
            case 49:
                TEST_ASSERT_EQUAL(expected->body.factory_reset.confirm,
                                  actual->body.factory_reset.confirm);
                break;
            case 50:
                TEST_ASSERT_EQUAL(expected->body.firmware_begin.total_size,
                                  actual->body.firmware_begin.total_size);
                TEST_ASSERT_EQUAL_UINT8_ARRAY(expected->body.firmware_begin.sha256,
                                              actual->body.firmware_begin.sha256,
                                              sizeof expected->body.firmware_begin.sha256);
                TEST_ASSERT_EQUAL_STRING(expected->body.firmware_begin.hardware,
                                         actual->body.firmware_begin.hardware);
                TEST_ASSERT_EQUAL_STRING(expected->body.firmware_begin.version,
                                         actual->body.firmware_begin.version);
                break;
            case 51:
                TEST_ASSERT_EQUAL(expected->body.firmware_chunk.index,
                                  actual->body.firmware_chunk.index);
                TEST_ASSERT_EQUAL(expected->body.firmware_chunk.data.size,
                                  actual->body.firmware_chunk.data.size);
                TEST_ASSERT_EQUAL_UINT8_ARRAY(expected->body.firmware_chunk.data.bytes,
                                              actual->body.firmware_chunk.data.bytes,
                                              expected->body.firmware_chunk.data.size);
                TEST_ASSERT_EQUAL(expected->body.firmware_chunk.crc32,
                                  actual->body.firmware_chunk.crc32);
                break;
            case 52:
                break;
            case 53:
                break;
            case 54:
                TEST_ASSERT_EQUAL_UINT64(expected->body.pong.time_us, actual->body.pong.time_us);
                break;
            case 55:
                TEST_ASSERT_EQUAL_FLOAT(expected->body.power.vport_v, actual->body.power.vport_v);
                TEST_ASSERT_EQUAL_FLOAT(expected->body.power.vport_a, actual->body.power.vport_a);
                TEST_ASSERT_EQUAL(expected->body.power.source, actual->body.power.source);
                TEST_ASSERT_EQUAL(expected->body.power.enabled, actual->body.power.enabled);
                TEST_ASSERT_EQUAL(expected->body.power.user_limit_ma,
                                  actual->body.power.user_limit_ma);
                TEST_ASSERT_EQUAL(expected->body.power.fixed_limit_ma,
                                  actual->body.power.fixed_limit_ma);
                break;
            case 56:
                TEST_ASSERT_EQUAL(expected->body.restart.safe_mode, actual->body.restart.safe_mode);
                break;
            case 57:
                break;
            case 58:
                TEST_ASSERT_EQUAL(expected->body.board_list.boards_count,
                                  actual->body.board_list.boards_count);
                TEST_ASSERT_EQUAL_UINT64(expected->body.board_list.boards[0].unique_id,
                                         actual->body.board_list.boards[0].unique_id);
                TEST_ASSERT_EQUAL(expected->body.board_list.boards[0].node,
                                  actual->body.board_list.boards[0].node);
                TEST_ASSERT_EQUAL_STRING(expected->body.board_list.boards[0].name,
                                         actual->body.board_list.boards[0].name);
                TEST_ASSERT_EQUAL_STRING(expected->body.board_list.boards[0].firmware,
                                         actual->body.board_list.boards[0].firmware);
                TEST_ASSERT_EQUAL(expected->body.board_list.boards[0].isa_major,
                                  actual->body.board_list.boards[0].isa_major);
                TEST_ASSERT_EQUAL(expected->body.board_list.boards[0].isa_minor,
                                  actual->body.board_list.boards[0].isa_minor);
                TEST_ASSERT_EQUAL(expected->body.board_list.boards[0].api_level,
                                  actual->body.board_list.boards[0].api_level);
                TEST_ASSERT_EQUAL(expected->body.board_list.boards[0].state,
                                  actual->body.board_list.boards[0].state);
                TEST_ASSERT_EQUAL(expected->body.board_list.boards[0].quota_ma,
                                  actual->body.board_list.boards[0].quota_ma);
                break;
            case 59:
                TEST_ASSERT_EQUAL(expected->body.error.code, actual->body.error.code);
                TEST_ASSERT_EQUAL_STRING(expected->body.error.text, actual->body.error.text);
                break;
            case 60:
                TEST_ASSERT_EQUAL(expected->body.recorder.networks_count,
                                  actual->body.recorder.networks_count);
                TEST_ASSERT_EQUAL(expected->body.recorder.networks[0],
                                  actual->body.recorder.networks[0]);
                TEST_ASSERT_EQUAL(expected->body.recorder.duration_s,
                                  actual->body.recorder.duration_s);
                TEST_ASSERT_EQUAL(expected->body.recorder.start, actual->body.recorder.start);
                break;
            case 61:
                TEST_ASSERT_EQUAL(expected->body.read_recorder.from_index,
                                  actual->body.read_recorder.from_index);
                break;
            case 62:
                TEST_ASSERT_EQUAL(expected->body.exit_safe_mode.confirm,
                                  actual->body.exit_safe_mode.confirm);
                break;
            default:
                break;
        }
    }
    else if (variant == 1)
    {
        switch (tag)
        {
            case 10:
                TEST_ASSERT_EQUAL(expected->body.hello.protocol_version,
                                  actual->body.hello.protocol_version);
                break;
            case 11:
                TEST_ASSERT_EQUAL_UINT64(expected->body.info.unique_id,
                                         actual->body.info.unique_id);
                TEST_ASSERT_EQUAL_STRING(expected->body.info.hardware, actual->body.info.hardware);
                TEST_ASSERT_EQUAL_STRING(expected->body.info.firmware_version,
                                         actual->body.info.firmware_version);
                TEST_ASSERT_EQUAL(expected->body.info.isa_major, actual->body.info.isa_major);
                TEST_ASSERT_EQUAL(expected->body.info.isa_minor, actual->body.info.isa_minor);
                TEST_ASSERT_EQUAL(expected->body.info.api_level, actual->body.info.api_level);
                TEST_ASSERT_EQUAL(expected->body.info.max_package_bytes,
                                  actual->body.info.max_package_bytes);
                TEST_ASSERT_EQUAL(expected->body.info.max_protothreads,
                                  actual->body.info.max_protothreads);
                TEST_ASSERT_EQUAL(expected->body.info.max_topics, actual->body.info.max_topics);
                TEST_ASSERT_EQUAL(expected->body.info.protocol_version,
                                  actual->body.info.protocol_version);
                break;
            case 12:
                TEST_ASSERT_EQUAL(expected->body.load_begin.total_size,
                                  actual->body.load_begin.total_size);
                TEST_ASSERT_EQUAL_UINT8_ARRAY(expected->body.load_begin.sha256,
                                              actual->body.load_begin.sha256,
                                              sizeof expected->body.load_begin.sha256);
                TEST_ASSERT_EQUAL(expected->body.load_begin.isa_major,
                                  actual->body.load_begin.isa_major);
                TEST_ASSERT_EQUAL(expected->body.load_begin.isa_minor,
                                  actual->body.load_begin.isa_minor);
                TEST_ASSERT_EQUAL(expected->body.load_begin.api_level,
                                  actual->body.load_begin.api_level);
                TEST_ASSERT_EQUAL_STRING(expected->body.load_begin.name,
                                         actual->body.load_begin.name);
                break;
            case 13:
                TEST_ASSERT_EQUAL(expected->body.load_chunk.index, actual->body.load_chunk.index);
                TEST_ASSERT_EQUAL(expected->body.load_chunk.data.size,
                                  actual->body.load_chunk.data.size);
                TEST_ASSERT_EQUAL_UINT8_ARRAY(expected->body.load_chunk.data.bytes,
                                              actual->body.load_chunk.data.bytes,
                                              expected->body.load_chunk.data.size);
                TEST_ASSERT_EQUAL(expected->body.load_chunk.crc32, actual->body.load_chunk.crc32);
                break;
            case 14:
                break;
            case 15:
                TEST_ASSERT_EQUAL(expected->body.ack.next_index, actual->body.ack.next_index);
                break;
            case 16:
                TEST_ASSERT_EQUAL(expected->body.result.ok, actual->body.result.ok);
                TEST_ASSERT_EQUAL(expected->body.result.error, actual->body.result.error);
                TEST_ASSERT_EQUAL(expected->body.result.position, actual->body.result.position);
                TEST_ASSERT_EQUAL_STRING(expected->body.result.detail, actual->body.result.detail);
                break;
            case 17:
                break;
            case 18:
                break;
            case 19:
                TEST_ASSERT_EQUAL(expected->body.delete.confirm, actual->body.delete.confirm);
                break;
            case 20:
                TEST_ASSERT_EQUAL(expected->body.status.program_state,
                                  actual->body.status.program_state);
                TEST_ASSERT_EQUAL(expected->body.status.board_mode, actual->body.status.board_mode);
                TEST_ASSERT_EQUAL(expected->body.status.running_count,
                                  actual->body.status.running_count);
                TEST_ASSERT_EQUAL(expected->body.status.running[0], actual->body.status.running[0]);
                TEST_ASSERT_EQUAL_FLOAT(expected->body.status.cpu_load,
                                        actual->body.status.cpu_load);
                TEST_ASSERT_EQUAL(expected->body.status.slowest_turn_us,
                                  actual->body.status.slowest_turn_us);
                break;
            case 21:
                TEST_ASSERT_EQUAL(expected->body.topology.version, actual->body.topology.version);
                TEST_ASSERT_EQUAL(expected->body.topology.boards_count,
                                  actual->body.topology.boards_count);
                TEST_ASSERT_EQUAL_UINT64(expected->body.topology.boards[0].unique_id,
                                         actual->body.topology.boards[0].unique_id);
                TEST_ASSERT_EQUAL_STRING(expected->body.topology.boards[0].name,
                                         actual->body.topology.boards[0].name);
                TEST_ASSERT_EQUAL(expected->body.topology.devices_count,
                                  actual->body.topology.devices_count);
                TEST_ASSERT_EQUAL(expected->body.topology.devices[0].device_id,
                                  actual->body.topology.devices[0].device_id);
                TEST_ASSERT_EQUAL(expected->body.topology.devices[0].class_id,
                                  actual->body.topology.devices[0].class_id);
                TEST_ASSERT_EQUAL_UINT64(expected->body.topology.devices[0].board,
                                         actual->body.topology.devices[0].board);
                TEST_ASSERT_EQUAL(expected->body.topology.devices[0].driver_chapter,
                                  actual->body.topology.devices[0].driver_chapter);
                TEST_ASSERT_EQUAL(expected->body.topology.devices[0].bus,
                                  actual->body.topology.devices[0].bus);
                TEST_ASSERT_EQUAL(expected->body.topology.devices[0].address,
                                  actual->body.topology.devices[0].address);
                TEST_ASSERT_EQUAL(expected->body.topology.devices[0].rows_count,
                                  actual->body.topology.devices[0].rows_count);
                TEST_ASSERT_EQUAL(expected->body.topology.devices[0].rows[0],
                                  actual->body.topology.devices[0].rows[0]);
                TEST_ASSERT_EQUAL(expected->body.topology.devices[0].topics_count,
                                  actual->body.topology.devices[0].topics_count);
                TEST_ASSERT_EQUAL(expected->body.topology.devices[0].topics[0],
                                  actual->body.topology.devices[0].topics[0]);
                TEST_ASSERT_EQUAL(expected->body.topology.shared_count,
                                  actual->body.topology.shared_count);
                TEST_ASSERT_EQUAL(expected->body.topology.shared[0].network,
                                  actual->body.topology.shared[0].network);
                TEST_ASSERT_EQUAL_UINT64(expected->body.topology.shared[0].owner_board,
                                         actual->body.topology.shared[0].owner_board);
                TEST_ASSERT_EQUAL(expected->body.topology.shared[0].subscribers_count,
                                  actual->body.topology.shared[0].subscribers_count);
                TEST_ASSERT_EQUAL_UINT64(expected->body.topology.shared[0].subscribers[0],
                                         actual->body.topology.shared[0].subscribers[0]);
                TEST_ASSERT_EQUAL(expected->body.topology.shared[0].can_channel,
                                  actual->body.topology.shared[0].can_channel);
                break;
            case 22:
                TEST_ASSERT_EQUAL(expected->body.topology_diff.missing_count,
                                  actual->body.topology_diff.missing_count);
                TEST_ASSERT_EQUAL_UINT64(expected->body.topology_diff.missing[0],
                                         actual->body.topology_diff.missing[0]);
                TEST_ASSERT_EQUAL(expected->body.topology_diff.incompatible_count,
                                  actual->body.topology_diff.incompatible_count);
                TEST_ASSERT_EQUAL_UINT64(expected->body.topology_diff.incompatible[0],
                                         actual->body.topology_diff.incompatible[0]);
                TEST_ASSERT_EQUAL(expected->body.topology_diff.extra_count,
                                  actual->body.topology_diff.extra_count);
                TEST_ASSERT_EQUAL_UINT64(expected->body.topology_diff.extra[0],
                                         actual->body.topology_diff.extra[0]);
                break;
            case 23:
                TEST_ASSERT_EQUAL(expected->body.set_rows.rows_count,
                                  actual->body.set_rows.rows_count);
                TEST_ASSERT_EQUAL(expected->body.set_rows.rows[0].row,
                                  actual->body.set_rows.rows[0].row);
                TEST_ASSERT_EQUAL(expected->body.set_rows.rows[0].mode,
                                  actual->body.set_rows.rows[0].mode);
                break;
            case 24:
                break;
            case 25:
                TEST_ASSERT_EQUAL(expected->body.rows_state.rows_count,
                                  actual->body.rows_state.rows_count);
                TEST_ASSERT_EQUAL(expected->body.rows_state.rows[0].row,
                                  actual->body.rows_state.rows[0].row);
                TEST_ASSERT_EQUAL(expected->body.rows_state.rows[0].mode,
                                  actual->body.rows_state.rows[0].mode);
                TEST_ASSERT_EQUAL(expected->body.rows_state.rows[0].state,
                                  actual->body.rows_state.rows[0].state);
                TEST_ASSERT_EQUAL(expected->body.rows_state.rows[0].net,
                                  actual->body.rows_state.rows[0].net);
                TEST_ASSERT_EQUAL(expected->body.rows_state.rows[0].last_error,
                                  actual->body.rows_state.rows[0].last_error);
                TEST_ASSERT_EQUAL_FLOAT(expected->body.rows_state.rows[0].volts,
                                        actual->body.rows_state.rows[0].volts);
                break;
            case 26:
                TEST_ASSERT_EQUAL(expected->body.fault.code, actual->body.fault.code);
                TEST_ASSERT_EQUAL(expected->body.fault.rows, actual->body.fault.rows);
                TEST_ASSERT_EQUAL(expected->body.fault.current_ma, actual->body.fault.current_ma);
                break;
            case 27:
                TEST_ASSERT_EQUAL(expected->body.subscribe.network, actual->body.subscribe.network);
                TEST_ASSERT_EQUAL(expected->body.subscribe.max_rate_hz,
                                  actual->body.subscribe.max_rate_hz);
                TEST_ASSERT_EQUAL_FLOAT(expected->body.subscribe.deadband,
                                        actual->body.subscribe.deadband);
                TEST_ASSERT_EQUAL_FLOAT(expected->body.subscribe.threshold,
                                        actual->body.subscribe.threshold);
                TEST_ASSERT_EQUAL(expected->body.subscribe.unsubscribe,
                                  actual->body.subscribe.unsubscribe);
                break;
            case 28:
                TEST_ASSERT_EQUAL(expected->body.values.items_count,
                                  actual->body.values.items_count);
                TEST_ASSERT_EQUAL(expected->body.values.items[0].network,
                                  actual->body.values.items[0].network);
                TEST_ASSERT_EQUAL(expected->body.values.items[0].which_data,
                                  actual->body.values.items[0].which_data);
                TEST_ASSERT_EQUAL_FLOAT(expected->body.values.items[0].data.real_value,
                                        actual->body.values.items[0].data.real_value);
                TEST_ASSERT_EQUAL_UINT64(expected->body.values.items[0].time_us,
                                         actual->body.values.items[0].time_us);
                TEST_ASSERT_EQUAL(expected->body.values.items[0].quality,
                                  actual->body.values.items[0].quality);
                break;
            case 29:
                TEST_ASSERT_EQUAL(expected->body.event.network, actual->body.event.network);
                TEST_ASSERT_EQUAL(expected->body.event.which_data, actual->body.event.which_data);
                TEST_ASSERT_EQUAL_FLOAT(expected->body.event.data.real_value,
                                        actual->body.event.data.real_value);
                TEST_ASSERT_EQUAL_UINT64(expected->body.event.time_us, actual->body.event.time_us);
                TEST_ASSERT_EQUAL(expected->body.event.quality, actual->body.event.quality);
                break;
            case 30:
                TEST_ASSERT_EQUAL(expected->body.write.network, actual->body.write.network);
                TEST_ASSERT_EQUAL(expected->body.write.which_data, actual->body.write.which_data);
                TEST_ASSERT_EQUAL_FLOAT(expected->body.write.data.real_value,
                                        actual->body.write.data.real_value);
                break;
            case 31:
                TEST_ASSERT_EQUAL(expected->body.emit.network, actual->body.emit.network);
                TEST_ASSERT_EQUAL(expected->body.emit.which_data, actual->body.emit.which_data);
                TEST_ASSERT_EQUAL_FLOAT(expected->body.emit.data.real_value,
                                        actual->body.emit.data.real_value);
                break;
            case 32:
                TEST_ASSERT_EQUAL(expected->body.capture.rows, actual->body.capture.rows);
                TEST_ASSERT_EQUAL(expected->body.capture.analog, actual->body.capture.analog);
                TEST_ASSERT_EQUAL(expected->body.capture.rate_hz, actual->body.capture.rate_hz);
                TEST_ASSERT_EQUAL(expected->body.capture.duration_ms,
                                  actual->body.capture.duration_ms);
                TEST_ASSERT_EQUAL(expected->body.capture.trigger_row,
                                  actual->body.capture.trigger_row);
                TEST_ASSERT_EQUAL(expected->body.capture.trigger_kind,
                                  actual->body.capture.trigger_kind);
                TEST_ASSERT_EQUAL_FLOAT(expected->body.capture.trigger_level,
                                        actual->body.capture.trigger_level);
                TEST_ASSERT_EQUAL(expected->body.capture.pre_percent,
                                  actual->body.capture.pre_percent);
                break;
            case 33:
                TEST_ASSERT_EQUAL(expected->body.samples.capture_id,
                                  actual->body.samples.capture_id);
                TEST_ASSERT_EQUAL(expected->body.samples.index, actual->body.samples.index);
                TEST_ASSERT_EQUAL(expected->body.samples.last, actual->body.samples.last);
                TEST_ASSERT_EQUAL(expected->body.samples.data.size, actual->body.samples.data.size);
                TEST_ASSERT_EQUAL_UINT8_ARRAY(expected->body.samples.data.bytes,
                                              actual->body.samples.data.bytes,
                                              expected->body.samples.data.size);
                TEST_ASSERT_EQUAL(expected->body.samples.trigger_sample,
                                  actual->body.samples.trigger_sample);
                break;
            case 34:
                TEST_ASSERT_EQUAL(expected->body.log.records.size, actual->body.log.records.size);
                TEST_ASSERT_EQUAL_UINT8_ARRAY(expected->body.log.records.bytes,
                                              actual->body.log.records.bytes,
                                              expected->body.log.records.size);
                TEST_ASSERT_EQUAL(expected->body.log.lost, actual->body.log.lost);
                break;
            case 35:
                TEST_ASSERT_EQUAL(expected->body.set_log_levels.levels.size,
                                  actual->body.set_log_levels.levels.size);
                TEST_ASSERT_EQUAL_UINT8_ARRAY(expected->body.set_log_levels.levels.bytes,
                                              actual->body.set_log_levels.levels.bytes,
                                              expected->body.set_log_levels.levels.size);
                break;
            case 36:
                break;
            case 37:
                TEST_ASSERT_EQUAL(expected->body.black_box.records.size,
                                  actual->body.black_box.records.size);
                TEST_ASSERT_EQUAL_UINT8_ARRAY(expected->body.black_box.records.bytes,
                                              actual->body.black_box.records.bytes,
                                              expected->body.black_box.records.size);
                TEST_ASSERT_EQUAL(expected->body.black_box.reset_reason,
                                  actual->body.black_box.reset_reason);
                TEST_ASSERT_EQUAL(expected->body.black_box.boot_count,
                                  actual->body.black_box.boot_count);
                break;
            case 38:
                TEST_ASSERT_EQUAL(expected->body.breakpoint.protothread,
                                  actual->body.breakpoint.protothread);
                TEST_ASSERT_EQUAL(expected->body.breakpoint.position,
                                  actual->body.breakpoint.position);
                TEST_ASSERT_EQUAL(expected->body.breakpoint.condition.size,
                                  actual->body.breakpoint.condition.size);
                TEST_ASSERT_EQUAL_UINT8_ARRAY(expected->body.breakpoint.condition.bytes,
                                              actual->body.breakpoint.condition.bytes,
                                              expected->body.breakpoint.condition.size);
                TEST_ASSERT_EQUAL(expected->body.breakpoint.count, actual->body.breakpoint.count);
                TEST_ASSERT_EQUAL(expected->body.breakpoint.log_only,
                                  actual->body.breakpoint.log_only);
                break;
            case 39:
                TEST_ASSERT_EQUAL(expected->body.remove_breakpoint.id,
                                  actual->body.remove_breakpoint.id);
                break;
            case 40:
                TEST_ASSERT_EQUAL(expected->body.watchpoint.network,
                                  actual->body.watchpoint.network);
                TEST_ASSERT_EQUAL(expected->body.watchpoint.compare,
                                  actual->body.watchpoint.compare);
                TEST_ASSERT_EQUAL_FLOAT(expected->body.watchpoint.value,
                                        actual->body.watchpoint.value);
                TEST_ASSERT_EQUAL(expected->body.watchpoint.action, actual->body.watchpoint.action);
                TEST_ASSERT_EQUAL(expected->body.watchpoint.has_capture,
                                  actual->body.watchpoint.has_capture);
                TEST_ASSERT_EQUAL(expected->body.watchpoint.capture.rows,
                                  actual->body.watchpoint.capture.rows);
                TEST_ASSERT_EQUAL(expected->body.watchpoint.capture.analog,
                                  actual->body.watchpoint.capture.analog);
                TEST_ASSERT_EQUAL(expected->body.watchpoint.capture.rate_hz,
                                  actual->body.watchpoint.capture.rate_hz);
                TEST_ASSERT_EQUAL(expected->body.watchpoint.capture.duration_ms,
                                  actual->body.watchpoint.capture.duration_ms);
                TEST_ASSERT_EQUAL(expected->body.watchpoint.capture.trigger_row,
                                  actual->body.watchpoint.capture.trigger_row);
                TEST_ASSERT_EQUAL(expected->body.watchpoint.capture.trigger_kind,
                                  actual->body.watchpoint.capture.trigger_kind);
                TEST_ASSERT_EQUAL_FLOAT(expected->body.watchpoint.capture.trigger_level,
                                        actual->body.watchpoint.capture.trigger_level);
                TEST_ASSERT_EQUAL(expected->body.watchpoint.capture.pre_percent,
                                  actual->body.watchpoint.capture.pre_percent);
                break;
            case 41:
                TEST_ASSERT_EQUAL(expected->body.step.protothread, actual->body.step.protothread);
                break;
            case 42:
                TEST_ASSERT_EQUAL(expected->body.resume.protothread,
                                  actual->body.resume.protothread);
                break;
            case 43:
                TEST_ASSERT_EQUAL(expected->body.pause.protothread, actual->body.pause.protothread);
                break;
            case 44:
                TEST_ASSERT_EQUAL(expected->body.stopped_at.protothread,
                                  actual->body.stopped_at.protothread);
                TEST_ASSERT_EQUAL(expected->body.stopped_at.position,
                                  actual->body.stopped_at.position);
                TEST_ASSERT_EQUAL(expected->body.stopped_at.reason, actual->body.stopped_at.reason);
                break;
            case 45:
                TEST_ASSERT_EQUAL(expected->body.read_variables.protothread,
                                  actual->body.read_variables.protothread);
                break;
            case 46:
                TEST_ASSERT_EQUAL(expected->body.variables.stack_count,
                                  actual->body.variables.stack_count);
                TEST_ASSERT_EQUAL(expected->body.variables.stack[0],
                                  actual->body.variables.stack[0]);
                TEST_ASSERT_EQUAL(expected->body.variables.locals_count,
                                  actual->body.variables.locals_count);
                TEST_ASSERT_EQUAL(expected->body.variables.locals[0],
                                  actual->body.variables.locals[0]);
                TEST_ASSERT_EQUAL(expected->body.variables.globals_count,
                                  actual->body.variables.globals_count);
                TEST_ASSERT_EQUAL(expected->body.variables.globals[0],
                                  actual->body.variables.globals[0]);
                break;
            case 47:
                TEST_ASSERT_EQUAL(expected->body.read_setting.key, actual->body.read_setting.key);
                TEST_ASSERT_EQUAL(expected->body.read_setting.value.size,
                                  actual->body.read_setting.value.size);
                TEST_ASSERT_EQUAL_UINT8_ARRAY(expected->body.read_setting.value.bytes,
                                              actual->body.read_setting.value.bytes,
                                              expected->body.read_setting.value.size);
                break;
            case 48:
                TEST_ASSERT_EQUAL(expected->body.write_setting.key, actual->body.write_setting.key);
                TEST_ASSERT_EQUAL(expected->body.write_setting.value.size,
                                  actual->body.write_setting.value.size);
                TEST_ASSERT_EQUAL_UINT8_ARRAY(expected->body.write_setting.value.bytes,
                                              actual->body.write_setting.value.bytes,
                                              expected->body.write_setting.value.size);
                break;
            case 49:
                TEST_ASSERT_EQUAL(expected->body.factory_reset.confirm,
                                  actual->body.factory_reset.confirm);
                break;
            case 50:
                TEST_ASSERT_EQUAL(expected->body.firmware_begin.total_size,
                                  actual->body.firmware_begin.total_size);
                TEST_ASSERT_EQUAL_UINT8_ARRAY(expected->body.firmware_begin.sha256,
                                              actual->body.firmware_begin.sha256,
                                              sizeof expected->body.firmware_begin.sha256);
                TEST_ASSERT_EQUAL_STRING(expected->body.firmware_begin.hardware,
                                         actual->body.firmware_begin.hardware);
                TEST_ASSERT_EQUAL_STRING(expected->body.firmware_begin.version,
                                         actual->body.firmware_begin.version);
                break;
            case 51:
                TEST_ASSERT_EQUAL(expected->body.firmware_chunk.index,
                                  actual->body.firmware_chunk.index);
                TEST_ASSERT_EQUAL(expected->body.firmware_chunk.data.size,
                                  actual->body.firmware_chunk.data.size);
                TEST_ASSERT_EQUAL_UINT8_ARRAY(expected->body.firmware_chunk.data.bytes,
                                              actual->body.firmware_chunk.data.bytes,
                                              expected->body.firmware_chunk.data.size);
                TEST_ASSERT_EQUAL(expected->body.firmware_chunk.crc32,
                                  actual->body.firmware_chunk.crc32);
                break;
            case 52:
                break;
            case 53:
                break;
            case 54:
                TEST_ASSERT_EQUAL_UINT64(expected->body.pong.time_us, actual->body.pong.time_us);
                break;
            case 55:
                TEST_ASSERT_EQUAL_FLOAT(expected->body.power.vport_v, actual->body.power.vport_v);
                TEST_ASSERT_EQUAL_FLOAT(expected->body.power.vport_a, actual->body.power.vport_a);
                TEST_ASSERT_EQUAL(expected->body.power.source, actual->body.power.source);
                TEST_ASSERT_EQUAL(expected->body.power.enabled, actual->body.power.enabled);
                TEST_ASSERT_EQUAL(expected->body.power.user_limit_ma,
                                  actual->body.power.user_limit_ma);
                TEST_ASSERT_EQUAL(expected->body.power.fixed_limit_ma,
                                  actual->body.power.fixed_limit_ma);
                break;
            case 56:
                TEST_ASSERT_EQUAL(expected->body.restart.safe_mode, actual->body.restart.safe_mode);
                break;
            case 57:
                break;
            case 58:
                TEST_ASSERT_EQUAL(expected->body.board_list.boards_count,
                                  actual->body.board_list.boards_count);
                TEST_ASSERT_EQUAL_UINT64(expected->body.board_list.boards[0].unique_id,
                                         actual->body.board_list.boards[0].unique_id);
                TEST_ASSERT_EQUAL(expected->body.board_list.boards[0].node,
                                  actual->body.board_list.boards[0].node);
                TEST_ASSERT_EQUAL_STRING(expected->body.board_list.boards[0].name,
                                         actual->body.board_list.boards[0].name);
                TEST_ASSERT_EQUAL_STRING(expected->body.board_list.boards[0].firmware,
                                         actual->body.board_list.boards[0].firmware);
                TEST_ASSERT_EQUAL(expected->body.board_list.boards[0].isa_major,
                                  actual->body.board_list.boards[0].isa_major);
                TEST_ASSERT_EQUAL(expected->body.board_list.boards[0].isa_minor,
                                  actual->body.board_list.boards[0].isa_minor);
                TEST_ASSERT_EQUAL(expected->body.board_list.boards[0].api_level,
                                  actual->body.board_list.boards[0].api_level);
                TEST_ASSERT_EQUAL(expected->body.board_list.boards[0].state,
                                  actual->body.board_list.boards[0].state);
                TEST_ASSERT_EQUAL(expected->body.board_list.boards[0].quota_ma,
                                  actual->body.board_list.boards[0].quota_ma);
                break;
            case 59:
                TEST_ASSERT_EQUAL(expected->body.error.code, actual->body.error.code);
                TEST_ASSERT_EQUAL_STRING(expected->body.error.text, actual->body.error.text);
                break;
            case 60:
                TEST_ASSERT_EQUAL(expected->body.recorder.networks_count,
                                  actual->body.recorder.networks_count);
                TEST_ASSERT_EQUAL(expected->body.recorder.networks[0],
                                  actual->body.recorder.networks[0]);
                TEST_ASSERT_EQUAL(expected->body.recorder.duration_s,
                                  actual->body.recorder.duration_s);
                TEST_ASSERT_EQUAL(expected->body.recorder.start, actual->body.recorder.start);
                break;
            case 61:
                TEST_ASSERT_EQUAL(expected->body.read_recorder.from_index,
                                  actual->body.read_recorder.from_index);
                break;
            case 62:
                TEST_ASSERT_EQUAL(expected->body.exit_safe_mode.confirm,
                                  actual->body.exit_safe_mode.confirm);
                break;
            default:
                break;
        }
    }
    else if (variant == 2)
    {
        switch (tag)
        {
            case 10:
                TEST_ASSERT_EQUAL(expected->body.hello.protocol_version,
                                  actual->body.hello.protocol_version);
                break;
            case 11:
                TEST_ASSERT_EQUAL_UINT64(expected->body.info.unique_id,
                                         actual->body.info.unique_id);
                TEST_ASSERT_EQUAL_STRING(expected->body.info.hardware, actual->body.info.hardware);
                TEST_ASSERT_EQUAL_STRING(expected->body.info.firmware_version,
                                         actual->body.info.firmware_version);
                TEST_ASSERT_EQUAL(expected->body.info.isa_major, actual->body.info.isa_major);
                TEST_ASSERT_EQUAL(expected->body.info.isa_minor, actual->body.info.isa_minor);
                TEST_ASSERT_EQUAL(expected->body.info.api_level, actual->body.info.api_level);
                TEST_ASSERT_EQUAL(expected->body.info.max_package_bytes,
                                  actual->body.info.max_package_bytes);
                TEST_ASSERT_EQUAL(expected->body.info.max_protothreads,
                                  actual->body.info.max_protothreads);
                TEST_ASSERT_EQUAL(expected->body.info.max_topics, actual->body.info.max_topics);
                TEST_ASSERT_EQUAL(expected->body.info.protocol_version,
                                  actual->body.info.protocol_version);
                break;
            case 12:
                TEST_ASSERT_EQUAL(expected->body.load_begin.total_size,
                                  actual->body.load_begin.total_size);
                TEST_ASSERT_EQUAL_UINT8_ARRAY(expected->body.load_begin.sha256,
                                              actual->body.load_begin.sha256,
                                              sizeof expected->body.load_begin.sha256);
                TEST_ASSERT_EQUAL(expected->body.load_begin.isa_major,
                                  actual->body.load_begin.isa_major);
                TEST_ASSERT_EQUAL(expected->body.load_begin.isa_minor,
                                  actual->body.load_begin.isa_minor);
                TEST_ASSERT_EQUAL(expected->body.load_begin.api_level,
                                  actual->body.load_begin.api_level);
                TEST_ASSERT_EQUAL_STRING(expected->body.load_begin.name,
                                         actual->body.load_begin.name);
                break;
            case 13:
                TEST_ASSERT_EQUAL(expected->body.load_chunk.index, actual->body.load_chunk.index);
                TEST_ASSERT_EQUAL(expected->body.load_chunk.data.size,
                                  actual->body.load_chunk.data.size);
                TEST_ASSERT_EQUAL_UINT8_ARRAY(expected->body.load_chunk.data.bytes,
                                              actual->body.load_chunk.data.bytes,
                                              expected->body.load_chunk.data.size);
                TEST_ASSERT_EQUAL(expected->body.load_chunk.crc32, actual->body.load_chunk.crc32);
                break;
            case 14:
                break;
            case 15:
                TEST_ASSERT_EQUAL(expected->body.ack.next_index, actual->body.ack.next_index);
                break;
            case 16:
                TEST_ASSERT_EQUAL(expected->body.result.ok, actual->body.result.ok);
                TEST_ASSERT_EQUAL(expected->body.result.error, actual->body.result.error);
                TEST_ASSERT_EQUAL(expected->body.result.position, actual->body.result.position);
                TEST_ASSERT_EQUAL_STRING(expected->body.result.detail, actual->body.result.detail);
                break;
            case 17:
                break;
            case 18:
                break;
            case 19:
                TEST_ASSERT_EQUAL(expected->body.delete.confirm, actual->body.delete.confirm);
                break;
            case 20:
                TEST_ASSERT_EQUAL(expected->body.status.program_state,
                                  actual->body.status.program_state);
                TEST_ASSERT_EQUAL(expected->body.status.board_mode, actual->body.status.board_mode);
                TEST_ASSERT_EQUAL(expected->body.status.running_count,
                                  actual->body.status.running_count);
                TEST_ASSERT_EQUAL(expected->body.status.running[0], actual->body.status.running[0]);
                TEST_ASSERT_EQUAL_FLOAT(expected->body.status.cpu_load,
                                        actual->body.status.cpu_load);
                TEST_ASSERT_EQUAL(expected->body.status.slowest_turn_us,
                                  actual->body.status.slowest_turn_us);
                break;
            case 21:
                TEST_ASSERT_EQUAL(expected->body.topology.version, actual->body.topology.version);
                TEST_ASSERT_EQUAL(expected->body.topology.boards_count,
                                  actual->body.topology.boards_count);
                TEST_ASSERT_EQUAL_UINT64(expected->body.topology.boards[0].unique_id,
                                         actual->body.topology.boards[0].unique_id);
                TEST_ASSERT_EQUAL_STRING(expected->body.topology.boards[0].name,
                                         actual->body.topology.boards[0].name);
                TEST_ASSERT_EQUAL(expected->body.topology.devices_count,
                                  actual->body.topology.devices_count);
                TEST_ASSERT_EQUAL(expected->body.topology.devices[0].device_id,
                                  actual->body.topology.devices[0].device_id);
                TEST_ASSERT_EQUAL(expected->body.topology.devices[0].class_id,
                                  actual->body.topology.devices[0].class_id);
                TEST_ASSERT_EQUAL_UINT64(expected->body.topology.devices[0].board,
                                         actual->body.topology.devices[0].board);
                TEST_ASSERT_EQUAL(expected->body.topology.devices[0].driver_chapter,
                                  actual->body.topology.devices[0].driver_chapter);
                TEST_ASSERT_EQUAL(expected->body.topology.devices[0].bus,
                                  actual->body.topology.devices[0].bus);
                TEST_ASSERT_EQUAL(expected->body.topology.devices[0].address,
                                  actual->body.topology.devices[0].address);
                TEST_ASSERT_EQUAL(expected->body.topology.devices[0].rows_count,
                                  actual->body.topology.devices[0].rows_count);
                TEST_ASSERT_EQUAL(expected->body.topology.devices[0].rows[0],
                                  actual->body.topology.devices[0].rows[0]);
                TEST_ASSERT_EQUAL(expected->body.topology.devices[0].topics_count,
                                  actual->body.topology.devices[0].topics_count);
                TEST_ASSERT_EQUAL(expected->body.topology.devices[0].topics[0],
                                  actual->body.topology.devices[0].topics[0]);
                TEST_ASSERT_EQUAL(expected->body.topology.shared_count,
                                  actual->body.topology.shared_count);
                TEST_ASSERT_EQUAL(expected->body.topology.shared[0].network,
                                  actual->body.topology.shared[0].network);
                TEST_ASSERT_EQUAL_UINT64(expected->body.topology.shared[0].owner_board,
                                         actual->body.topology.shared[0].owner_board);
                TEST_ASSERT_EQUAL(expected->body.topology.shared[0].subscribers_count,
                                  actual->body.topology.shared[0].subscribers_count);
                TEST_ASSERT_EQUAL_UINT64(expected->body.topology.shared[0].subscribers[0],
                                         actual->body.topology.shared[0].subscribers[0]);
                TEST_ASSERT_EQUAL(expected->body.topology.shared[0].can_channel,
                                  actual->body.topology.shared[0].can_channel);
                break;
            case 22:
                TEST_ASSERT_EQUAL(expected->body.topology_diff.missing_count,
                                  actual->body.topology_diff.missing_count);
                TEST_ASSERT_EQUAL_UINT64(expected->body.topology_diff.missing[0],
                                         actual->body.topology_diff.missing[0]);
                TEST_ASSERT_EQUAL(expected->body.topology_diff.incompatible_count,
                                  actual->body.topology_diff.incompatible_count);
                TEST_ASSERT_EQUAL_UINT64(expected->body.topology_diff.incompatible[0],
                                         actual->body.topology_diff.incompatible[0]);
                TEST_ASSERT_EQUAL(expected->body.topology_diff.extra_count,
                                  actual->body.topology_diff.extra_count);
                TEST_ASSERT_EQUAL_UINT64(expected->body.topology_diff.extra[0],
                                         actual->body.topology_diff.extra[0]);
                break;
            case 23:
                TEST_ASSERT_EQUAL(expected->body.set_rows.rows_count,
                                  actual->body.set_rows.rows_count);
                TEST_ASSERT_EQUAL(expected->body.set_rows.rows[0].row,
                                  actual->body.set_rows.rows[0].row);
                TEST_ASSERT_EQUAL(expected->body.set_rows.rows[0].mode,
                                  actual->body.set_rows.rows[0].mode);
                break;
            case 24:
                break;
            case 25:
                TEST_ASSERT_EQUAL(expected->body.rows_state.rows_count,
                                  actual->body.rows_state.rows_count);
                TEST_ASSERT_EQUAL(expected->body.rows_state.rows[0].row,
                                  actual->body.rows_state.rows[0].row);
                TEST_ASSERT_EQUAL(expected->body.rows_state.rows[0].mode,
                                  actual->body.rows_state.rows[0].mode);
                TEST_ASSERT_EQUAL(expected->body.rows_state.rows[0].state,
                                  actual->body.rows_state.rows[0].state);
                TEST_ASSERT_EQUAL(expected->body.rows_state.rows[0].net,
                                  actual->body.rows_state.rows[0].net);
                TEST_ASSERT_EQUAL(expected->body.rows_state.rows[0].last_error,
                                  actual->body.rows_state.rows[0].last_error);
                TEST_ASSERT_EQUAL_FLOAT(expected->body.rows_state.rows[0].volts,
                                        actual->body.rows_state.rows[0].volts);
                break;
            case 26:
                TEST_ASSERT_EQUAL(expected->body.fault.code, actual->body.fault.code);
                TEST_ASSERT_EQUAL(expected->body.fault.rows, actual->body.fault.rows);
                TEST_ASSERT_EQUAL(expected->body.fault.current_ma, actual->body.fault.current_ma);
                break;
            case 27:
                TEST_ASSERT_EQUAL(expected->body.subscribe.network, actual->body.subscribe.network);
                TEST_ASSERT_EQUAL(expected->body.subscribe.max_rate_hz,
                                  actual->body.subscribe.max_rate_hz);
                TEST_ASSERT_EQUAL_FLOAT(expected->body.subscribe.deadband,
                                        actual->body.subscribe.deadband);
                TEST_ASSERT_EQUAL_FLOAT(expected->body.subscribe.threshold,
                                        actual->body.subscribe.threshold);
                TEST_ASSERT_EQUAL(expected->body.subscribe.unsubscribe,
                                  actual->body.subscribe.unsubscribe);
                break;
            case 28:
                TEST_ASSERT_EQUAL(expected->body.values.items_count,
                                  actual->body.values.items_count);
                TEST_ASSERT_EQUAL(expected->body.values.items[0].network,
                                  actual->body.values.items[0].network);
                TEST_ASSERT_EQUAL(expected->body.values.items[0].which_data,
                                  actual->body.values.items[0].which_data);
                TEST_ASSERT_EQUAL(expected->body.values.items[0].data.bytes_value.size,
                                  actual->body.values.items[0].data.bytes_value.size);
                TEST_ASSERT_EQUAL_UINT8_ARRAY(expected->body.values.items[0].data.bytes_value.bytes,
                                              actual->body.values.items[0].data.bytes_value.bytes,
                                              expected->body.values.items[0].data.bytes_value.size);
                TEST_ASSERT_EQUAL_UINT64(expected->body.values.items[0].time_us,
                                         actual->body.values.items[0].time_us);
                TEST_ASSERT_EQUAL(expected->body.values.items[0].quality,
                                  actual->body.values.items[0].quality);
                break;
            case 29:
                TEST_ASSERT_EQUAL(expected->body.event.network, actual->body.event.network);
                TEST_ASSERT_EQUAL(expected->body.event.which_data, actual->body.event.which_data);
                TEST_ASSERT_EQUAL(expected->body.event.data.bytes_value.size,
                                  actual->body.event.data.bytes_value.size);
                TEST_ASSERT_EQUAL_UINT8_ARRAY(expected->body.event.data.bytes_value.bytes,
                                              actual->body.event.data.bytes_value.bytes,
                                              expected->body.event.data.bytes_value.size);
                TEST_ASSERT_EQUAL_UINT64(expected->body.event.time_us, actual->body.event.time_us);
                TEST_ASSERT_EQUAL(expected->body.event.quality, actual->body.event.quality);
                break;
            case 30:
                TEST_ASSERT_EQUAL(expected->body.write.network, actual->body.write.network);
                TEST_ASSERT_EQUAL(expected->body.write.which_data, actual->body.write.which_data);
                TEST_ASSERT_EQUAL(expected->body.write.data.bytes_value.size,
                                  actual->body.write.data.bytes_value.size);
                TEST_ASSERT_EQUAL_UINT8_ARRAY(expected->body.write.data.bytes_value.bytes,
                                              actual->body.write.data.bytes_value.bytes,
                                              expected->body.write.data.bytes_value.size);
                break;
            case 31:
                TEST_ASSERT_EQUAL(expected->body.emit.network, actual->body.emit.network);
                TEST_ASSERT_EQUAL(expected->body.emit.which_data, actual->body.emit.which_data);
                TEST_ASSERT_EQUAL(expected->body.emit.data.bytes_value.size,
                                  actual->body.emit.data.bytes_value.size);
                TEST_ASSERT_EQUAL_UINT8_ARRAY(expected->body.emit.data.bytes_value.bytes,
                                              actual->body.emit.data.bytes_value.bytes,
                                              expected->body.emit.data.bytes_value.size);
                break;
            case 32:
                TEST_ASSERT_EQUAL(expected->body.capture.rows, actual->body.capture.rows);
                TEST_ASSERT_EQUAL(expected->body.capture.analog, actual->body.capture.analog);
                TEST_ASSERT_EQUAL(expected->body.capture.rate_hz, actual->body.capture.rate_hz);
                TEST_ASSERT_EQUAL(expected->body.capture.duration_ms,
                                  actual->body.capture.duration_ms);
                TEST_ASSERT_EQUAL(expected->body.capture.trigger_row,
                                  actual->body.capture.trigger_row);
                TEST_ASSERT_EQUAL(expected->body.capture.trigger_kind,
                                  actual->body.capture.trigger_kind);
                TEST_ASSERT_EQUAL_FLOAT(expected->body.capture.trigger_level,
                                        actual->body.capture.trigger_level);
                TEST_ASSERT_EQUAL(expected->body.capture.pre_percent,
                                  actual->body.capture.pre_percent);
                break;
            case 33:
                TEST_ASSERT_EQUAL(expected->body.samples.capture_id,
                                  actual->body.samples.capture_id);
                TEST_ASSERT_EQUAL(expected->body.samples.index, actual->body.samples.index);
                TEST_ASSERT_EQUAL(expected->body.samples.last, actual->body.samples.last);
                TEST_ASSERT_EQUAL(expected->body.samples.data.size, actual->body.samples.data.size);
                TEST_ASSERT_EQUAL_UINT8_ARRAY(expected->body.samples.data.bytes,
                                              actual->body.samples.data.bytes,
                                              expected->body.samples.data.size);
                TEST_ASSERT_EQUAL(expected->body.samples.trigger_sample,
                                  actual->body.samples.trigger_sample);
                break;
            case 34:
                TEST_ASSERT_EQUAL(expected->body.log.records.size, actual->body.log.records.size);
                TEST_ASSERT_EQUAL_UINT8_ARRAY(expected->body.log.records.bytes,
                                              actual->body.log.records.bytes,
                                              expected->body.log.records.size);
                TEST_ASSERT_EQUAL(expected->body.log.lost, actual->body.log.lost);
                break;
            case 35:
                TEST_ASSERT_EQUAL(expected->body.set_log_levels.levels.size,
                                  actual->body.set_log_levels.levels.size);
                TEST_ASSERT_EQUAL_UINT8_ARRAY(expected->body.set_log_levels.levels.bytes,
                                              actual->body.set_log_levels.levels.bytes,
                                              expected->body.set_log_levels.levels.size);
                break;
            case 36:
                break;
            case 37:
                TEST_ASSERT_EQUAL(expected->body.black_box.records.size,
                                  actual->body.black_box.records.size);
                TEST_ASSERT_EQUAL_UINT8_ARRAY(expected->body.black_box.records.bytes,
                                              actual->body.black_box.records.bytes,
                                              expected->body.black_box.records.size);
                TEST_ASSERT_EQUAL(expected->body.black_box.reset_reason,
                                  actual->body.black_box.reset_reason);
                TEST_ASSERT_EQUAL(expected->body.black_box.boot_count,
                                  actual->body.black_box.boot_count);
                break;
            case 38:
                TEST_ASSERT_EQUAL(expected->body.breakpoint.protothread,
                                  actual->body.breakpoint.protothread);
                TEST_ASSERT_EQUAL(expected->body.breakpoint.position,
                                  actual->body.breakpoint.position);
                TEST_ASSERT_EQUAL(expected->body.breakpoint.condition.size,
                                  actual->body.breakpoint.condition.size);
                TEST_ASSERT_EQUAL_UINT8_ARRAY(expected->body.breakpoint.condition.bytes,
                                              actual->body.breakpoint.condition.bytes,
                                              expected->body.breakpoint.condition.size);
                TEST_ASSERT_EQUAL(expected->body.breakpoint.count, actual->body.breakpoint.count);
                TEST_ASSERT_EQUAL(expected->body.breakpoint.log_only,
                                  actual->body.breakpoint.log_only);
                break;
            case 39:
                TEST_ASSERT_EQUAL(expected->body.remove_breakpoint.id,
                                  actual->body.remove_breakpoint.id);
                break;
            case 40:
                TEST_ASSERT_EQUAL(expected->body.watchpoint.network,
                                  actual->body.watchpoint.network);
                TEST_ASSERT_EQUAL(expected->body.watchpoint.compare,
                                  actual->body.watchpoint.compare);
                TEST_ASSERT_EQUAL_FLOAT(expected->body.watchpoint.value,
                                        actual->body.watchpoint.value);
                TEST_ASSERT_EQUAL(expected->body.watchpoint.action, actual->body.watchpoint.action);
                TEST_ASSERT_EQUAL(expected->body.watchpoint.has_capture,
                                  actual->body.watchpoint.has_capture);
                TEST_ASSERT_EQUAL(expected->body.watchpoint.capture.rows,
                                  actual->body.watchpoint.capture.rows);
                TEST_ASSERT_EQUAL(expected->body.watchpoint.capture.analog,
                                  actual->body.watchpoint.capture.analog);
                TEST_ASSERT_EQUAL(expected->body.watchpoint.capture.rate_hz,
                                  actual->body.watchpoint.capture.rate_hz);
                TEST_ASSERT_EQUAL(expected->body.watchpoint.capture.duration_ms,
                                  actual->body.watchpoint.capture.duration_ms);
                TEST_ASSERT_EQUAL(expected->body.watchpoint.capture.trigger_row,
                                  actual->body.watchpoint.capture.trigger_row);
                TEST_ASSERT_EQUAL(expected->body.watchpoint.capture.trigger_kind,
                                  actual->body.watchpoint.capture.trigger_kind);
                TEST_ASSERT_EQUAL_FLOAT(expected->body.watchpoint.capture.trigger_level,
                                        actual->body.watchpoint.capture.trigger_level);
                TEST_ASSERT_EQUAL(expected->body.watchpoint.capture.pre_percent,
                                  actual->body.watchpoint.capture.pre_percent);
                break;
            case 41:
                TEST_ASSERT_EQUAL(expected->body.step.protothread, actual->body.step.protothread);
                break;
            case 42:
                TEST_ASSERT_EQUAL(expected->body.resume.protothread,
                                  actual->body.resume.protothread);
                break;
            case 43:
                TEST_ASSERT_EQUAL(expected->body.pause.protothread, actual->body.pause.protothread);
                break;
            case 44:
                TEST_ASSERT_EQUAL(expected->body.stopped_at.protothread,
                                  actual->body.stopped_at.protothread);
                TEST_ASSERT_EQUAL(expected->body.stopped_at.position,
                                  actual->body.stopped_at.position);
                TEST_ASSERT_EQUAL(expected->body.stopped_at.reason, actual->body.stopped_at.reason);
                break;
            case 45:
                TEST_ASSERT_EQUAL(expected->body.read_variables.protothread,
                                  actual->body.read_variables.protothread);
                break;
            case 46:
                TEST_ASSERT_EQUAL(expected->body.variables.stack_count,
                                  actual->body.variables.stack_count);
                TEST_ASSERT_EQUAL(expected->body.variables.stack[0],
                                  actual->body.variables.stack[0]);
                TEST_ASSERT_EQUAL(expected->body.variables.locals_count,
                                  actual->body.variables.locals_count);
                TEST_ASSERT_EQUAL(expected->body.variables.locals[0],
                                  actual->body.variables.locals[0]);
                TEST_ASSERT_EQUAL(expected->body.variables.globals_count,
                                  actual->body.variables.globals_count);
                TEST_ASSERT_EQUAL(expected->body.variables.globals[0],
                                  actual->body.variables.globals[0]);
                break;
            case 47:
                TEST_ASSERT_EQUAL(expected->body.read_setting.key, actual->body.read_setting.key);
                TEST_ASSERT_EQUAL(expected->body.read_setting.value.size,
                                  actual->body.read_setting.value.size);
                TEST_ASSERT_EQUAL_UINT8_ARRAY(expected->body.read_setting.value.bytes,
                                              actual->body.read_setting.value.bytes,
                                              expected->body.read_setting.value.size);
                break;
            case 48:
                TEST_ASSERT_EQUAL(expected->body.write_setting.key, actual->body.write_setting.key);
                TEST_ASSERT_EQUAL(expected->body.write_setting.value.size,
                                  actual->body.write_setting.value.size);
                TEST_ASSERT_EQUAL_UINT8_ARRAY(expected->body.write_setting.value.bytes,
                                              actual->body.write_setting.value.bytes,
                                              expected->body.write_setting.value.size);
                break;
            case 49:
                TEST_ASSERT_EQUAL(expected->body.factory_reset.confirm,
                                  actual->body.factory_reset.confirm);
                break;
            case 50:
                TEST_ASSERT_EQUAL(expected->body.firmware_begin.total_size,
                                  actual->body.firmware_begin.total_size);
                TEST_ASSERT_EQUAL_UINT8_ARRAY(expected->body.firmware_begin.sha256,
                                              actual->body.firmware_begin.sha256,
                                              sizeof expected->body.firmware_begin.sha256);
                TEST_ASSERT_EQUAL_STRING(expected->body.firmware_begin.hardware,
                                         actual->body.firmware_begin.hardware);
                TEST_ASSERT_EQUAL_STRING(expected->body.firmware_begin.version,
                                         actual->body.firmware_begin.version);
                break;
            case 51:
                TEST_ASSERT_EQUAL(expected->body.firmware_chunk.index,
                                  actual->body.firmware_chunk.index);
                TEST_ASSERT_EQUAL(expected->body.firmware_chunk.data.size,
                                  actual->body.firmware_chunk.data.size);
                TEST_ASSERT_EQUAL_UINT8_ARRAY(expected->body.firmware_chunk.data.bytes,
                                              actual->body.firmware_chunk.data.bytes,
                                              expected->body.firmware_chunk.data.size);
                TEST_ASSERT_EQUAL(expected->body.firmware_chunk.crc32,
                                  actual->body.firmware_chunk.crc32);
                break;
            case 52:
                break;
            case 53:
                break;
            case 54:
                TEST_ASSERT_EQUAL_UINT64(expected->body.pong.time_us, actual->body.pong.time_us);
                break;
            case 55:
                TEST_ASSERT_EQUAL_FLOAT(expected->body.power.vport_v, actual->body.power.vport_v);
                TEST_ASSERT_EQUAL_FLOAT(expected->body.power.vport_a, actual->body.power.vport_a);
                TEST_ASSERT_EQUAL(expected->body.power.source, actual->body.power.source);
                TEST_ASSERT_EQUAL(expected->body.power.enabled, actual->body.power.enabled);
                TEST_ASSERT_EQUAL(expected->body.power.user_limit_ma,
                                  actual->body.power.user_limit_ma);
                TEST_ASSERT_EQUAL(expected->body.power.fixed_limit_ma,
                                  actual->body.power.fixed_limit_ma);
                break;
            case 56:
                TEST_ASSERT_EQUAL(expected->body.restart.safe_mode, actual->body.restart.safe_mode);
                break;
            case 57:
                break;
            case 58:
                TEST_ASSERT_EQUAL(expected->body.board_list.boards_count,
                                  actual->body.board_list.boards_count);
                TEST_ASSERT_EQUAL_UINT64(expected->body.board_list.boards[0].unique_id,
                                         actual->body.board_list.boards[0].unique_id);
                TEST_ASSERT_EQUAL(expected->body.board_list.boards[0].node,
                                  actual->body.board_list.boards[0].node);
                TEST_ASSERT_EQUAL_STRING(expected->body.board_list.boards[0].name,
                                         actual->body.board_list.boards[0].name);
                TEST_ASSERT_EQUAL_STRING(expected->body.board_list.boards[0].firmware,
                                         actual->body.board_list.boards[0].firmware);
                TEST_ASSERT_EQUAL(expected->body.board_list.boards[0].isa_major,
                                  actual->body.board_list.boards[0].isa_major);
                TEST_ASSERT_EQUAL(expected->body.board_list.boards[0].isa_minor,
                                  actual->body.board_list.boards[0].isa_minor);
                TEST_ASSERT_EQUAL(expected->body.board_list.boards[0].api_level,
                                  actual->body.board_list.boards[0].api_level);
                TEST_ASSERT_EQUAL(expected->body.board_list.boards[0].state,
                                  actual->body.board_list.boards[0].state);
                TEST_ASSERT_EQUAL(expected->body.board_list.boards[0].quota_ma,
                                  actual->body.board_list.boards[0].quota_ma);
                break;
            case 59:
                TEST_ASSERT_EQUAL(expected->body.error.code, actual->body.error.code);
                TEST_ASSERT_EQUAL_STRING(expected->body.error.text, actual->body.error.text);
                break;
            case 60:
                TEST_ASSERT_EQUAL(expected->body.recorder.networks_count,
                                  actual->body.recorder.networks_count);
                TEST_ASSERT_EQUAL(expected->body.recorder.networks[0],
                                  actual->body.recorder.networks[0]);
                TEST_ASSERT_EQUAL(expected->body.recorder.duration_s,
                                  actual->body.recorder.duration_s);
                TEST_ASSERT_EQUAL(expected->body.recorder.start, actual->body.recorder.start);
                break;
            case 61:
                TEST_ASSERT_EQUAL(expected->body.read_recorder.from_index,
                                  actual->body.read_recorder.from_index);
                break;
            case 62:
                TEST_ASSERT_EQUAL(expected->body.exit_safe_mode.confirm,
                                  actual->body.exit_safe_mode.confirm);
                break;
            default:
                break;
        }
    }
}
