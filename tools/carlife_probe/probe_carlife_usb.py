#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Phase 0 PC-side CarLife over USB AOA verification probe (for Xiaomi CarWith / CarLife).

Purpose:
  Before porting CarLife to the Volvo IHU 3.2 (WinCE, where USB goes through the car's
  aoap.dll "AOA1:" driver rather than raw USB bulk), verify on a PC that:
    1) the phone supports AOA and switches with CarLife accessory identity
       (manufacturer="Baidu", model="CarLife", version="1.0.0");
    2) it re-enumerates as 18d1:2d00/2d01/... with a bulk IN/OUT interface;
    3) CarLife USB outer framing works with TWO separate bulk writes per frame
       (8-byte outer header, then inner frame body);
    4) CarLife 4.1 Xiaomi handshake (MD5 challenge + RSA/AES) and/or 3.0 plaintext
       handshake reach video streaming, audio PCM and touch backchannel.

Protocol byte layouts and message IDs cross-checked against:
  - fython/wheelplay (CarLifeUsbTransport.java, CarLifeSession.java, Wire.java,
    XiaomiHandshake.java, CarLifeAudioChannel.java, docs/CARLIFE_USB.md)
  - wangxso/mcarplay (MIT) Xiaomi CarLife 4.1 handshake flow
Written independently for local interoperability verification.

