"""Bounded drain for an exclusive native-USB Flow bench connection.

Client.receive consumes one byte, not one whole message. Sleeping after each
receive throttles the stream. Call this between experiments, alongside keepalive;
never run a second reader on the same connection. No commands or resets here.
"""


def drain_available(client, limit=4096):
    if type(limit) is not int or not 1 <= limit <= 4096:
        raise ValueError('drain limit must be 1..4096 bytes')
    count = min(limit, client.serial.in_waiting)
    for _ in range(count):
        client.receive()
    return count
