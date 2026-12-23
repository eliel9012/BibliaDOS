"""Gera BIBLIA98.ICO e BOTOES.BMP (barra de ferramentas, 20x20).

Desenho original, pixel a pixel e sem suavizar. O icone sai em 16, 32 e 48 pixels, com 16 e com 256 cores.
Sem bibliotecas externas."""
import math
import struct

PAL = [(0, 0, 0), (128, 0, 0), (0, 128, 0), (128, 128, 0), (0, 0, 128), (128, 0, 128), (0, 128, 128), (192, 192, 192),
       (128, 128, 128), (255, 0, 0), (0, 255, 0), (255, 255, 0), (0, 0, 255), (255, 0, 255), (0, 255, 255), (255, 255, 255)]
K, MAROON, GREEN, OLIVE, NAVY, PURPLE, TEAL, FACE, GRAY, RED, LIME, YELLOW, BLUE, PINK, CYAN, WHITE = range(16)


class Canvas:
    def __init__(self, w, h, fill):
        self.w, self.h, self.px = w, h, [[fill] * w for _ in range(h)]

    def set(self, x, y, c):
        if 0 <= x < self.w and 0 <= y < self.h:
            self.px[y][x] = c

    def rect(self, l, t, r, b, c, border=None):
        for y in range(t, b + 1):
            for x in range(l, r + 1):
                edge = x in (l, r) or y in (t, b)
                self.set(x, y, border if border is not None and edge else c)

    def line(self, x1, y1, x2, y2, c):
        n = max(abs(x2 - x1), abs(y2 - y1), 1)
        for i in range(n + 1):
            self.set(round(x1 + (x2 - x1) * i / n), round(y1 + (y2 - y1) * i / n), c)

    def disc(self, cx, cy, r, c, border=None):
        for y in range(self.h):
            for x in range(self.w):
                d = math.hypot(x - cx, y - cy)
                if d <= r:
                    self.set(x, y, border if border is not None and d > r - 1 else c)

    def map(self, x0, y0, rows, colors):
        for y, row in enumerate(rows):
            for x, ch in enumerate(row):
                if ch != ".":
                    self.set(x0 + x, y0 + y, colors[ch])


# ---------------------------------------------------------------- barra de ferramentas

def arrow(c, left):
    rows = ["......#.......", ".....##.......", "....#%#.......", "...#%%#######.", "..#%%%%%%%%%#.", ".#%%%%%%%%%%#.", "..#%%%%%%%%%#.",
            "...#%%#######.", "....#%#.......", ".....##.......", "......#......."]
    c.map(3, 5, rows if left else [r[::-1] for r in rows], {"#": NAVY, "%": BLUE})


def page(c, down):
    c.rect(3, 1, 13, 15, WHITE, K)
    c.set(13, 1, FACE); c.set(12, 1, FACE); c.set(13, 2, FACE)
    c.line(11, 1, 13, 3, K); c.line(11, 1, 11, 3, K); c.line(11, 3, 13, 3, K)
    for y in (5, 7, 9, 11, 13):
        c.line(5, y, 11, y, GRAY)
    rows = ["...##...", "..#%%#..", ".#%%%%#.", "#%%%%%%#", "###%%###", "..#%%#..", "..#%%#..", "..####.."]
    c.map(10, 11, rows[::-1] if down else rows, {"#": GREEN, "%": LIME})


def ribbon(c):
    c.rect(2, 3, 17, 16, WHITE, K)
    c.line(9, 3, 9, 16, GRAY); c.line(10, 3, 10, 16, K)
    for y in (6, 8, 10, 12):
        c.line(4, y, 7, y, GRAY)
    c.map(12, 2, ["####", "#%%#", "#%%#", "#%%#", "#%%#", "#%%#", "#%%#", "#%%#", "#%%#", "#..#"], {"#": MAROON, "%": RED})


def copy(c):
    def sheet(x, y):
        c.rect(x, y, x + 9, y + 11, WHITE, K)
        for i in range(3):
            c.set(x + 9 - i, y, FACE); c.set(x + 9, y + i, FACE)
        c.line(x + 7, y, x + 9, y + 2, K); c.line(x + 7, y, x + 7, y + 2, K); c.line(x + 7, y + 2, x + 9, y + 2, K)
        for i in range(3):
            c.line(x + 2, y + 4 + 2 * i, x + 7, y + 4 + 2 * i, NAVY)
    sheet(2, 2)
    sheet(8, 6)


