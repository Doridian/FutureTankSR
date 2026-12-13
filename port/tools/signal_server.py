#!/usr/bin/env python3
"""A signaling server that speaks matchbox's protocol (docs/NETPLAY.md,
"Transport"), for the netplay tests and a match on one's own network:
matchbox_server's full-mesh rooms, in Python's standard library alone.

  signal_server.py [--host 127.0.0.1] [--port 3536] [-v]

A peer joins room NAME by opening a websocket at ws://HOST:PORT/NAME (a
query, such as matchbox's ?next=N, is ignored: one room per name).  It is
sent {"IdAssigned": id}; the peers already in the room are sent
{"NewPeer": id} (and make the offers); {"Signal": {"receiver": id, "data":
D}} from a peer reaches the receiver as {"Signal": {"sender": id, "data":
D}}; "KeepAlive" is ignored; a peer that leaves is {"PeerLeft": id} to the
others.  With --port 0 the system picks the port; either way the first
line on stdout is "listening on PORT".
"""
import argparse
import asyncio
import base64
import hashlib
import json
import struct
import sys
import uuid

GUID = "258EAFA5-E914-47DA-95CA-C5AB0DC85B11"
rooms = {}          # name: {id: Peer}
verbose = False


def log(*a):
    if verbose:
        print(*a, file=sys.stderr, flush=True)


class Peer:
    def __init__(self, writer, room):
        self.id = str(uuid.uuid4())
        self.writer = writer
        self.room = room

    def send(self, obj):
        data = json.dumps(obj, separators=(",", ":")).encode()
        n = len(data)
        if n < 126:
            head = struct.pack("!BB", 0x81, n)
        elif n < 65536:
            head = struct.pack("!BBH", 0x81, 126, n)
        else:
            head = struct.pack("!BBQ", 0x81, 127, n)
        try:
            self.writer.write(head + data)
        except Exception:
            pass


async def read_frame(reader):
    """(fin, opcode, payload)"""
    b0, b1 = await reader.readexactly(2)
    n = b1 & 0x7F
    if n == 126:
        n = struct.unpack("!H", await reader.readexactly(2))[0]
    elif n == 127:
        n = struct.unpack("!Q", await reader.readexactly(8))[0]
    if n > 1 << 20:
        raise ValueError("a frame too big")
    mask = await reader.readexactly(4) if b1 & 0x80 else None
    data = bytearray(await reader.readexactly(n))
    if mask:
        for i in range(n):
            data[i] ^= mask[i & 3]
    return b0 & 0x80, b0 & 0x0F, bytes(data)


async def handle(reader, writer):
    peer = None
    try:
        request = await reader.readuntil(b"\r\n\r\n")
        lines = request.decode("latin-1").split("\r\n")
        parts = lines[0].split(" ")
        headers = {}
        for line in lines[1:]:
            if ":" in line:
                k, v = line.split(":", 1)
                headers[k.strip().lower()] = v.strip()
        key = headers.get("sec-websocket-key")
        if len(parts) < 2 or not key or "websocket" not in headers.get("upgrade", "").lower():
            writer.write(b"HTTP/1.1 400 Bad Request\r\nContent-Length: 0\r\n\r\n")
            return
        room = parts[1].split("?", 1)[0].strip("/") or "default"
        accept = base64.b64encode(hashlib.sha1((key + GUID).encode()).digest()).decode()
        writer.write(("HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
                      "Sec-WebSocket-Accept: %s\r\n\r\n" % accept).encode())
        peer = Peer(writer, room)
        peers = rooms.setdefault(room, {})
        peer.send({"IdAssigned": peer.id})
        for other in peers.values():
            other.send({"NewPeer": peer.id})
        peers[peer.id] = peer
        log("%s joined %s (%d there)" % (peer.id, room, len(peers)))
        buf, buf_op = b"", 0
        while True:
            fin, op, data = await read_frame(reader)
            if op == 8:
                writer.write(b"\x88\x00")
                break
            if op == 9:
                writer.write(struct.pack("!BB", 0x8A, len(data)) + data if len(data) < 126 else b"")
                continue
            if op == 10:
                continue
            if op != 0:
                buf, buf_op = b"", op
            buf += data
            if not fin:
                continue
            if buf_op != 1:
                continue
            try:
                msg = json.loads(buf.decode())
            except ValueError:
                log("%s: not JSON" % peer.id)
                continue
            if isinstance(msg, dict) and isinstance(msg.get("Signal"), dict):
                s = msg["Signal"]
                to = peers.get(s.get("receiver"))
                if to:
                    to.send({"Signal": {"sender": peer.id, "data": s.get("data")}})
                else:
                    log("%s: no peer %s" % (peer.id, s.get("receiver")))
    except (asyncio.IncompleteReadError, ConnectionError, ValueError):
        pass
    finally:
        if peer:
            peers = rooms.get(peer.room, {})
            peers.pop(peer.id, None)
            for other in peers.values():
                other.send({"PeerLeft": peer.id})
            if not peers:
                rooms.pop(peer.room, None)
            log("%s left %s" % (peer.id, peer.room))
        try:
            writer.close()
        except Exception:
            pass


async def main():
    global verbose
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--host", default="127.0.0.1")
    ap.add_argument("--port", type=int, default=3536)
    ap.add_argument("-v", action="store_true", help="log the peers joining and leaving")
    a = ap.parse_args()
    verbose = a.v
    server = await asyncio.start_server(handle, a.host, a.port)
    print("listening on %d" % server.sockets[0].getsockname()[1], flush=True)
    async with server:
        await server.serve_forever()


if __name__ == "__main__":
    try:
        asyncio.run(main())
    except KeyboardInterrupt:
        pass
