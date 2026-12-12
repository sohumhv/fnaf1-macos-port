#!/usr/bin/env python3
"""Extracts the largest icon from a Windows .exe (your own copy of the game)
and writes it as a PNG. Usage: extract_exe_icon.py <game.exe> <out.png>"""
import io, struct, sys
from PIL import Image


def read_pe_icons(path):
    data = open(path, "rb").read()
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    nsec = struct.unpack_from("<H", data, pe + 6)[0]
    optsz = struct.unpack_from("<H", data, pe + 20)[0]
    opt = pe + 24
    magic = struct.unpack_from("<H", data, opt)[0]
    dd = opt + (112 if magic == 0x20B else 96)
    rsrc_rva = struct.unpack_from("<I", data, dd + 16)[0]
    sec = opt + optsz
    secs = [struct.unpack_from("<8sIIII", data, sec + 40 * i) for i in range(nsec)]

    def off(rva):
        for _, vs, va, rs, ro in secs:
            if va <= rva < va + max(vs, rs):
                return rva - va + ro
        raise ValueError("rva")

    base = off(rsrc_rva)

    def entries(o):
        n = struct.unpack_from("<HH", data, o + 12)
        out = []
        for i in range(n[0] + n[1]):
            name, val = struct.unpack_from("<II", data, o + 16 + 8 * i)
            out.append((name, val))
        return out

    def leaf(val):
        while val & 0x80000000:
            val = entries(base + (val & 0x7FFFFFFF))[0][1]
        rva, size = struct.unpack_from("<II", data, base + val)
        return data[off(rva):off(rva) + size]

    types = {n: v for n, v in entries(base)}
    icons = {}
    for nid, v in entries(base + (types[3] & 0x7FFFFFFF)):     # RT_ICON
        icons[nid] = leaf(v)
    groups = []
    for nid, v in entries(base + (types[14] & 0x7FFFFFFF)):    # RT_GROUP_ICON
        groups.append(leaf(v))
    return icons, groups


def main():
    icons, groups = read_pe_icons(sys.argv[1])
    best, best_area = None, -1
    for g in groups:
        count = struct.unpack_from("<H", g, 4)[0]
        for i in range(count):
            w, h, _, _, _, bpp, size, iid = struct.unpack_from("<BBBBHHIH", g, 6 + 14 * i)
            w = w or 256
            h = h or 256
            if iid in icons and w * h * 100 + bpp > best_area:
                best_area = w * h * 100 + bpp
                best = icons[iid]
    if best is None:
        sys.exit("no icon found")
    if best[:8] == b"\x89PNG\r\n\x1a\n":
        img = Image.open(io.BytesIO(best))
    else:   # a bare DIB: wrap it in an .ico header
        w, h = struct.unpack_from("<ii", best, 4)
        hdr = struct.pack("<HHH", 0, 1, 1) + struct.pack("<BBBBHHII", w & 255, (h // 2) & 255, 0, 0, 1, 32, len(best), 22)
        img = Image.open(io.BytesIO(hdr + best))
    img.convert("RGBA").save(sys.argv[2])
    print("icon", img.size)


main()