def letter(c, big):
    if big:
        c.map(2, 3, ["......##......", ".....####.....", ".....####.....", "....##..##....", "....##..##....", "...##....##...", "...##....##...",
                     "..##########..", "..##########..", ".##........##.", ".##........##.", "####......####", "####......####"], {"#": NAVY})
        c.map(14, 1, ["..#..", ".###.", "#####"], {"#": RED})
    else:
        c.map(3, 7, ["....##....", "....##....", "...####...", "...#..#...", "..##..##..", "..######..", ".##....##.", ".##....##.", "####..####"], {"#": NAVY})
        c.map(14, 3, ["#####", ".###.", "..#.."], {"#": RED})


def about(c):
    c.rect(2, 2, 17, 13, WHITE, K)
    for x, y in ((2, 2), (17, 2), (2, 13), (17, 13)):
        c.set(x, y, FACE)
    c.map(4, 13, ["WW.", "WK.", "K.."], {"W": WHITE, "K": K})
    c.set(3, 13, K); c.set(3, 14, K); c.set(3, 15, K); c.set(4, 16, K)
    c.map(7, 4, [".####.", "##..##", "....##", "...##.", "..##..", "......", "..##.."], {"#": BLUE})


def strip(size, painters):
    out = Canvas(size * len(painters), size, FACE)
    for i, paint in enumerate(painters):
        cell = Canvas(size, size, FACE)
        paint(cell)
        for y in range(size):
            out.px[y][i * size:(i + 1) * size] = cell.px[y]
    return out


def bmp4(c):
    rows = b""
    for row in reversed(c.px):
        line = b"".join(bytes([row[i] << 4 | (row[i + 1] if i + 1 < c.w else 0)]) for i in range(0, c.w, 2))
        rows += line + b"\0" * (-len(line) % 4)
    pal = b"".join(bytes((b, g, r, 0)) for r, g, b in PAL)
    head = struct.pack("<IiiHHIIiiII", 40, c.w, c.h, 1, 4, 0, len(rows), 0, 0, 16, 0)
    return b"BM" + struct.pack("<IHHI", 14 + 40 + 64 + len(rows), 0, 0, 14 + 40 + 64) + head + pal + rows


# ---------------------------------------------------------------- icone: a Biblia fechada, com a cruz e a fita

LEATHER, LIGHT, DARK, EDGE = (128, 32, 24), (184, 72, 56), (88, 16, 16), (40, 0, 0)
GOLD, GOLD_LO, PAGE, PAGE_LO, RIB, RIB_LO = (248, 208, 88), (184, 128, 24), (255, 248, 224), (200, 184, 144), (232, 32, 32), (144, 0, 16)
NEAR = {LEATHER: MAROON, LIGHT: RED, DARK: MAROON, EDGE: K, GOLD: YELLOW, GOLD_LO: OLIVE, PAGE: WHITE, PAGE_LO: FACE, RIB: RED, RIB_LO: MAROON}

BOOK16 = ["................",
          "..eeeeeeeeeeee..",
          ".edlllllllllle..",
          ".edLLLLggLLLLe..",
          ".edLLLLggLLLLe..",
          ".edLLggggggLLe..",
          ".edLLggggggLLe..",
          ".edLLLLggLLLLe..",
          ".edLLLLggLLLLe..",
          ".edLLLLggLLLLe..",
          ".edLLLLggLLLLe..",
          ".edLLLLLLLLLLe..",
          ".epppppppppppe..",
          ".eqqqqqqqqRrqe..",
          "..eeeeeeeeRree..",
          "..........Rr...."]


