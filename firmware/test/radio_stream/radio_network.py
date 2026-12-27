"""Real socket/production Client over existing multi-firmware CAN fixtures.

Only recv drives cooperative firmware time. No bytes/proofs/replies are modeled;
the actual kernel socket and shared POSIX/lwIP pump carry every radio frame.
This clock coupling is software integration evidence, not physical RF timing.
"""

import select
import socket
from unittest import mock


class DrivenSocket:
    def __init__(self, connection, network):
        self.connection = connection
        self.network = network

    def settimeout(self, value):
        self.connection.settimeout(value)

    def sendall(self, data):
        self.connection.sendall(data)

    def recv(self, size):
        if not select.select([self.connection], [], [], 0)[0]:
            self.network.tick()
        if not select.select([self.connection], [], [], 0)[0]:
            raise socket.timeout()
        return self.connection.recv(size)

    def close(self):
        self.connection.close()


def create_network(base, binary, Board, fault=None, transport="tcp"):
    if transport == "ble":
        from ble_radio_network import create_network as create_ble

        return create_ble(base, binary, Board, fault)
    if transport != "tcp":
        raise ValueError("unknown network radio transport")

    class RadioNetwork(base):
        def __init__(self):
            self.radio_owner = False
            self.client = None
            self.code = None
            super().__init__(binary, Board, fault)

        def collect(self, board):
            super().collect(board)
            if self.radio_owner and board is self.boards[0]:
                assert not board.usb, "radio reply leaked to unplugged gateway USB"

        def disconnect_gateway(self):
            self.command(self.boards[0], "RADIO_CUT")

        def open_radio(self, cli, proto, board=0, notify=lambda _: None):
            if self.code is None:
                # USB provisioning is itself real Flow, not direct secret/HAL
                # mutation. Only this fixture's local code receives the code.
                import importlib

                peer = importlib.import_module("test_network_peer")
                usb = cli.Client(peer.Serial(self), proto, clock=self.clock, notify=lambda _: None)
                assert usb.hello(gateway_only=True).unique_id == self.a.uid
                self.run_for(3200000, usb)
                usb.radio_control(
                    "wifi", ssid="radio-can-fixture", password="temporary-test-code", port=3333
                )
                self.code = usb.radio_control("pair")["pairing_code"]
                usb.close()
                self.command(self.a, "USB_LINK 0")
                self.run_for(1000)
                self.a.usb.clear()
                self.command(self.a, "TCP_LISTEN")
                assert self.a.radio_port
                self.radio_owner = True
            if self.client:
                self.client.close()
            raw = socket.create_connection(("127.0.0.1", self.a.radio_port), timeout=3)
            # Constructor is unchanged production connect_tcp. The wrapper only
            # advances the same network while it waits on the real socket.
            try:
                with mock.patch.object(
                    cli.socket, "create_connection", return_value=DrivenSocket(raw, self)
                ):
                    client = cli.Client.connect_tcp(
                        "127.0.0.1",
                        self.a.radio_port,
                        proto,
                        self.a.uid,
                        self.code,
                        timeout=12,
                        board=board,
                        notify=notify,
                    )
            except BaseException:
                raw.close()
                raise
            client.clock = self.clock
            client.last_ping = self.clock()
            self.client = client
            return client

        def close(self):
            if self.client:
                self.client.close()
            super().close()

    return RadioNetwork()
