#!/usr/bin/env python3
"""假平台：按 1webvideo 的接口答复，供开发和测试使用，不连接真实设备。

视频来自 --zlm 指定的流媒体服务（转发），或 --flv-dir 里录好的 h264.flv、h265.flv（循环播放）。
测试控制：POST /test/{expire|password|offline|online|cut|finish}；GET /test/log 返回收到的请求。
"""
import argparse, base64, hashlib, http.client, json, os, re, ssl, subprocess, tempfile, threading, time, uuid
from datetime import datetime
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import parse_qs, urlparse

p = argparse.ArgumentParser()
p.add_argument("--port", type=int, default=0)
p.add_argument("--zlm", help="如 127.0.0.1:28080")
p.add_argument("--flv-dir")
p.add_argument("--channels", type=int, default=8, help="每台设备的通道数")
p.add_argument("--devices", type=int, default=3)
p.add_argument("--role", default="OPERATOR")
p.add_argument("--h265-every", type=int, default=3, help="每隔几个通道有一个 H.265；0 表示没有")
A = p.parse_args()

NAMES = ["大门", "前厅", "停车场", "一号仓库", "装卸区", "东走廊", "侧门", "二号仓库"]
LOCK = threading.Lock()
S = {"password": "test1234", "tokens": set(), "offline": set(), "plays": {}, "log": [], "views": 0, "cut": 0}
SOCKETS = []


def tree():
    out = []
    for d in range(1, A.devices + 1):
        out.append({"device": {"id": d, "gbId": f"3402000000118{d:07}", "displayName": f"{d} 号录像机", "enabled": True,
                               "online": d not in S["offline"], "streamSelect": "NONE" if d == 2 else "STREAMPROFILE"},
                    "channels": [{"id": d * 100 + c, "deviceId": d, "gbId": f"3402000000132{d:03}{c:04}", "online": True,
                                  "displayName": (NAMES[c] if c < 8 else f"通道 {c + 1}") + ("" if d == 1 else f" {d}")} for c in range(A.channels)]})
    return out


def push(kind, data):
    b = json.dumps({"type": kind, "data": data}).encode()
    frame = bytes([0x81]) + (bytes([len(b)]) if len(b) < 126 else bytes([126]) + len(b).to_bytes(2, "big")) + b
    for s in list(SOCKETS):
        try:
            s.sendall(frame)
        except OSError:
            SOCKETS.remove(s)


