"""Gera BIBLIA98.ICO (32x32 e 16x16, 24 bits + mascara) sem bibliotecas externas."""
import struct

WINE, SPINE, GOLD, PAGE = (122, 30, 30), (88, 18, 18), (232, 190, 90), (246, 239, 222)

def color(u, v):
    if 0.80 <= u < 0.87 and 0.11 <= v < 0.89:
        return PAGE
    if 0.16 <= u < 0.80 and 0.08 <= v < 0.92:
        if u < 0.25:
            return SPINE
        if 0.48 <= u < 0.58 and 0.22 <= v < 0.72:
            return GOLD
        if 0.37 <= u < 0.69 and 0.34 <= v < 0.43:
            return GOLD
        return WINE
    return None

def bitmap(n):
    s = 4
    px, mask = [], []
    for y in range(n):
        row, mrow = [], []
        for x in range(n):
            acc = [0, 0, 0]; cover = 0
            for sy in range(s):
                for sx in range(s):
                    c = color((x + (sx + .5) / s) / n, (y + (sy + .5) / s) / n)
                    if c:
                        cover += 1
                        for k in range(3): acc[k] += c[k]
            if cover * 2 >= s * s:
                row.append(tuple(a // cover for a in acc)); mrow.append(0)
            else:
                row.append((0, 0, 0)); mrow.append(1)
        px.append(row); mask.append(mrow)
    xor = b""
    for row in reversed(px):
        line = b"".join(bytes((b, g, r)) for r, g, b in row)
        xor += line + b"\0" * ((4 - len(line) % 4) % 4)
    andm = b""
    for mrow in reversed(mask):
        bits = 0; line = b""
        for i, m in enumerate(mrow):
            bits = bits << 1 | m
            if i % 8 == 7: line += bytes([bits]); bits = 0
        andm += line + b"\0" * ((4 - len(line) % 4) % 4)
    head = struct.pack("<IiiHHIIiiII", 40, n, n * 2, 1, 24, 0, len(xor) + len(andm), 0, 0, 0, 0)
    return head + xor + andm

imgs = [bitmap(32), bitmap(16)]
out = struct.pack("<HHH", 0, 1, len(imgs)); off = 6 + 16 * len(imgs)
for n, b in zip((32, 16), imgs):
    out += struct.pack("<BBBBHHII", n, n, 0, 0, 1, 24, len(b), off); off += len(b)
open("BIBLIA98.ICO", "wb").write(out + b"".join(imgs))