Only standard-library + pyusb + libusb-package + cryptography (for 4.1 RSA/AES).
"""
from __future__ import annotations

import argparse
import base64
import hashlib
import os
import queue
import shutil
import struct
import subprocess
import sys
import threading
import time
from pathlib import Path

# ---------------------------------------------------------------------------
# Constants
# ---------------------------------------------------------------------------
AOA_VID = 0x18D1
AOA_PIDS = {0x2D00, 0x2D01, 0x2D04, 0x2D05}

# Order matches the USB outer-frame channel numbers 1..7.
CHANNEL_PORTS = [7240, 8240, 9240, 9241, 9242, 9340, 9440]
PORT_TO_CHANNEL = {p: i + 1 for i, p in enumerate(CHANNEL_PORTS)}
COMMAND_PORTS = {7240, 9340, 9440}  # inner header: >HHI (8B); others: >III (12B)

# CarLife AOA six strings, wIndex 0..5 (index 0=manufacturer, 1=model, 3=version).
DEFAULT_AOA_STRINGS = [
    "Baidu",
    "CarLife",
    "CarLifeProbe",
    "1.0.0",
    "https://carlife.baidu.com",
    "CarLifeProbe",
]

MSG_VERSION_REQ = 0x18001       # 98305
MSG_VERSION_ACK = 0x10002       # 65538
MSG_HU_STATS = 0x18027          # 98343
MSG_MD_INFO = 0x10004           # 65540
MSG_HU_INFO = 0x18003           # 98307
MSG_CHALLENGE = 0x18048         # 98376
MSG_PROOF = 0x10049
MSG_PROOF_ACK = 0x1804A         # 98378
MSG_PHONE_ADMIT = 0x1004B
MSG_PHONE_ADMIT_ACK = 0x1804C   # 98380
MSG_FEATURE_REQ = 0x10051
MSG_FEATURES = 0x18052          # 98386 (also 3.0 features)
MSG_RSA_REQ = 0x1006A
MSG_RSA_REPLY = 0x1806B         # 98411
MSG_AES_SEED = 0x1006C
MSG_AES_SEED_ACK = 0x1806D      # 98413
MSG_ENCRYPT_READY = 0x1006E
MSG_FOREGROUND = 0x1001B
MSG_FG_ACK = 0x18025            # 98341
MSG_VIDEO_REQ = 0x18007         # 98311
MSG_ENCODER_CONFIRM = 0x10008   # 65544
MSG_VIDEO_START = 0x18009       # 98313
MSG_HEARTBEAT = 0x20002         # 131074

# Shared / 3.0 numeric values
# 65538=0x10002, 65540=0x10004, 65544=0x10008, 65551=0x1000F, 65611=0x1004B,
# 65617=0x10051, 65642=0x1002A. In 3.0 mtype 65611 (0x1004B) is AUTH_RESULT and
# mtype 65617 (0x10051) is the feature-request hint.

VIDEO_DATA_TYPE = 0x20001
TOUCH_DOWN = 0x68002            # 425986
TOUCH_UP = 0x68003              # 425987
TOUCH_MOVE = 0x68004            # 425988
TOUCH_GENERIC = 0x68001         # 425985
HARDKEY_MSG = 0x68008           # 425992

# Media audio
MEDIA_INIT, MEDIA_STOP, MEDIA_PAUSE, MEDIA_RESUME, MEDIA_DATA = (
    0x30001, 0x30002, 0x30003, 0x30004, 0x30006,
)
TTS_INIT, TTS_STOP, TTS_DATA = 0x40001, 0x40002, 0x40003


# ---------------------------------------------------------------------------
# Minimal protobuf wire helpers (big-endian framing + varint fields)
# ---------------------------------------------------------------------------
def varint(n: int) -> bytes:
    n &= (1 << 64) - 1
    out = bytearray()
    while True:
        b = n & 0x7F
        n >>= 7
        out.append(b | (0x80 if n else 0))
        if not n:
            return bytes(out)


def p_num(field: int, value: int) -> bytes:
    return varint(field << 3) + varint(value)


def p_bytes(field: int, data: bytes) -> bytes:
    return varint((field << 3) | 2) + varint(len(data)) + data


def p_str(field: int, text: str) -> bytes:
    return p_bytes(field, text.encode("utf-8"))


def read_varint(buf: bytes, pos: int) -> tuple[int, int]:
    result = 0
    shift = 0
    while shift < 64:
        if pos >= len(buf):
            raise ValueError("truncated varint")
        b = buf[pos]
        pos += 1
        result |= (b & 0x7F) << shift
        if not (b & 0x80):
            return result, pos
        shift += 7
    raise ValueError("varint overflow")


def pb_fields(data: bytes) -> dict[int, list]:
    """Return {field_id: [int_or_bytes, ...]} (wire types 0 and 2; skips 1 and 5)."""
    out: dict[int, list] = {}
    pos = 0
    n = len(data)
    while pos < n:
        tag, pos = read_varint(data, pos)
        fid, kind = tag >> 3, tag & 7
        if fid <= 0:
            raise ValueError("invalid field id 0")
        if kind == 0:
            val, pos = read_varint(data, pos)
        elif kind == 2:
            ln, pos = read_varint(data, pos)
            if ln > n - pos:
                raise ValueError("truncated bytes field")
            val = data[pos:pos + ln]
            pos += ln
        elif kind in (1, 5):
            size = 8 if kind == 1 else 4
            if pos + size > n:
                raise ValueError("truncated fixed field")
            pos += size
            continue
        else:
            raise ValueError(f"unsupported wire type {kind}")
        out.setdefault(fid, []).append(val)
    return out


def pb_first_int(data: bytes, field: int, default: int = -1) -> int:
    try:
        vals = pb_fields(data).get(field, [])
        return vals[0] if vals and isinstance(vals[0], int) else default
    except ValueError:
        return default


def pb_first_str(data: bytes, field: int) -> str:
    vals = pb_fields(data).get(field, [])
    for v in vals:
        if isinstance(v, (bytes, bytearray)):
            return bytes(v).decode("utf-8", errors="replace").strip()
    return ""


def inner_pack(port: int, msg_type: int, body: bytes) -> bytes:
    if port in COMMAND_PORTS:
        if len(body) > 65535:
            raise ValueError("command body too large")
        return struct.pack(">HHI", len(body), 0, msg_type) + body
    return struct.pack(">III", len(body), 0, msg_type) + body


def inner_unpack(port: int, inner: bytes) -> tuple[int, int, bytes]:
    if port in COMMAND_PORTS:
        if len(inner) < 8:
            raise ValueError("short command inner header")
        blen, seq, mtype = struct.unpack_from(">HHI", inner, 0)
        if blen != len(inner) - 8:
            raise ValueError(f"command inner length {blen} != {len(inner) - 8}")
        return mtype, seq, inner[8:]
    if len(inner) < 12:
        raise ValueError("short data inner header")
    blen, seq, mtype = struct.unpack_from(">III", inner, 0)
    if blen != len(inner) - 12:
        raise ValueError(f"data inner length {blen} != {len(inner) - 12}")
    return mtype, seq, inner[12:]


# ---------------------------------------------------------------------------
# Crypto helper (AES-ECB/PKCS5 for CarLife 4.1, RSA PKCS1v15 for AES seed)
# ---------------------------------------------------------------------------
class CryptoBox:
    def __init__(self) -> None:
        self.key: bytes | None = None
        self.rsa_private = None

    def gen_rsa(self) -> str:
        from cryptography.hazmat.primitives.asymmetric import rsa
        from cryptography.hazmat.primitives import serialization
        self.rsa_private = rsa.generate_private_key(public_exponent=65537, key_size=2048)
        der = self.rsa_private.public_key().public_bytes(
            encoding=serialization.Encoding.DER,
            format=serialization.PublicFormat.SubjectPublicKeyInfo,
        )
        return base64.b64encode(der).decode("ascii")

    def decrypt_seed(self, b64_cipher: str) -> bytes:
        from cryptography.hazmat.primitives.asymmetric import padding
        cipher = base64.b64decode(b64_cipher)
        key = self.rsa_private.decrypt(cipher, padding.PKCS1v15())
        if len(key) not in (16, 24, 32):
            raise ValueError(f"invalid AES key length {len(key)}")
        self.key = key
        return key

    def aes(self, data: bytes, encrypt: bool) -> bytes:
        if not self.key or not data:
            return data
        from cryptography.hazmat.primitives.ciphers import Cipher, algorithms, modes
        from cryptography.hazmat.primitives import padding
        if encrypt:
            p = padding.PKCS7(128).padder()
            padded = p.update(data) + p.finalize()
            enc = Cipher(algorithms.AES(self.key), modes.ECB()).encryptor()
            return enc.update(padded) + enc.finalize()
        dec = Cipher(algorithms.AES(self.key), modes.ECB()).decryptor()
        plain_padded = dec.update(data) + dec.finalize()
        u = padding.PKCS7(128).unpadder()
        return u.update(plain_padded) + u.finalize()


# ---------------------------------------------------------------------------
# USB link abstraction + AOA switching
# ---------------------------------------------------------------------------
class FakeLink:
    """In-memory USB link used by --self-test."""
    def __init__(self) -> None:
        self.writes: list[bytes] = []
        self.rx_queue: queue.Queue[bytes] = queue.Queue()
        self.closed = False

    def read_chunk(self, size: int, timeout_ms: int) -> bytes:
        try:
            return self.rx_queue.get(timeout=timeout_ms / 1000.0)
        except queue.Empty:
            return b""

    def write_bulk(self, data: bytes, timeout_ms: int = 2000) -> int:
        if self.closed:
            raise IOError("link closed")
        self.writes.append(bytes(data))
        return len(data)

    def close(self) -> None:
        self.closed = True


class PyUsbLink:
    def __init__(self, dev, intf, ep_in, ep_out) -> None:
        self.dev = dev
        self.intf = intf
        self.ep_in = ep_in
        self.ep_out = ep_out
        self.closed = False

    def read_chunk(self, size: int, timeout_ms: int) -> bytes:
        import usb.core
        try:
            return bytes(self.ep_in.read(size, timeout=timeout_ms))
        except usb.core.USBTimeoutError:
            return b""

    def write_bulk(self, data: bytes, timeout_ms: int = 2000) -> int:
        # Caller passes either the 8-byte outer header (written as one transfer) or
        # a slice of the inner body (aligned to 512-byte USB max-packet multiples).
        return int(self.ep_out.write(data, timeout=timeout_ms))

    def close(self) -> None:
        if self.closed:
            return
        self.closed = True
        import usb.util
        try:
            usb.util.release_interface(self.dev, self.intf)
        except Exception:
            pass
        try:
            self.dev.dispose_resources()
        except Exception:
            pass


def get_backend():
    import usb.backend.libusb1
    try:
        import libusb_package
        be = libusb_package.get_libusb1_backend()
        if be is not None:
            return be
    except ImportError:
        pass
    be = usb.backend.libusb1.get_backend()
    if be is None:
        raise RuntimeError("No libusb backend found; run: pip install pyusb libusb-package")
    return be


def is_accessory(dev) -> bool:
    return dev.idVendor == AOA_VID and dev.idProduct in AOA_PIDS


def safe_str(dev, idx: int) -> str:
    try:
        return dev.manufacturer if idx == 1 else (dev.product if idx == 2 else dev.serial_number)
    except Exception:
        return ""


def list_usb_devices(be) -> list:
    import usb.core
    devs = []
    for d in usb.core.find(find_all=True, backend=be):
        try:
            cls = d.bDeviceClass
            vid, pid = d.idVendor, d.idProduct
            mfg = safe_str(d, 1) if cls != 9 else ""
            prod = safe_str(d, 2) if cls != 9 else ""
            devs.append(d)
            print(f"  {vid:04x}:{pid:04x} class={cls:#04x} mfg={mfg!r} product={prod!r}"
                  + (" [ACCESSORY]" if is_accessory(d) else ""))
        except Exception as e:
            print(f"  <unreadable device: {e}>")
    return devs


KNOWN_PHONE_VIDS = {
    0x2717,  # Xiaomi / Redmi
    0x04E8,  # Samsung
    0x12D1,  # Huawei / Honor
    0x22D9,  # OPPO / Realme
    0x2A70,  # OnePlus
    0x2D95,  # vivo / iQOO
    0x0FCE,  # Sony
    0x22B8,  # Motorola / Lenovo
    0x19D2,  # ZTE / nubia / RedMagic
}


def looks_like_phone(dev) -> bool:
    """Strict phone heuristic for auto-selection (we send USB control writes to this device!).

    Requires known phone VID (or ADB interface subclass 0x42) AND not a pure audio/HID
    peripheral (e.g. Redmi USB speaker 2717:d009) AND not a named LED/RGB controller.
    Anything ambiguous must be selected explicitly with --vid/--pid.
    """
    try:
        prod = (dev.product or "") if dev.bDeviceClass != 9 else ""
    except Exception:
        prod = ""
    bad_words = ("LED", "AURA", "RGB", "AUDIO", "SPEAKER", "HEADSET", "MOUSE", "KEYBOARD",
                 "LIGHTING", "耳机", "音箱", "鼠标", "键盘")
    if any(w in prod.upper() for w in ("LED", "AURA", "RGB", "MOUSE", "KEYBOARD", "LIGHTING")):
        return False
    if any(w in prod for w in ("耳机", "音箱", "鼠标", "键盘")) or any(w in prod.upper() for w in ("SPEAKER", "HEADSET")):
        return False

    known_vid = dev.idVendor in KNOWN_PHONE_VIDS
    try:
        cfg = dev.get_active_configuration()
        classes = set()
        for intf in cfg:
            classes.add(intf.bInterfaceClass)
            # ADB interface is unmistakable (class 0xff, subclass 0x42).
            if intf.bInterfaceClass == 0xFF and intf.bInterfaceSubClass == 0x42:
                return True
            # PTP interface (class 6 subclass 1) is also a phone/camera interface.
            if intf.bInterfaceClass == 6 and intf.bInterfaceSubClass == 1:
                return True
        if not known_vid:
            return False
        if classes and classes <= {1, 3}:  # audio or HID only -> Xiaomi speaker / USB headset
            return False
        return known_vid
    except Exception:
        return known_vid


def find_candidate_phone(be, vid: int | None = None, pid: int | None = None):
    import usb.core
    matches = []
    for d in usb.core.find(find_all=True, backend=be):
        if d.bDeviceClass == 9:  # USB hub
            continue
        if vid is not None and d.idVendor != vid:
            continue
        if pid is not None and d.idProduct != pid:
            continue
        if vid is None and not is_accessory(d) and not looks_like_phone(d):
            continue
        matches.append(d)
    return matches


def fmt_dev(d) -> str:
    try:
        prod = d.product or ""
    except Exception:
        prod = ""
    return f"{d.idVendor:04x}:{d.idProduct:04x} ({prod})"


def open_bulk_link(dev) -> PyUsbLink:
    import usb.core
    import usb.util
    try:
        cfg = dev.get_active_configuration()
    except usb.core.USBError:
        dev.set_configuration()
        cfg = dev.get_active_configuration()

    chosen = None
    for intf in cfg:
        ep_in, ep_out = None, None
        for ep in intf:
            if usb.util.endpoint_type(ep.bmAttributes) != usb.util.ENDPOINT_TYPE_BULK:
                continue
            if usb.util.endpoint_direction(ep.bEndpointAddress) == usb.util.ENDPOINT_IN:
                ep_in = ep
            else:
                ep_out = ep
        if ep_in is not None and ep_out is not None:
            # Prefer the standard AOA interface (class 0xff, subclass 0xff, proto 0).
            if intf.bInterfaceClass == 0xFF and intf.bInterfaceSubClass == 0xFF and intf.bInterfaceProtocol == 0:
                chosen = (intf, ep_in, ep_out)
                break
            if chosen is None:
                chosen = (intf, ep_in, ep_out)
    if chosen is None:
        raise RuntimeError("No interface with both bulk IN and bulk OUT endpoints")

    intf, ep_in, ep_out = chosen
    inum = intf.bInterfaceNumber
    try:
        if dev.is_kernel_driver_active(inum):
            dev.detach_kernel_driver(inum)
    except (NotImplementedError, usb.core.USBError, AttributeError):
        pass
    usb.util.claim_interface(dev, inum)
    return PyUsbLink(dev, inum, ep_in, ep_out)


def describe_endpoints(link: PyUsbLink) -> str:
    return (f"bulk IN=0x{link.ep_in.bEndpointAddress:02x} (maxpkt={link.ep_in.wMaxPacketSize}), "
            f"bulk OUT=0x{link.ep_out.bEndpointAddress:02x} (maxpkt={link.ep_out.wMaxPacketSize}), "
            f"interface={link.intf}")


def aoa_switch(be, args, log) -> tuple[PyUsbLink, object]:
    """Switch a normal-mode phone to AOA with CarLife strings and open bulk link."""
    import usb.core

    candidates = find_candidate_phone(be, args.vid, args.pid)
    accessory_now = [d for d in candidates if is_accessory(d)]
    normal_now = [d for d in candidates if not is_accessory(d)]

    if args.aoa_only or not args.skip_switch:
        if accessory_now:
            log("Phone is ALREADY in accessory mode; skipping AOA switch")
            dev = accessory_now[0]
        else:
            if not normal_now:
                raise RuntimeError("No phone candidate found. Run --list, check USB cable/driver, or pass --vid/--pid.")
            if len(normal_now) > 1:
                desc = ", ".join(fmt_dev(d) for d in normal_now)
                raise RuntimeError(f"Multiple USB candidates ({desc}). Pass --vid 0xXXXX (and optionally --pid) to select one.")
            dev = normal_now[0]
            log(f"Target before AOA: {dev.idVendor:04x}:{dev.idProduct:04x}, opening device...")
            try:
                dev.ctrl_transfer(0xC0, 51, 0, 0, 2, timeout=2000)
            except usb.core.USBError as e:
                raise RuntimeError(
                    f"AOA GET_PROTOCOL failed ({e}). On Windows you must bind WinUSB with Zadig "
                    f"to this phone interface first (see tools/carlife_probe/README.md)."
                ) from e
            resp = bytes(dev.ctrl_transfer(0xC0, 51, 0, 0, 2, timeout=2000))
            proto = resp[0] | (resp[1] << 8)
            log(f"AOA GET_PROTOCOL -> version {proto} (raw {resp.hex()})")
            if proto < 1:
                raise RuntimeError("Phone does not support Android Open Accessory")
            strings = DEFAULT_AOA_STRINGS[:]
            strings[2] = "CarPlayPlusProbe"
            for idx, s in enumerate(strings):
                payload = s.encode("ascii") + b"\x00"
                n = dev.ctrl_transfer(0x40, 52, 0, idx, payload, timeout=2000)
                log(f"AOA SEND_STRING[{idx}] {s!r} -> {n}")
            n = dev.ctrl_transfer(0x40, 53, 0, 0, b"", timeout=2000)
            log(f"AOA ACCESSORY_START -> {n}; waiting for re-enumeration as 18d1:2d0x ...")
            dev = None
            deadline = time.monotonic() + 20.0
            while time.monotonic() < deadline:
                time.sleep(0.25)
                found = []
                for d in usb.core.find(find_all=True, backend=be):
                    if is_accessory(d):
                        found.append(d)
                if len(found) > 1:
                    raise RuntimeError("Multiple accessory-mode devices detected; connect only one phone.")
                if found:
                    dev = found[0]
                    break
            if dev is None:
                raise RuntimeError("Phone did not re-enumerate as 18d1:2d00/2d01 within 20s")

    log(f"Accessory device: {dev.idVendor:04x}:{dev.idProduct:04x}")
    try:
        link = open_bulk_link(dev)
    except usb.core.USBError as e:
        raise RuntimeError(
            f"Cannot open accessory bulk interface ({e}). On Windows bind WinUSB with Zadig "
            f"to device 18d1:2d01 interface 0 (leave interface 1 ADB alone)."
        ) from e
    log("Opened accessory link: " + describe_endpoints(link))
    return link, dev


# ---------------------------------------------------------------------------
# USB CarLife multiplexed transport (8B outer header + inner frame, split writes)
# ---------------------------------------------------------------------------
class UsbBus:
    def __init__(self, link, log, dump_dir: Path | None = None) -> None:
        self.link = link
        self.log = log
        self.write_lock = threading.Lock()
        self.rx_buf = bytearray()
        self.rx_lock = threading.Lock()
        self.queues: dict[int, queue.Queue] = {}
        for port in CHANNEL_PORTS:
            # Bound queues so a slow disk never stalls the USB bulk pump.
            self.queues[port] = queue.Queue(maxsize=(512 if port == 8240 else 128))
        self.running = True
        self.rx_thread: threading.Thread | None = None
        self.rx_raw_drops = 0
        self.bad_frames = 0
        self.resyncs = 0
        self.tx_count = 0
        self.rx_outer_count = 0
        self.stats_lock = threading.Lock()
        self.rx_file = open(dump_dir / "usb_rx_raw.bin", "wb") if dump_dir else None
        self.tx_file = open(dump_dir / "usb_tx_raw.bin", "wb") if dump_dir else None

    def start(self) -> None:
        self.rx_thread = threading.Thread(target=self._rx_loop, name="usb-rx", daemon=True)
        self.rx_thread.start()

    def stop(self) -> None:
        self.running = False
        try:
            self.link.close()
        except Exception:
            pass
        if self.rx_thread and self.rx_thread.is_alive():
            self.rx_thread.join(timeout=2.0)
        if self.rx_file:
            self.rx_file.close()
        if self.tx_file:
            self.tx_file.close()

    def _rx_loop(self) -> None:
        while self.running:
            try:
                chunk = self.link.read_chunk(16384, 500)
            except Exception as e:
                if self.running:
                    self.log(f"[usb] RX ended: {type(e).__name__}: {e}")
                break
            if not chunk:
                continue
            if self.rx_file:
                self.rx_file.write(chunk)
            self.feed_rx(chunk)

    def _plausible_header(self, pos: int) -> bool:
        ch, ilen = struct.unpack_from(">II", self.rx_buf, pos)
        return 1 <= ch <= 7 and 8 <= ilen <= (8 * 1024 * 1024 + 32)

    def feed_rx(self, data: bytes) -> list[tuple[int, int, int, bytes]]:
        """Append bytes and extract complete outer frames. Returns decoded packets.

        Outer header: >II (channel 1..7, inner_length). Inner frame parsed by inner_unpack.
        On corruption (e.g. driver-level extra bytes), resyncs to the next plausible header.
        """
        packets = []
        with self.rx_lock:
            self.rx_buf.extend(data)
            bad_streak = 0
            while True:
                if len(self.rx_buf) < 8:
                    break
                ch, ilen = struct.unpack_from(">II", self.rx_buf, 0)
                if self._plausible_header(0):
                    if len(self.rx_buf) < 8 + ilen:
                        break  # need more bytes
                    inner = bytes(self.rx_buf[8:8 + ilen])
                    del self.rx_buf[:8 + ilen]
                    port = CHANNEL_PORTS[ch - 1]
                    try:
                        mtype, seq, body = inner_unpack(port, inner)
                    except ValueError as e:
                        self.bad_frames += 1
                        self.log(f"[usb] BAD inner frame ch={ch} ilen={ilen}: {e}; resyncing")
                        # Drop outer header and search for next candidate from byte 1.
                        del self.rx_buf[:1]
                        bad_streak += 1
                        continue
                    bad_streak = 0
                    self.rx_outer_count += 1
                    packets.append((port, mtype, seq, body))
                    q = self.queues[port]
                    try:
                        q.put_nowait((mtype, seq, body))
                    except queue.Full:
                        # Never block USB RX: drop oldest queued item and count drop.
                        try:
                            q.get_nowait()
                            self.rx_raw_drops += 1
                        except queue.Empty:
                            pass
                        try:
                            q.put_nowait((mtype, seq, body))
                        except queue.Full:
                            pass
                else:
                    # Find next plausible outer header byte sequence quickly.
                    next_pos = -1
                    for cand in range(1, min(len(self.rx_buf) - 7, 65536)):
                        if self._plausible_header(cand):
                            next_pos = cand
                            break
                    self.resyncs += 1
                    bad_streak += 1
                    if next_pos < 0:
                        # No candidate found: keep last 7 bytes in case header straddles next read.
                        keep = min(len(self.rx_buf), 7)
                        del self.rx_buf[:len(self.rx_buf) - keep]
                        break
                    del self.rx_buf[:next_pos]
                    if bad_streak > 64:
                        # Too many consecutive bad frames; flush stale bytes.
                        self.rx_buf.clear()
                        break
        return packets

    def send_port(self, port: int, msg_type: int, body: bytes) -> None:
        inner = inner_pack(port, msg_type, body)
        self.send_inner(port, inner)

    def send_inner(self, port: int, inner: bytes) -> None:
        ch = PORT_TO_CHANNEL[port]
        outer = struct.pack(">II", ch, len(inner))
        with self.write_lock:
            if self.tx_file:
                self.tx_file.write(outer)
                self.tx_file.write(inner)
            # CRITICAL: never merge outer and inner into one bulk write. Android's accessory
            # fd reader can discard the remainder of a USB transfer past the header.
            n1 = self.link.write_bulk(outer, 2000)
            if n1 != len(outer):
                raise IOError(f"short outer header write: {n1}/8")
            off = 0
            while off < len(inner):
                # Keep body chunks multiples of 512 (USB full/high-speed max packet size).
                piece = inner[off:off + 16384]
                n = self.link.write_bulk(piece, 3000)
                if n <= 0:
                    raise IOError("bulk write returned 0 bytes")
                off += n
            self.tx_count += 1


# ---------------------------------------------------------------------------
# Handshake state machines: 3.0 plaintext and 4.1 Xiaomi (adapted flow)
# ---------------------------------------------------------------------------
def feature_entry(key: str, value: int) -> bytes:
    return p_bytes(2, p_str(1, key) + p_num(2, value))


def build_features(entries: list[tuple[str, int]], with_tail: bool = True) -> bytes:
    # XiaomiHandshake builds features without trailing field 3/4; Wire.features (3.0) includes them.
    body = p_num(1, len(entries)) + b"".join(feature_entry(k, v) for k, v in entries)
    if with_tail:
        body += p_num(3, 0) + p_str(4, "CarPlayPlusProbe")
    return body


def video_init_payload(w: int, h: int, xiaomi: bool) -> bytes:
    body = p_num(1, w) + p_num(2, h) + p_num(3, 30)
    return body if xiaomi else body + p_num(9, 1)


class HandshakeCore:
    """Protocol state machine. Pure logic + bus.send_port; testable without hardware."""

    def __init__(self, mode: str, w: int, h: int, send_cmd, log) -> None:
        # mode: "3.0" or "4.1"
        self.mode = mode
        self.xiaomi = mode == "4.1"
        self.w, self.h = w, h
        self.send_cmd = send_cmd  # fn(msg_type:int, payload:bytes, encrypt_now:bool)
        self.log = log
        self.crypto = CryptoBox()

        self.matched = False
        self.info_seen = False
        self.proof_accepted = False
        self.feature_requested = False
        self.features_sent = False
        self.admitted = False
        self.aes_seed_accepted = False
        self.ready = False            # phone sent ENCRYPT_READY (RX decryption boundary)
        self.video_requested = False
        self.streaming = False
        self.confirmed_w, self.confirmed_h = 0, 0

        self.brand = self.model = self.sdk = self.nonce = ""
        self.legacy_handshake_started = False
        self.legacy_features_due = 0.0
        self.legacy_video_due = 0.0

    def tx_encrypts(self) -> bool:
        # Xiaomi: TX encrypts as soon as the AES key arrives (0x1006C); plaintext before.
        return self.xiaomi and self.crypto.key is not None

    def on_video(self, mtype: int, payload: bytes) -> bytes | None:
        if self.xiaomi:
            if mtype != VIDEO_DATA_TYPE:
                return None
            return self.crypto.aes(payload, encrypt=False)
        return payload if payload else None

    def on_audio(self, port: int, mtype: int, payload: bytes) -> bytes:
        if not self.xiaomi:
            return payload
        # Xiaomi PcmHoldHelper protects INIT but writes mixed MEDIA PCM (0x30006) directly.
        if port == 9240 and mtype == MEDIA_DATA:
            return payload
        return self.crypto.aes(payload, encrypt=False)

    def on_command(self, mtype: int, raw_body: bytes, now: float) -> None:
        # RX decrypts only after ENCRYPT_READY boundary (plaintext in-flight messages allowed before it).
        body = self.crypto.aes(raw_body, encrypt=False) if (self.xiaomi and self.ready) else raw_body

        if self.xiaomi:
            self._on_xiaomi(mtype, body)
        else:
            self._on_legacy(mtype, body)

    def _on_xiaomi(self, mtype: int, body: bytes) -> None:
        if mtype == MSG_VERSION_ACK:  # 0x10002
            result = pb_first_int(body, 1, -1)
            if result == 0:
                raise RuntimeError("VERSION_REJECTED_41 (phone explicitly rejected 4.1; try --protocol 3.0)")
            if result != 1:
                self.log(f"[4.1] unexpected version ack result={result}")
                return
            if not self.matched:
                self.matched = True
                self.log("[4.1] VERSION_MATCHED 4.1")
                stats = (p_str(1, "carplay-plus-probe") + p_str(2, "0.1.0") + p_num(3, 1)
                         + p_str(4, "29999999") + p_num(5, 1) + p_num(6, 0) + p_num(7, 0))
                self.send_cmd(MSG_HU_STATS, stats, False)
        elif mtype == MSG_MD_INFO:  # 0x10004
            self.brand = pb_first_str(body, 4) or "Xiaomi"
            self.model = pb_first_str(body, 14) or "Phone"
            self.sdk = pb_first_str(body, 20) or "35"
            self.nonce = os.urandom(16).hex()
            self.info_seen = True
            self.log(f"[4.1] MD_INFO brand={self.brand} model={self.model} sdk={self.sdk}; send challenge")
            dev_info = p_str(1, "Android") + p_str(4, "CarPlayPlus") + p_str(14, "Xiaomi") + p_str(20, "CarWith")
            self.send_cmd(MSG_HU_INFO, dev_info, False)
            self.send_cmd(MSG_CHALLENGE, p_str(1, "2.0;" + self.nonce), False)
        elif mtype == MSG_PROOF:  # 0x10049
            proof = pb_first_str(body, 1)
            expect = hashlib.md5(
                ("CARLIFE" + self.brand + self.model + self.sdk + self.nonce).encode("utf-8")
            ).hexdigest()
            if proof.lower() == expect.lower():
                self.log("[4.1] PHONE_PROOF MD5 OK")
            else:
                self.log(f"[4.1] WARN phone proof mismatch got={proof} expected={expect}")
            self.proof_accepted = True
            self.nonce = ""
            self.send_cmd(MSG_PROOF_ACK, p_num(1, 1), False)
        elif mtype == MSG_FEATURE_REQ:  # 0x10051
            self.feature_requested = True
        elif mtype == MSG_PHONE_ADMIT:  # 0x1004B
            status = pb_first_int(body, 1, -1)
            if status == 1:
                self.admitted = True
                self.log("[4.1] PHONE_ADMITTED")
                self.send_cmd(MSG_PHONE_ADMIT_ACK, b"", False)
            else:
                raise RuntimeError(f"[4.1] phone admission rejected (status={status})")
        elif mtype == MSG_RSA_REQ:  # 0x1006A
            pub_b64 = self.crypto.gen_rsa()
            self.log("[4.1] RSA-2048 public key generated -> sending 0x1806B")
            self.send_cmd(MSG_RSA_REPLY, p_str(1, pub_b64), False)
        elif mtype == MSG_AES_SEED:  # 0x1006C
            b64_seed = pb_first_str(body, 1)
            self.crypto.decrypt_seed(b64_seed)
            self.aes_seed_accepted = True
            self.log(f"[4.1] AES-{len(self.crypto.key)*8} seed installed -> sending 0x1806D")
            self.send_cmd(MSG_AES_SEED_ACK, b"", True)
        elif mtype == MSG_ENCRYPT_READY:  # 0x1006E
            self.ready = True
            self.log("[4.1] ENCRYPT_READY received (encrypted command phase starts)")
        elif mtype == MSG_ENCODER_CONFIRM:  # 0x10008
            if not self.video_requested:
                self.log("[4.1] WARN encoder reply before video request, ignoring")
                return
            w, h, fps = (pb_first_int(body, 1, 0), pb_first_int(body, 2, 0), pb_first_int(body, 3, 0))
            self.confirmed_w, self.confirmed_h = w, h
            self.streaming = True
            self.log(f"[4.1] ENCODER_CONFIRMED {w}x{h}@{fps} -> sending VIDEO_START (0x18009)")
            self.send_cmd(MSG_VIDEO_START, b"", True)
        elif mtype == MSG_FOREGROUND:  # 0x1001B
            self.send_cmd(MSG_FG_ACK, b"", self.tx_encrypts())

        # Trigger rules mirroring the verified order constraints.
        if self.proof_accepted and self.feature_requested and not self.features_sent:
            self.features_sent = True
            entries = [
                ("CONTENT_ENCRYPTION", 1),
                ("DISABLE_RESOLUTION_OPTION", 1),
            ]
            # usb=True equivalent for this USB AOA probe:
            entries.append(("CONNECT_TYPE", 2))
            self.send_cmd(MSG_FEATURES, build_features(entries, with_tail=False), self.tx_encrypts())
            self.log("[4.1] FEATURES_SENT CONTENT_ENCRYPTION=1 DISABLE_RESOLUTION_OPTION=1 CONNECT_TYPE=2")

        if self.ready and self.admitted and not self.video_requested:
            self.video_requested = True
            self.log(f"[4.1] VIDEO_REQUESTED {self.w}x{self.h}@30 (0x18007)")
            self.send_cmd(MSG_VIDEO_REQ, video_init_payload(self.w, self.h, True), True)

    def _on_legacy(self, mtype: int, body: bytes) -> None:
        now = time.monotonic()
        if mtype == 65538:  # 0x10002 version match
            result = pb_first_int(body, 1, -1)
            if result != 1:
                raise RuntimeError(f"VERSION_REJECTED_30 (result={result})")
            if not self.matched:
                self.matched = True
                self.log("[3.0] VERSION_MATCHED 3.0")
                stats = (p_str(1, "carplay-plus-probe") + p_str(2, "3.0.0") + p_num(3, 16)
                         + p_str(4, "20029999") + p_num(5, 1) + p_num(6, 0) + p_num(7, 0))
                self.send_cmd(MSG_HU_STATS, stats, False)
        elif mtype == MSG_MD_INFO:  # 65540 device info
            self.info_seen = True
            if self.matched and not self.legacy_handshake_started:
                self.legacy_handshake_started = True
                dev = (p_str(1, "Android") + p_str(2, "generic") + p_str(3, "generic")
                       + p_str(4, "CarPlayPlus") + p_str(5, "arm64-v8a") + p_str(6, "arm64-v8a")
                       + p_str(7, "CarLifeVehicle") + p_str(8, f"{self.w}x{self.h}"))
                self.send_cmd(MSG_HU_INFO, dev, False)
                self.legacy_features_due = now + 1.2
                self.legacy_video_due = now + 2.4
                self.log("[3.0] HU_INFO sent; features/video init scheduled")
        elif mtype == 65611:  # auth result (0x1004B in 3.0 auth numbering)
            auth = pb_first_int(body, 1, -1)
            self.log(f"[3.0] AUTH_RESULT status={auth}")
            if auth == 1:
                self.send_cmd(MSG_PHONE_ADMIT_ACK, b"", False)  # 98380
            else:
                raise RuntimeError(f"[3.0] AUTH_REJECTED status={auth}")
        elif mtype == 65617:  # 0x10041 feature request hint
            if self.matched:
                self.send_legacy_features()
        elif mtype == 65551:  # phone asks for video encoder init
            if self.matched and not self.streaming:
                self.send_legacy_video()
        elif mtype == 65544:  # encoder confirmed
            w, h, fps = pb_first_int(body, 1, 0), pb_first_int(body, 2, 0), pb_first_int(body, 3, 0)
            self.confirmed_w, self.confirmed_h = w, h
            self.streaming = True
            self.log(f"[3.0] ENCODER_CONFIRMED {w}x{h}@{fps} -> sending 98313 VIDEO_START")
            self.send_cmd(MSG_VIDEO_START, b"", False)
        elif mtype == 65642:  # encryption required
            raise RuntimeError("[3.0] ENCRYPTION_REQUIRED (phone demands encrypted handshake; use --protocol 4.1)")

    def send_legacy_features(self) -> None:
        entries = [
            ("CONNECT_TYPE", 2),
            ("I_FRAME_INTERVAL", 20),
            ("DISABLE_RESOLUTION_OPTION", 1),
            ("CONTENT_ENCRYPTION", 0),
        ]
        self.features_sent = True
        self.send_cmd(MSG_FEATURES, build_features(entries), False)
        self.log("[3.0] FEATURES_SENT CONNECT_TYPE=2 CONTENT_ENCRYPTION=0")

    def send_legacy_video(self) -> None:
        if not self.features_sent or self.streaming:
            return
        self.send_cmd(MSG_VIDEO_REQ, video_init_payload(self.w, self.h, False), False)
        self.log(f"[3.0] VIDEO_REQUESTED {self.w}x{self.h}@30 (98311)")

    def tick(self, now: float) -> None:
        if not self.xiaomi and self.matched and self.legacy_handshake_started:
            if self.legacy_features_due and now >= self.legacy_features_due and not self.features_sent:
                self.legacy_features_due = 0.0
                self.send_legacy_features()
            if self.legacy_video_due and now >= self.legacy_video_due and not self.video_requested:
                self.video_requested = True
                self.send_legacy_video()

    def touch_packet(self, kind: str, x: int, y: int) -> tuple[int, bytes]:
        tmap = {"down": TOUCH_DOWN, "move": TOUCH_MOVE, "up": TOUCH_UP}
        mtype = tmap[kind]
        body = p_num(1, int(x)) + p_num(2, int(y))
        if self.tx_encrypts():
            body = self.crypto.aes(body, True)
        return mtype, body

    def key_packet(self, code: int) -> tuple[int, bytes]:
        body = p_num(1, int(code))
        if self.tx_encrypts():
            body = self.crypto.aes(body, True)
        return HARDKEY_MSG, body

    def heartbeat_packet(self) -> tuple[int, bytes]:
        body = b""  # empty body is never encrypted
        return MSG_HEARTBEAT, body


# ---------------------------------------------------------------------------
# Offline self-test (loopback fake phone, real RSA + AES crypto)
# ---------------------------------------------------------------------------
def self_test() -> int:
    import random
    failures = 0

    def check(cond: bool, msg: str) -> None:
        nonlocal failures
        if not cond:
            failures += 1
            print(f"  [FAIL] {msg}")
        else:
            print(f"  [OK] {msg}")

    print("== 1. Protobuf varint & field round-trip ==")
    blob = p_num(1, 4) + p_num(2, 1) + p_str(4, "29999999") + p_str(1, "中文车联")
    f = pb_fields(blob)
    check(f[1] == [4, "中文车联".encode("utf-8")] or f[1][0] == 4, "varint fields decoded")
    check(f[4] == [b"29999999"], "string field 4 decoded")

    print("== 2. USB outer framing: split writes & inner header formats ==")
    flink = FakeLink()
    bus = UsbBus(flink, lambda s: None)
    body = p_num(1, 1280) + p_num(2, 720)
    bus.send_port(7240, MSG_VIDEO_REQ, body)
    expected_inner = struct.pack(">HHI", len(body), 0, MSG_VIDEO_REQ) + body
    check(len(flink.writes) == 2, "TX performed exactly 2 bulk writes (header, body)")
    check(flink.writes[0] == struct.pack(">II", 1, len(expected_inner)), "outer header ch=1, inner len")
    check(flink.writes[1] == expected_inner, "inner body sent separately")

    # RX fragmentation and coalescing test
    vbody = b"\x00\x00\x00\x01\x67" + b"\x42" * 300000  # > 2 USB bulk packets (300 KB)
    frames = [
        inner_pack(7240, MSG_VERSION_ACK, p_num(1, 1)),
        inner_pack(8240, VIDEO_DATA_TYPE, vbody),
        inner_pack(9340, TOUCH_DOWN, p_num(1, 10) + p_num(2, 20)),
    ]
    wire_blob = b"".join(struct.pack(">II", PORT_TO_CHANNEL[p], len(fr)) + fr for p, fr in zip((7240, 8240, 9340), frames))
    rng = random.Random(42)
    pos = 0
    rx_captured = []
    while pos < len(wire_blob):
        step = rng.choice([1, 7, 511, 512, 16384])
        rx_captured.extend(bus.feed_rx(wire_blob[pos:pos + step]))
        pos += step
    check(len(rx_captured) == 3 and len(bus.queues[8240].get_nowait()[2]) == len(vbody),
          "fragmented/coalesced USB RX reassembles 3 channels intact")
    check(bus.resyncs == 0 and bus.bad_frames == 0, "clean stream has zero resyncs/bad frames")

    # Corrupt outer channel then verify resync
    rx_captured.clear()
    inner_ok = inner_pack(7240, 12345, b"")
    junk = b"\xde\xad\xbe\xef\x99\x00" + struct.pack(">II", 1, len(inner_ok)) + inner_ok
    for pkt in bus.feed_rx(junk):
        rx_captured.append(pkt)
    check(any(p[1] == 12345 for p in rx_captured) and bus.resyncs > 0, "resync recovers after garbage bytes")

    print("== 3. Xiaomi 4.1 handshake loopback with real RSA-2048 / AES-128 ==")
    from cryptography.hazmat.primitives.asymmetric import rsa, padding
    from cryptography.hazmat.primitives.ciphers import Cipher, algorithms, modes

    flink2 = FakeLink()
    bus2 = UsbBus(flink2, lambda s: print("    " + s))
    sent_cmds: list[tuple[int, bytes]] = []
    current_port_holder = [7240]

    def record_cmd(mtype: int, payload: bytes, encrypt_now: bool) -> None:
        wire_payload = core.crypto.aes(payload, True) if encrypt_now else payload
        bus2.send_port(7240, mtype, wire_payload)
        sent_cmds.append((mtype, payload))  # plaintext form for assertion convenience

    core = HandshakeCore("4.1", 1280, 720, record_cmd, lambda s: print("    " + s))

    # Simulated phone AES key holder
    phone = {"aes": None}

    def phone_enc(b: bytes) -> bytes:
        if phone["aes"] is None or not b:
            return b
        from cryptography.hazmat.primitives import padding as sympad
        p = sympad.PKCS7(128).padder()
        padded = p.update(b) + p.finalize()
        c = Cipher(algorithms.AES(phone["aes"]), modes.ECB()).encryptor()
        return c.update(padded) + c.finalize()

    def phone_cmd(mtype: int, body: bytes) -> None:
        wire_body = phone_enc(body) if core.ready else body
        core.on_command(mtype, wire_body, time.monotonic())

    # 1) version 4.1
    core.on_command(MSG_VERSION_ACK, p_num(1, 1), time.monotonic())
    check(sent_cmds[-1][0] == MSG_HU_STATS and pb_first_str(sent_cmds[-1][1], 4) == "29999999",
          "version matched -> HU stats with channel=29999999")

    # 2) device info -> challenge
    md_info = p_str(4, "Xiaomi") + p_str(14, "23127PN0CC") + p_str(20, "35")
    core.on_command(MSG_MD_INFO, md_info, time.monotonic())
    challenge_msgs = [p for t, p in sent_cmds if t == MSG_CHALLENGE]
    ch_str = pb_first_str(challenge_msgs[-1], 1)
    check(ch_str.startswith("2.0;") and len(ch_str) == 36, "challenge 2.0;nonce (32 hex chars)")

    # 3) proof + feature request
    proof = hashlib.md5(("CARLIFE" + "Xiaomi" + "23127PN0CC" + "35" + ch_str[4:]).encode()).hexdigest()
    core.on_command(MSG_PROOF, p_str(1, proof), time.monotonic())
    core.on_command(MSG_FEATURE_REQ, b"", time.monotonic())
    feats = [p for t, p in sent_cmds if t == MSG_FEATURES]
    entries = {}
    for raw in pb_fields(feats[-1])[2]:
        entries[pb_first_str(raw, 1)] = pb_first_int(raw, 2, -1)
    check(entries == {"CONTENT_ENCRYPTION": 1, "DISABLE_RESOLUTION_OPTION": 1, "CONNECT_TYPE": 2},
          "features over USB advertise CONNECT_TYPE=2 and CONTENT_ENCRYPTION=1")

    # 4) phone admission before RSA/READY
    phone_cmd(MSG_PHONE_ADMIT, p_num(1, 1))
    check(core.admitted, "phone admission recorded")

    # 5) RSA + AES seed exchange
    core.on_command(MSG_RSA_REQ, b"", time.monotonic())
    rsa_payload = [p for t, p in sent_cmds if t == MSG_RSA_REPLY][-1]
    pub_der = base64.b64decode(pb_first_str(rsa_payload, 1))
    from cryptography.hazmat.primitives.serialization import load_der_public_key
    pub_key = load_der_public_key(pub_der)
    aes_key = bytes(range(16))
    seed_b64 = base64.b64encode(pub_key.encrypt(aes_key, padding.PKCS1v15())).decode("ascii")
    phone["aes"] = aes_key  # after seed exchange, HU encrypts its TX
    # Seed reply itself from phone is still plaintext (phone sets TX cipher after core ACKs it)
    bus2.send_port(7240, MSG_AES_SEED, p_str(1, seed_b64))
    core.on_command(MSG_AES_SEED, p_str(1, seed_b64), time.monotonic())
    check(core.crypto.key == aes_key, "AES seed decrypted by HU RSA private key")

    # Decode actual TX bulk writes (pairs of outer header + inner body) to verify on-wire bytes
    def drain_wire_tx() -> list[tuple[int, int, bytes]]:
        out = []
        ws = flink2.writes
        i = 0
        while i + 1 < len(ws):
            ch, ilen = struct.unpack(">II", ws[i])
            inner = ws[i + 1]
            assert len(inner) == ilen, f"TX inner len {len(inner)} != outer {ilen}"
            port = CHANNEL_PORTS[ch - 1]
            mt, sq, bd = inner_unpack(port, inner)
            out.append((port, mt, bd))
            i += 2
        flink2.writes.clear()
        return out

    tx_so_far = drain_wire_tx()
    acks = [(mt, bd) for p, mt, bd in tx_so_far if mt == MSG_AES_SEED_ACK]
    check(bool(acks) and acks[-1][1] == b"", "0x1806D ACK written to wire with empty body")

    # Phone sends ENCRYPT_READY (plaintext per core state before ready)
    phone_cmd(MSG_ENCRYPT_READY, b"")
    check(core.ready, "ENCRYPT_READY handled")

    # Verify video request (98311) is AES-encrypted on wire and matches requested size
    tx_after_ready = drain_wire_tx()
    enc_vreqs = [b for p, t, b in tx_after_ready if t == MSG_VIDEO_REQ]
    dec_vreq = core.crypto.aes(enc_vreqs[-1], False) if enc_vreqs else b""
    check(core.video_requested and enc_vreqs and enc_vreqs[-1] != b""
          and pb_first_int(dec_vreq, 1, 0) == 1280 and pb_first_int(dec_vreq, 2, 0) == 720,
          "video init 0x18007 AES-encrypted on USB wire and decrypts to 1280x720")

    # Simulate encoder confirmed reply (encrypted) -> video start + streaming
    core.on_command(MSG_ENCODER_CONFIRM, phone_enc(p_num(1, 1280) + p_num(2, 720) + p_num(3, 30)), time.monotonic())
    tx_vs = drain_wire_tx()
    check(core.streaming and any(t == MSG_VIDEO_START for _, t, _ in tx_vs), "4.1 encoder confirm -> video start 0x18009")

    # Verify touch on wire channel 6 (port 9340) decrypts with session key
    mt, tb = core.touch_packet("down", 640, 360)
    bus2.send_port(9340, mt, tb)
    tx_touch = drain_wire_tx()
    check(tx_touch and tx_touch[0][0] == 9340 and tx_touch[0][1] == TOUCH_DOWN,
          "touch written to USB channel 6 (9340)")

    # Clean up unreferenced local crypto decryptor reference below

    # Touch packets encrypted after AES key
    mt, tb = core.touch_packet("down", 640, 360)
    dec_tb = phone["aes"] and Cipher(algorithms.AES(aes_key), modes.ECB()).decryptor().update(tb) or b""
    from cryptography.hazmat.primitives import padding as spad
    unp = spad.PKCS7(128).unpadder()
    plain_tb = unp.update(dec_tb) + unp.finalize()
    check(mt == TOUCH_DOWN and pb_first_int(plain_tb, 1) == 640 and pb_first_int(plain_tb, 2) == 360,
          "touch DOWN 0x68002 body (x,y) AES encrypted/decrypted correctly")

    # Encrypted video frame on 8240
    h264_frame = b"\x00\x00\x00\x01\x67\x64\x00\x1f"
    dec_v = core.on_video(VIDEO_DATA_TYPE, phone_enc(h264_frame))
    check(dec_v == h264_frame, "encrypted video 0x20001 decrypted to Annex B H.264")

    print("== 4. Legacy 3.0 handshake loopback ==")
    sent30: list[tuple[int, bytes]] = []
    core30 = HandshakeCore("3.0", 1280, 720, lambda t, p, e: sent30.append((t, p)), lambda s: None)
    core30.on_command(65538, p_num(1, 1), time.monotonic())
    core30.on_command(65540, p_str(14, "Test"), time.monotonic())
    check(core30.matched and sent30[-1][0] == MSG_HU_INFO, "3.0 stats then HU_INFO order")
    core30.send_legacy_features()
    core30.video_requested = True
    core30.send_legacy_video()
    # force video since features_sent
    sent30.clear()
    core30.features_sent = True
    core30.streaming = False
    core30.send_legacy_video()
    check(sent30 and sent30[-1][0] == MSG_VIDEO_REQ and pb_fields(sent30[-1][1])[9] == [1],
          "3.0 video init 98311 includes field 9 = 1")
    core30.on_command(65544, p_num(1, 1280) + p_num(2, 720) + p_num(3, 30), time.monotonic())
    check(core30.streaming and sent30[-1][0] == MSG_VIDEO_START, "3.0 encoder confirm -> video start")

    print(f"\nSelf-test result: {'ALL PASSED' if failures == 0 else str(failures) + ' FAILED'}")
    return 0 if failures == 0 else 1


# ---------------------------------------------------------------------------
# Live PC session runner
# ---------------------------------------------------------------------------
class ProbeRunner:
    def __init__(self, args, out_dir: Path) -> None:
        self.args = args
        self.out_dir = out_dir
        self.log_path = out_dir / "probe.log"
        self.log_lock = threading.Lock()
        self.stop_flag = threading.Event()
        self.errors: list[str] = []

        self.video_file = open(out_dir / "video.h264", "wb")
        self.pcm_files = {9240: open(out_dir / "media.pcm", "wb"), 9241: open(out_dir / "tts.pcm", "wb")}
        self.audio_fmt: dict[int, tuple[int, int]] = {}
        self.audio_stats = {9240: [0, 0, 0], 9241: [0, 0, 0]}  # packets, bytes, nonsilent
        self.video_frames = 0
        self.video_bytes = 0
        self.touch_sent = 0
        self.key_sent = 0
        self.touch_cmd_q: queue.Queue[str] = queue.Queue()
        self.input_thread_started = False

    def log(self, msg: str) -> None:
        line = f"{time.strftime('%H:%M:%S')}.{int((time.time() % 1) * 1000):03d} {msg}"
        with self.log_lock:
            print(line, flush=True)
            with open(self.log_path, "a", encoding="utf-8") as f:
                f.write(line + "\n")

    def run(self, bus: UsbBus) -> bool:
        version_timer = [0.0]
        hb_timer = [0.0]
        start_t = time.monotonic()
        video_confirmed_at: list[float | None] = [None]

        def send_cmd(mtype: int, payload: bytes, encrypt_now: bool) -> None:
            body = payload
            # Xiaomi encrypts as soon as crypto.key exists (mirrors reference); encrypt_now controls explicit phase.
            if core.xiaomi and core.crypto.key is not None:
                body = core.crypto.aes(payload, True)
            bus.send_port(7240, mtype, body)

        core = HandshakeCore(self.args.protocol if self.args.protocol != "auto" else "4.1",
                             self.args.width, self.args.height, send_cmd, self.log)

        bus.start()

        # Interactive command input thread (stdin): "t x y", "m x y", "u x y", "k code", "q"
        def stdin_worker():
            try:
                for line in sys.stdin:
                    self.touch_cmd_q.put(line.strip())
                    if line.strip().lower() == "q":
                        break
            except Exception:
                pass

        threading.Thread(target=stdin_worker, daemon=True).start()
        self.log(f"Session start: mode={core.mode} requested={core.w}x{core.h}@{30}, CONNECT_TYPE=2 (USB AOA)")
        self.log("Interactive commands while running:  t x y  (tap)   m x y  (move)   u x y  (up)   k code  (hardkey)   q  (quit)")
        if self.args.tap:
            self.log(f"Scheduled auto-taps at {self.args.tap}")

        auto_taps = []
        for pair in (self.args.tap or []):
            x, y = pair.split(",")
            auto_taps.append((int(x), int(y)))

        next_v_log = time.monotonic() + 5.0
        first_cmd_seen = False
        version_timeout_at = start_t + 12.0
        first_video_deadline = start_t + 45.0

        try:
            while not self.stop_flag.is_set():
                now = time.monotonic()

                # Version request retry until matched
                if not core.matched and now - version_timer[0] >= 1.5:
                    version_timer[0] = now
                    vbody = (p_num(1, 4) + p_num(2, 1)) if core.xiaomi else (p_num(1, 3) + p_num(2, 0))
                    bus.send_port(7240, MSG_VERSION_REQ, vbody)
                    self.log(f"TX version request ({'4.1' if core.xiaomi else '3.0'})")

                # Heartbeat every 1s once matched
                if core.matched and now - hb_timer[0] >= 1.0:
                    hb_timer[0] = now
                    mt, mb = core.heartbeat_packet()
                    bus.send_port(7240, mt, mb)

                core.tick(now)

                # Drain command channel
                cmd_q = bus.queues[7240]
                drained = 0
                while drained < 64:
                    try:
                        mtype, seq, body = cmd_q.get_nowait()
                    except queue.Empty:
                        break
                    drained += 1
                    first_cmd_seen = True
                    if mtype != MSG_HEARTBEAT:
                        self.log(f"RX CMD type={mtype} (0x{mtype:x}) body={len(body)}B"
                                 + (f" hex={body[:64].hex()}" if mtype in (MSG_VERSION_ACK, MSG_MD_INFO) else ""))
                    try:
                        core.on_command(mtype, body, now)
                    except RuntimeError as e:
                        self.errors.append(str(e))
                        self.log(f"FATAL handshake error: {e}")
                        return False

                # Drain video channel
                vq = bus.queues[8240]
                v_drained = 0
                while v_drained < 32:
                    try:
                        mtype, seq, body = vq.get_nowait()
                    except queue.Empty:
                        break
                    v_drained += 1
                    annexb = core.on_video(mtype, body)
                    if annexb:
                        self.video_file.write(annexb)
                        self.video_frames += 1
                        self.video_bytes += len(annexb)
                        if self.video_frames == 1:
                            self.log(f"FIRST_VIDEO received: {len(annexb)} bytes (type=0x{mtype:x})")

                # Drain audio channels (MEDIA 9240, TTS 9241)
                for port, init_t, data_t, stop_t, pause_t, resume_t in (
                    (9240, MEDIA_INIT, MEDIA_DATA, MEDIA_STOP, MEDIA_PAUSE, MEDIA_RESUME),
                    (9241, TTS_INIT, TTS_DATA, TTS_STOP, -1, -1),
                ):
                    aq = bus.queues[port]
                    for _ in range(32):
                        try:
                            mtype, seq, body = aq.get_nowait()
                        except queue.Empty:
                            break
                        plain = core.on_audio(port, mtype, body)
                        if mtype == init_t and len(plain) >= 4:
                            rate = pb_first_int(plain, 1, 0)
                            ch = pb_first_int(plain, 2, 0)
                            self.audio_fmt[port] = (rate, ch)
                            self.log(f"AUDIO_FORMAT port={port} {rate}Hz/{ch}ch (16-bit PCM)")
                        elif mtype in (stop_t, pause_t):
                            self.log(f"AUDIO_STOP/PAUSE port={port} type=0x{mtype:x}")
                        elif mtype == data_t and plain:
                            self.pcm_files[port].write(plain)
                            st = self.audio_stats[port]
                            st[0] += 1
                            st[1] += len(plain)
                            if any(plain):
                                st[2] += 1

                # Auto-taps 3s after first video frame
                if self.video_frames > 0:
                    if video_confirmed_at[0] is None:
                        video_confirmed_at[0] = now
                        first_video_deadline = now + (self.args.duration if self.args.duration > 0 else 999999)
                    if video_confirmed_at[0] and now - video_confirmed_at[0] >= 3.0 and auto_taps:
                        x, y = auto_taps.pop(0)
                        self.do_tap(bus, core, x, y)
                    if self.args.duration > 0 and now - video_confirmed_at[0] >= self.args.duration:
                        self.log(f"Duration {self.args.duration}s after video start reached")
                        break

                # Drain touch commands from stdin
                while True:
                    try:
                        line = self.touch_cmd_q.get_nowait()
                    except queue.Empty:
                        break
                    if not line:
                        continue
                    parts = line.split()
                    cmd = parts[0].lower()
                    if cmd == "q":
                        self.stop_flag.set()
                        break
                    elif cmd in ("t", "m", "u") and len(parts) >= 3 and core.streaming:
                        kind = {"t": None, "m": "move", "u": "up"}[cmd]
                        x, y = int(parts[1]), int(parts[2])
                        if cmd == "t":
                            self.do_tap(bus, core, x, y)
                        else:
                            mt, tb = core.touch_packet(kind, x, y)
                            bus.send_port(9340, mt, tb)
                            self.log(f"TOUCH {kind} ({x},{y})")
                    elif cmd == "k" and len(parts) >= 2 and core.streaming:
                        code = int(parts[1], 0)
                        mt, kb = core.key_packet(code)
                        bus.send_port(9340, mt, kb)
                        self.key_sent += 1
                        self.log(f"KEY_SENT code={code}")

                if now >= next_v_log:
                    next_v_log = now + 5.0
                    self.log(f"COUNTERS frames={self.video_frames} bytes={self.video_bytes} "
                             f"audio(media/tts)={self.audio_stats[9240][0]}/{self.audio_stats[9241][0]} "
                             f"touch={self.touch_sent} resync={bus.resyncs} drop={bus.rx_raw_drops}")

                if not core.matched and now >= version_timeout_at:
                    self.errors.append("VERSION_TIMEOUT")
                    self.log("VERSION_TIMEOUT: no version ack within 12s of session start")
                    return False
                if not self.video_frames and now >= first_video_deadline:
                    self.errors.append("FIRST_VIDEO_TIMEOUT")
                    self.log("FIRST_VIDEO_TIMEOUT: no video stream within deadline")
                    return False

                time.sleep(0.01)
        except KeyboardInterrupt:
            self.log("Interrupted by user (Ctrl+C)")
        finally:
            bus.stop()
            self.close_files()
        return len(self.errors) == 0 and self.video_frames > 0

    def do_tap(self, bus: UsbBus, core: HandshakeCore, x: int, y: int) -> None:
        mt1, b1 = core.touch_packet("down", x, y)
        bus.send_port(9340, mt1, b1)
        time.sleep(0.08)
        mt2, b2 = core.touch_packet("up", x, y)
        bus.send_port(9340, mt2, b2)
        self.touch_sent += 1
        self.log(f"TOUCH tap sent ({x},{y})")

    def close_files(self) -> None:
        for f in (self.video_file, *self.pcm_files.values()):
            try:
                f.flush()
                f.close()
            except Exception:
                pass


def make_contact_sheet(out_dir: Path, log) -> None:
    ffmpeg = shutil.which("ffmpeg")
    if not ffmpeg:
        log("ffmpeg not found in PATH: skipping screenshot/contact-sheet generation.")
        return
    video = out_dir / "video.h264"
    if not video.exists() or video.stat().st_size < 1024:
        log("video.h264 too small: skipping screenshots.")
        return
    first = out_dir / "first_frame.png"
    sheet = out_dir / "contact_sheet.png"
    cmd1 = [ffmpeg, "-y", "-loglevel", "error", "-i", str(video), "-frames:v", "1", str(first)]
    cmd2 = [ffmpeg, "-y", "-loglevel", "error", "-i", str(video),
            "-vf", "select='not(mod(n\\,20))',scale=320:-2,tile=4x4", "-frames:v", "1", str(sheet)]
    for cmd, label in ((cmd1, first.name), (cmd2, sheet.name)):
        try:
            r = subprocess.run(cmd, capture_output=True, timeout=60)
            if r.returncode == 0 and label == first.name and (out_dir / label).exists():
                log(f"Screenshot saved: {out_dir / label}")
            elif r.returncode == 0 and (out_dir / label).exists():
                log(f"Contact sheet saved: {out_dir / label}")
            else:
                log(f"ffmpeg failed for {label}: {r.stderr.decode('utf-8', errors='replace')[:300]}")
        except Exception as e:
            log(f"ffmpeg exception for {label}: {e}")


def print_summary_and_verdict(runner: ProbeRunner, aoa_done: bool) -> None:
    print("\n" + "=" * 64)
    print("PHASE 0 VERDICT SUMMARY")
    print("=" * 64)
    print(f"AOA accessory switch & bulk endpoints : {'OK' if aoa_done else 'NOT TESTED'}")
    print(f"Video frames / bytes                  : {runner.video_frames} / {runner.video_bytes}")
    for p in (9240, 9241):
        st = runner.audio_stats[p]
        fmt = runner.audio_fmt.get(p, (0, 0))
        print(f"Audio port {p} (rate={fmt[0]}Hz ch={fmt[1]}): packets={st[0]} nonSilent={st[2]} bytes={st[1]}")
    print(f"Touch gestures / keys sent            : {runner.touch_sent} / {runner.key_sent}")
    if runner.errors:
        print(f"Errors                                : {runner.errors}")
    print(f"Artifacts directory                   : {runner.out_dir}")
    print("Artifacts: probe.log, video.h264, media.pcm, tts.pcm, usb_rx_raw.bin, usb_tx_raw.bin"
          + (", first_frame.png, contact_sheet.png" if shutil.which("ffmpeg") else ""))
    print("=" * 64)


def main() -> int:
    ap = argparse.ArgumentParser(description="CarLife USB AOA Phase 0 PC verification probe")
    ap.add_argument("--self-test", action="store_true", help="Run offline loopback self-tests (no phone needed)")
    ap.add_argument("--list", action="store_true", help="List USB devices and exit")
    ap.add_argument("--aoa-only", action="store_true", help="Only switch to AOA and print bulk endpoints (no handshake)")
    ap.add_argument("--skip-switch", action="store_true", help="Phone is already in accessory mode; skip AOA control requests")
    ap.add_argument("--vid", type=lambda x: int(x, 0), default=None, help="Force USB vendor ID (e.g. 0x2717)")
    ap.add_argument("--pid", type=lambda x: int(x, 0), default=None, help="Force USB product ID")
    ap.add_argument("--protocol", choices=["auto", "4.1", "3.0"], default="auto",
                    help="auto = try 4.1 first; on explicit version rejection retry 3.0 after AOA re-entry")
    ap.add_argument("--width", type=int, default=1280, help="Requested video width (default 1280)")
    ap.add_argument("--height", type=int, default=720, help="Requested video height (default 720)")
    ap.add_argument("--duration", type=int, default=0, help="Seconds to run AFTER video starts (0 = run until Ctrl+C or q)")
    ap.add_argument("--tap", action="append", help="Auto-tap x,y once 3s after first video frame (repeatable)")
    ap.add_argument("--live", action="store_true", help="Open ffplay live window on captured video stream")
    ap.add_argument("--out", type=str, default="", help="Output directory (default out/carlife-probe/<timestamp>)")
    args = ap.parse_args()

    if args.self_test:
        return self_test()

    root = Path(__file__).resolve().parents[2]
    out_dir = Path(args.out) if args.out else root / "out" / "carlife-probe" / time.strftime("%Y%m%d-%H%M%S")
    out_dir.mkdir(parents=True, exist_ok=True)

    try:
        be = get_backend()
    except Exception as e:
        print(f"Failed to load libusb backend: {e}")
        print("Install deps: python -m pip install pyusb libusb-package cryptography")
        return 2

    if args.list:
        print("USB devices:")
        list_usb_devices(be)
        return 0

    # Top-level session loop supports auto fallback 4.1 -> 3.0 on explicit version rejection.
    modes = ["4.1", "3.0"] if args.protocol == "auto" else [args.protocol]
    last_runner = None
    aoa_ok = False

    for idx, mode in enumerate(modes):
        print(f"\n--- Attempt {idx + 1}/{len(modes)}: protocol {mode} over USB AOA ---")
        link = None
        try:
            link, dev = aoa_switch(be, args, lambda s: print(s, flush=True))
            aoa_ok = True
        except Exception as e:
            print(f"AOA setup FAILED: {e}")
            return 3

        if args.aoa_only:
            print("AOA-only check complete (endpoint descriptors above). Exiting without handshake.")
            link.close()
            return 0

        args.protocol_effective = mode
        saved = args.protocol
        args.protocol = mode
        runner = ProbeRunner(args, out_dir)
        args.protocol = saved
        last_runner = runner

        if args.live and shutil.which("ffplay"):
            subprocess.Popen([
                "ffplay", "-loglevel", "error", "-fflags", "nobuffer", "-flags", "low_delay",
                "-window_title", f"CarLife {mode} probe", "-i", str(runner.video_file.name),
            ])
        elif args.live:
            print("--live requested but ffplay not found in PATH")

        bus = UsbBus(link, runner.log, dump_dir=out_dir)
        ok = runner.run(bus)
        make_contact_sheet(out_dir, runner.log)
        print_summary_and_verdict(runner, aoa_ok)

        if ok:
            print(f"\nRESULT: SUCCESS (protocol {mode} over USB AOA produced video stream).")
            return 0

        if mode == "4.1" and idx + 1 < len(modes):
            rejected = any("VERSION_REJECTED" in e for e in runner.errors)
            if not rejected:
                print("4.1 did not fail with explicit version rejection; NOT falling back to 3.0 "
                      "(if auth/encryption failed, check logs; or force --protocol 3.0).")
                return 4
            print("4.1 explicitly rejected by phone -> re-entering AOA for 3.0 retry...")
            # Best-effort: phone stays in accessory mode without re-plug; reopen accessory link directly.
            args.skip_switch = True

    return 1


if __name__ == "__main__":
    sys.exit(main())
