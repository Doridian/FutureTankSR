"""CD-ROM XA Mode 2 sector framing (sync, header, EDC, ECC).

The C in tools/src/cdsector.c does the work when it is built
(build/tools/libcdsector.so, `make setup`); otherwise the Python below does
the same, a few hundred times slower.  `tools/disc.py selftest` checks that
they agree.
"""

import ctypes
import os

SECTOR = 2352
SYNC = b"\x00" + b"\xff" * 10 + b"\x00"
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LIB_PATH = os.path.join(ROOT, "build", "tools", "libcdsector.so")

_lib = None
if os.path.exists(LIB_PATH) and not os.environ.get("CDSECTOR_PY"):
    _lib = ctypes.CDLL(LIB_PATH)
    _lib.cd_frame_many.argtypes = [
        ctypes.c_char_p, ctypes.c_uint32, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_size_t,
    ]
    _lib.cd_frame_many.restype = None


def _tables():
    f = [0] * 256
    b = [0] * 256
    edc = [0] * 256
    for i in range(256):
        j = ((i << 1) ^ (0x11D if i & 0x80 else 0)) & 0xFF
        f[i] = j
        b[i ^ j] = i
        e = i
        for _ in range(8):
            e = (e >> 1) ^ (0xD8018001 if e & 1 else 0)
        edc[i] = e
    return f, b, edc


ECC_F, ECC_B, EDC_LUT = _tables()


def edc(data):
    e = 0
    for x in data:
        e = (e >> 8) ^ EDC_LUT[(e ^ x) & 0xFF]
    return e


def _ecc_block(src, major_count, minor_count, major_mult, minor_inc):
    size = major_count * minor_count
    out = bytearray(2 * major_count)
    for major in range(major_count):
        index = (major >> 1) * major_mult + (major & 1)
        a = b = 0
        for _ in range(minor_count):
            t = src[index]
            index += minor_inc
            if index >= size:
                index -= size
            a ^= t
            b ^= t
            a = ECC_F[a]
        a = ECC_B[ECC_F[a] ^ b]
        out[major] = a
        out[major + major_count] = a ^ b
    return out


def _bcd(v):
    return ((v // 10) << 4) | (v % 10)


def header(lba):
    a = lba + 150
    return bytes((_bcd(a // (60 * 75)), _bcd((a // 75) % 60), _bcd(a % 75), 2))


def _frame_py(s, off, lba, form, edc2):
    s[off:off + 12] = SYNC
    s[off + 12:off + 16] = header(lba)
    if form == 2:
        e = edc(s[off + 16:off + 2348]) if edc2 else 0
        s[off + 2348:off + 2352] = e.to_bytes(4, "little")
        return
    e = edc(s[off + 16:off + 2072])
    s[off + 2072:off + 2076] = e.to_bytes(4, "little")
    src = bytearray(4) + s[off + 16:off + 2348]
    p = _ecc_block(src, 86, 24, 2, 86)
    src[2064:2064 + 172] = p
    q = _ecc_block(src, 52, 43, 86, 88)
    s[off + 2076:off + 2076 + 172] = p
    s[off + 2248:off + 2248 + 104] = q


def frame(buf, lba, forms, edc2s, python=False):
    """Frame len(forms) sectors of the bytearray `buf` in place, the first at
    `lba`.  Each sector's subheader (bytes 16-23) and user data must be
    filled in; forms[i] is 1 or 2, edc2s[i] whether a form 2 sector carries
    its EDC."""
    n = len(forms)
    assert len(buf) == n * SECTOR
    if _lib is not None and not python:
        cbuf = (ctypes.c_char * len(buf)).from_buffer(buf)
        _lib.cd_frame_many(cbuf, lba, bytes(forms), bytes(edc2s), n)
        return
    for i in range(n):
        _frame_py(buf, i * SECTOR, lba + i, forms[i], edc2s[i])


def have_c():
    return _lib is not None
