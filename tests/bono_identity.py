# SPDX-License-Identifier: GPL-3.0-only
"""Check the linked BONO application and loader, including all five USB layouts."""
import re
from pathlib import Path


def string_desc(name):
    data = name.encode("utf-16le")
    return bytes((len(data) + 2, 3)) + data


def check(filename, pid, count, product):
    data = Path(filename).read_bytes()
    dev = re.findall(rb"\x12\x01.{6}\x09\x12" + bytes((pid, 0)) + rb".{6}", data, re.S)
    assert len(dev) == count and all(d[14:] == bytes((1, 6, 0, 1)) for d in dev), dev
    for name in ("BONO", product):
        assert string_desc(name) in data, name
    for name in ("TONO", "Tono", "JIANT", "JIANT Update", "Juan Jiant"):
        assert string_desc(name) not in data, name
    if pid == 1:
        assert b"\r\nBONO " in data and b"TONO " not in data and b"jiant " not in data
        assert b"FM-1_992" in data
    print(f"{filename} 1209:{pid:04x} layouts={count} manufacturer=BONO product={product!r} PASS")


if __name__ == "__main__":
    check("build/felucca.bin", 1, 5, "BONO")
    check("build/loader/loader.bin", 2, 1, "BONO Update")