def book(n):
    """Figura n x n: None (transparente) ou uma cor."""
    key = {"e": EDGE, "d": DARK, "l": LIGHT, "L": LEATHER, "g": GOLD, "p": PAGE, "q": PAGE_LO, "R": RIB, "r": RIB_LO}
    if n == 16:
        return [[key.get(ch) for ch in row] for row in BOOK16]
    c = Canvas(n, n, None)
    u = n // 16                                     # 2 ou 3
    l, t, r, b = 2 * u - 1, u - 1, 14 * u, 14 * u   # capa de tras e folhas
    pages = 2 * u
    c.rect(l, t, r, b, LEATHER, EDGE)
    c.rect(l + 1, b - pages, r - 1, b - 1, PAGE)
    for y in range(b - pages + 1, b - 1, 2):
        c.line(l + 2, y, r - 1, y, PAGE_LO)
    c.line(l + 1, b - pages - 1, r - 1, b - pages - 1, EDGE)
    front = b - pages - 2
    c.rect(l + 1, t + 1, l + 1 + u, front, DARK)                      # lombada
    c.line(l + 2 + u, t + 1, l + 2 + u, front, EDGE)
    c.line(l + 3 + u, t + 1, r - 1, t + 1, LIGHT)
    c.line(l + 3 + u, t + 1, l + 3 + u, front, LIGHT)
    c.line(r - 1, t + 2, r - 1, front, DARK)
    c.line(l + 4 + u, front, r - 1, front, DARK)
    for y in (t + 2 * u, front - 2 * u):                              # nervuras douradas
        c.line(l + 1, y, l + 1 + u, y, GOLD_LO)
    fl, ft, fr, fb = l + 3 + 2 * u, t + 1 + u, r - 1 - u, front - u   # filete
    for a in ((fl, ft, fr, ft), (fl, fb, fr, fb), (fl, ft, fl, fb), (fr, ft, fr, fb)):
        c.line(*a, GOLD_LO)
    w = u if (fr - fl + 1 - u) % 2 == 0 else u + 1
    x = fl + (fr - fl + 1 - w) // 2
    top, bot = ft + u, fb - u
    arm = top + (bot - top) // 4
    reach = 2 * u - (u == 3)
    for dx, dy, cl in ((1, 1, EDGE), (0, 0, GOLD)):
        c.rect(x + dx, top + dy, x + w - 1 + dx, bot + dy, cl)
        c.rect(x - reach + dx, arm + dy, x + w - 1 + reach + dx, arm + w - 1 + dy, cl)
    rx = r - 4 * u                                                    # fita
    c.rect(rx, b - pages, rx + u, n - 1, RIB)
    c.line(rx + u, b - pages, rx + u, n - 1, RIB_LO)
    c.set(rx + u // 2, n - 1, None)
    for x0, y0 in ((l, t), (r, t), (l, b), (r, b)):
        c.set(x0, y0, None)
    return c.px


def icon_image(n, colors):
    px = book(n)
    if colors == 16:
        bits, pal = 4, PAL
        idx = [[0 if p is None else NEAR[p] for p in row] for row in px]
    else:
        bits, pal = 8, list(NEAR) + [(0, 0, 0)]
        idx = [[len(pal) - 1 if p is None else pal.index(p) for p in row] for row in px]
        pal += [(0, 0, 0)] * (256 - len(pal))
    out = struct.pack("<IiiHHIIiiII", 40, n, 2 * n, 1, bits, 0, 0, 0, 0, 0, 0) + b"".join(bytes((b, g, r, 0)) for r, g, b in pal)
    for row in reversed(idx):
        line = bytes(row) if bits == 8 else bytes(row[i] << 4 | row[i + 1] for i in range(0, n, 2))
        out += line + bytes(-len(line) % 4)
    for row in reversed(px):
        v = 0
        for p in row:
            v = v << 1 | (p is None)
        line = v.to_bytes(n // 8, "big")
        out += line + bytes(-len(line) % 4)
    return out


def ico():
    images = [(n, colors, icon_image(n, colors)) for colors in (16, 256) for n in (32, 16, 48)]
    head, body, at = struct.pack("<HHH", 0, 1, len(images)), b"", 6 + 16 * len(images)
    for n, colors, data in images:
        head += struct.pack("<BBBBHHII", n, n, colors & 255, 0, 1, 4 if colors == 16 else 8, len(data), at + len(body))
        body += data
    return head + body


if __name__ == "__main__":
    open("BIBLIA98.ICO", "wb").write(ico())
    tools = [lambda c: arrow(c, True), lambda c: arrow(c, False), lambda c: page(c, False), lambda c: page(c, True), ribbon, copy,
             lambda c: letter(c, True), lambda c: letter(c, False), about]
    open("BOTOES.BMP", "wb").write(bmp4(strip(20, tools)))
