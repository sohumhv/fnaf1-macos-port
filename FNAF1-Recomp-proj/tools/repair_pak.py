#!/usr/bin/env python3
"""Repair blocks that CTFAK-CPP's "Recomp Pack" DXT encoder wrote wrongly.

Its least-squares endpoint solve can diverge on near-flat blocks, which shows
up in game as stray white (or discoloured) pixels.  This compares every block
with the source image, re-encodes only the colour half of the bad ones with a
bounded bounding-box fit, and rewrites the pak in place (alpha is left alone).

    python3 tools/repair_pak.py fnaf1.pak "<ctfak dump>/Images"
    python3 tools/repair_pak.py --check fnaf1.pak "<ctfak dump>/Images"

Needs numpy and Pillow.
"""
import struct
import sys

import numpy as np
from PIL import Image


def expand565(v):
    r, g, b = (v >> 11) & 31, (v >> 5) & 63, v & 31
    return np.stack([(r << 3) | (r >> 2), (g << 2) | (g >> 4),
                     (b << 3) | (b >> 2)], -1).astype(np.int32)


def decode(colour, dxt5):
    """colour: (n, 8) pak bytes (big-endian words) -> (n, 16, 3)."""
    c = colour.astype(np.uint32)
    c0 = (c[:, 0] << 8) | c[:, 1]
    c1 = (c[:, 2] << 8) | c[:, 3]
    bits = (c[:, 4] << 24) | (c[:, 5] << 16) | (c[:, 6] << 8) | c[:, 7]
    p0, p1 = expand565(c0), expand565(c1)
    four = np.ones(len(c), bool) if dxt5 else c0 > c1
    p2 = np.where(four[:, None], (2 * p0 + p1) // 3, (p0 + p1) // 2)
    p3 = np.where(four[:, None], (p0 + 2 * p1) // 3, 0)
    palette = np.stack([p0, p1, p2, p3], 1)
    index = (bits[:, None] >> (2 * np.arange(16, dtype=np.uint32))) & 3
    return np.take_along_axis(palette, index[..., None].astype(np.int64), 1)


def encode(pixels, weight, cut, dxt5):
    """pixels (n,16,3), weight (n,16) bool, cut: DXT1 transparent texels."""
    low = np.where(weight[..., None], pixels, 255).min(1)
    high = np.where(weight[..., None], pixels, 0).max(1)
    low = np.minimum(low, high)

    def pack(v):
        r = (v[:, 0] * 31 + 127) // 255
        g = (v[:, 1] * 63 + 127) // 255
        b = (v[:, 2] * 31 + 127) // 255
        return ((r << 11) | (g << 5) | b).astype(np.uint32)

    a, b = pack(high), pack(low)
    c0, c1 = np.maximum(a, b), np.minimum(a, b)
    three = np.zeros(len(a), bool) if dxt5 else cut.any(1)
    c0, c1 = np.where(three, c1, c0), np.where(three, c0, c1)
    out = np.zeros((len(a), 8), np.uint8)
    out[:, 0], out[:, 1] = c0 >> 8, c0 & 255
    out[:, 2], out[:, 3] = c1 >> 8, c1 & 255
    # choose indices against the palette the GPU will actually build
    best_error = np.full((len(a), 16), 1 << 30)
    best = np.zeros((len(a), 16), np.uint32)
    for slot in range(4):
        trial = out.copy()
        trial[:, 4:] = slot * 0x55
        error = ((decode(trial, dxt5) - pixels) ** 2).sum(-1)
        if slot == 3 and not dxt5:
            error = np.where((c0 <= c1)[:, None], 1 << 30, error)
        take = error < best_error
        best_error = np.where(take, error, best_error)
        best[take] = slot
    if not dxt5:
        best[cut] = 3
    bits = np.bitwise_or.reduce(best << (2 * np.arange(16, dtype=np.uint32)), 1)
    for k in range(4):
        out[:, 4 + k] = (bits >> (24 - 8 * k)) & 255
    return out


def blocks_of(image):
    h, w = image.shape[:2]
    return image.reshape(h // 4, 4, w // 4, 4, -1).swapaxes(1, 2).reshape(-1, 16, image.shape[2])


def main():
    args = [a for a in sys.argv[1:] if a != "--check"]
    check = "--check" in sys.argv
    if len(args) != 2:
        sys.exit(__doc__)
    path, dump = args
    pak = bytearray(open(path, "rb").read())
    be = lambda o: struct.unpack_from(">I", pak, o)[0]
    if be(0) != 0x464E4146:
        sys.exit("not an FNAF pak")
    textures = blocks = 0
    for i in range(be(8)):
        name_off, off, size, fmt, w, h, aw, ah = (be(32 + 36 * i + 4 * k) for k in range(8))
        name = pak[name_off:pak.index(0, name_off)].decode()
        if fmt not in (0, 2):
            continue
        dxt5 = fmt == 2
        source = np.asarray(Image.open("%s/%s.png" % (dump, name.split("_")[1])).convert("RGBA"))
        if source.shape[:2] != (h, w):
            sys.exit("%s: dump image does not match the pak" % name)
        padded = np.pad(source, ((0, ah - h), (0, aw - w), (0, 0)), "edge")
        texels = blocks_of(padded).astype(np.int32)
        stride = 16 if dxt5 else 8
        data = np.frombuffer(bytes(pak[off:off + size]), np.uint8).reshape(-1, stride).copy()
        colour = data[:, stride - 8:]
        pixels = texels[..., :3]
        cut = texels[..., 3] < 128
        weight = texels[..., 3] > (0 if dxt5 else 127)
        old = (((decode(colour, dxt5) - pixels) ** 2).sum(-1) * weight).sum(1)
        new_colour = encode(pixels, weight, cut, dxt5)
        new = (((decode(new_colour, dxt5) - pixels) ** 2).sum(-1) * weight).sum(1)
        count = np.maximum(weight.sum(1), 1)
        # clearly broken: far worse than a plain fit and visibly off per texel
        bad = (old > 3 * new + 4000) & (old / count > 600)
        if bad.any():
            textures += 1
            blocks += int(bad.sum())
            colour[bad] = new_colour[bad]
            pak[off:off + size] = data.tobytes()
    print("%d broken blocks in %d textures%s" % (blocks, textures,
                                                 "" if check else " -> repaired"))
    if not check and blocks:
        open(path, "wb").write(pak)


if __name__ == "__main__":
    main()
