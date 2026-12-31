#!/usr/bin/env python3
# Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
# with the additional terms under its section 7 that NOTICE.md sets out.

# What the AppleDouble ("._") entries of a package's Payload would put back on the files beside
# them when it is installed: each extended attribute's name, "Finder info" and "resource fork",
# one per line, each once. Prints nothing when there are none. Stops with an error on a payload
# it cannot read (anything but a gzip-compressed odc cpio archive, which is what pkgbuild writes).
#
#   python3 -I Tests/payload-attributes.py <Payload>
import gzip
import re
import struct
import sys


def entries(payload):
    try:
        data = gzip.open(payload).read()
    except (OSError, EOFError) as e:
        raise SystemExit(f"{payload}: {e}")
    i = 0
    while i < len(data):
        if data[i:i + 6] != b"070707":
            raise SystemExit(f"{payload}: not an odc cpio archive at byte {i}")
        namesize = int(data[i + 59:i + 65], 8)
        filesize = int(data[i + 65:i + 76], 8)
        name = data[i + 76:i + 76 + namesize - 1].decode("utf-8", "replace")
        body = data[i + 76 + namesize:i + 76 + namesize + filesize]
        i += 76 + namesize + filesize
        if name == "TRAILER!!!":
            return
        yield name, body


def attributes(body):
    found = set()
    magic, _version, count = struct.unpack(">II16xH", body[:26])
    if magic != 0x00051607:
        return {"(not AppleDouble)"}
    for n in range(count):
        kind, offset, length = struct.unpack(">III", body[26 + 12 * n:38 + 12 * n])
        if kind == 2 and length > 0:
            found.add("resource fork")
        elif kind == 9:
            if any(body[offset:offset + 32]):
                found.add("Finder info")
            if body[offset + 34:offset + 38] == b"ATTR":    # (after the Finder info and two bytes of padding)
                attrs = struct.unpack(">H", body[offset + 68:offset + 70])[0]
                at = offset + 70                            # (each entry starts on a multiple of 4 from the file's start)
                for _ in range(attrs):
                    namelen = body[at + 10]
                    found.add(body[at + 11:at + 10 + namelen].decode("utf-8", "replace"))
                    at = (at + 11 + namelen + 3) & ~3
    return found


names = set()
for name, body in entries(sys.argv[1]):
    if re.search(r"(^|/)\._", name):
        names |= attributes(body)
for name in sorted(names):
    print(name)