class H(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"

    def log_message(self, *a):
        pass

    def send(self, status, body=None):
        data = b"" if body is None else json.dumps(body, ensure_ascii=False).encode()
        self.send_response(status)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)

    def do_any(self):
        u = urlparse(self.path)
        q = {k: v[0] for k, v in parse_qs(u.query).items()}
        n = int(self.headers.get("Content-Length") or 0)
        body = json.loads(self.rfile.read(n)) if n else {}
        path, method = u.path, self.command
        if path == "/test/log":
            return self.send(200, {"log": S["log"], "views": S["views"]})
        if path.startswith("/test/"):
            return self.control(path[6:], body)
        if path == "/ws/events":
            return self.events()
        if path.startswith("/media/rtp/"):
            return self.media(path[11:], q.get("token"))
        S["log"].append({"t": time.time(), "method": method, "path": self.path, "body": {k: v for k, v in body.items() if k != "password"}})
        if path == "/api/auth/login":
            if body.get("password") != S["password"]:
                return self.send(401, {"message": "用户名或密码错误"})
            token = uuid.uuid4().hex
            S["tokens"].add(token)
            return self.send(200, {"token": token, "username": body["username"], "role": A.role})
        if (self.headers.get("Authorization") or "")[7:] not in S["tokens"]:
            return self.send(401)
        if path == "/api/auth/logout":
            S["tokens"].discard(self.headers["Authorization"][7:])
            return self.send(200)
        if path == "/api/channels/tree":
            return self.send(200, tree())
        if m := re.fullmatch(r"/api/play/(\d+)", path):
            c = int(m[1])
            if c // 100 in S["offline"]:
                return self.send(409, {"message": "设备离线，请等设备恢复后重试"})
            return self.issue(f"live_{c}_{q.get('stream', 'main')}", c)
        if re.fullmatch(r"/api/records/\d+", path):
            d = q["date"]
            if d == "2020-01-01":
                return self.send(200, {"items": [], "complete": True})
            return self.send(200, {"complete": True, "items": [{"start": f"{d}T{a}", "end": f"{d}T{b}"} for a, b in
                                                              [("00:00:00", "06:12:00"), ("08:00:00", "13:35:00"), ("14:02:00", "21:30:00")]]})
        if path == "/api/playback" and method == "POST":
            return self.issue("pb_" + uuid.uuid4().hex, body["channelId"])
        if path.startswith("/api/playback"):
            return self.send(200)
        if re.fullmatch(r"/api/ptz/\d+", path):
            return self.send(200 if A.role != "VIEWER" else 403)
        if re.fullmatch(r"/api/devices/\d+/sync", path):
            return self.send(200)
        self.send(404)

    do_GET = do_POST = do_PUT = do_DELETE = do_any

    def issue(self, stream, channel):
        token = uuid.uuid4().hex
        S["plays"][token] = (stream, channel)
        self.send(200, {"stream": stream, "token": token, "wsFlv": f"/media/rtp/{stream}.live.flv?token={token}"})

    def control(self, what, body):
        if what == "expire":
            S["tokens"].clear()
        elif what == "password":
            S["password"] = body["password"]
        elif what in ("offline", "online"):
            (S["offline"].add if what == "offline" else S["offline"].discard)(body["device"])
            push("device", {"id": body["device"]})
        elif what == "cut":
            S["cut"] += 1
        elif what == "finish":
            for s, _ in S["plays"].values():
                if s.startswith("pb_"):
                    push("playback-finished", {"stream": s})
        self.send(200)

    def events(self):
        key = self.headers["Sec-WebSocket-Key"] + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11"
        self.send_response(101)
        self.send_header("Upgrade", "websocket")
        self.send_header("Connection", "Upgrade")
        self.send_header("Sec-WebSocket-Accept", base64.b64encode(hashlib.sha1(key.encode()).digest()).decode())
        self.end_headers()
        self.close_connection = True

        def frame():
            h = self.rfile.read(2)
            if len(h) < 2:
                return None, b""
            n = h[1] & 127
            if n == 126:
                n = int.from_bytes(self.rfile.read(2), "big")
            mask, data = self.rfile.read(4), self.rfile.read(n)
            return h[0] & 15, bytes(b ^ mask[i % 4] for i, b in enumerate(data))

        _, token = frame()
        if token.decode() not in S["tokens"]:
            self.connection.sendall(b"\x88\x02" + (4401).to_bytes(2, "big"))
            return
        SOCKETS.append(self.connection)
        ready = b'{"type":"ready","data":{}}'
        self.connection.sendall(bytes([0x81, len(ready)]) + ready)
        while True:
            op, data = frame()
            if op in (None, 8):
                break
            if op == 9:
                self.connection.sendall(bytes([0x8A, len(data)]) + data)
        if self.connection in SOCKETS:
            SOCKETS.remove(self.connection)

    def media(self, name, token):
        stream, channel = S["plays"].get(token, ("", 0))
        if name != stream + ".live.flv":
            return self.send(401)
        self.close_connection = True
        codec = "h265" if A.h265_every and channel % A.h265_every == 2 else "h264"
        with LOCK:
            S["views"] += 1
        cut = S["cut"]
        try:
            self.send_response(200)
            self.send_header("Content-Type", "video/x-flv")
            self.send_header("Transfer-Encoding", "chunked")
            self.end_headers()
            for data in self.zlm(codec) if A.zlm else self.file(codec):
                if S["cut"] != cut or channel // 100 in S["offline"]:
                    break
                self.wfile.write(b"%x\r\n%s\r\n" % (len(data), data))
        except OSError:
            pass
        finally:
            with LOCK:
                S["views"] -= 1

    def zlm(self, codec):
        c = http.client.HTTPConnection(A.zlm, timeout=10)
        c.request("GET", f"/rtp/{codec}.live.flv")
        r = c.getresponse()
        try:
            while data := r.read1(65536):
                yield data
        finally:
            c.close()

    def file(self, codec):
        d = open(os.path.join(A.flv_dir, codec + ".flv"), "rb").read()
        yield d[:13]
        tags, i = [], 13
        while i + 11 <= len(d):
            n = int.from_bytes(d[i + 1:i + 4], "big")
            if i + 15 + n > len(d):
                break
            tags.append((d[i + 7] << 24 | int.from_bytes(d[i + 4:i + 7], "big"), d[i:i + 15 + n]))
            i += 15 + n
        first = min(t for t, _ in tags if t > 0)
        span = max(t for t, _ in tags) - first + 40
        begin, base = time.time(), 0
        while True:
            for t, b in tags:
                if t == 0 and base:
                    continue
                ts = max(t - first, 0) + base
                wait = begin + ts / 1000 - time.time()
                if wait > 0:
                    time.sleep(wait)
                yield b[:4] + (ts & 0xFFFFFF).to_bytes(3, "big") + bytes([ts >> 24 & 255]) + b[8:]
            base += span


srv = ThreadingHTTPServer(("127.0.0.1", A.port), H)
srv.daemon_threads = True
tmp = tempfile.mkdtemp()
subprocess.run(["openssl", "req", "-x509", "-newkey", "rsa:2048", "-nodes", "-days", "30", "-subj", "/CN=gbplayer-test",
                "-keyout", tmp + "/k.pem", "-out", tmp + "/c.pem"], check=True, capture_output=True)
ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
ctx.load_cert_chain(tmp + "/c.pem", tmp + "/k.pem")
# 握手放到各连接自己的线程里做，否则一个慢连接会挡住所有人
srv.socket = ctx.wrap_socket(srv.socket, server_side=True, do_handshake_on_connect=False)
print(json.dumps({"port": srv.server_address[1], "time": datetime.now().isoformat()}), flush=True)
srv.serve_forever()
