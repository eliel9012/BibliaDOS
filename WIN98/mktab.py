"""Gera TABELAS.H: CP850 -> Windows-1252 (dados do BibliaDOS) e tabela de busca sem acentos."""
import unicodedata

def row(vals):
    return ",".join("%d" % v for v in vals)

t850 = []
for b in range(128, 256):
    ch = bytes([b]).decode("cp850")
    try:
        t850.append(ch.encode("cp1252")[0])
    except UnicodeEncodeError:
        t850.append(ord("?"))

fold = []
for b in range(256):
    try:
        ch = bytes([b]).decode("cp1252")
    except UnicodeDecodeError:
        fold.append(b); continue
    base = "".join(c for c in unicodedata.normalize("NFD", ch) if not unicodedata.combining(c)).lower()
    if len(base) == 1 and ord(base) < 256:
        fold.append(ord(base))
    else:
        fold.append(b)

with open("TABELAS.H", "w", newline="\r\n") as f:
    f.write("/* Gerado por mktab.py. Nao edite. */\n")
    f.write("static const unsigned char T850[128] = {\n")
    for i in range(0, 128, 16): f.write(row(t850[i:i+16]) + ",\n")
    f.write("};\n/* minusculas sem acento, para a busca */\nstatic const unsigned char FOLD[256] = {\n")
    for i in range(0, 256, 16): f.write(row(fold[i:i+16]) + ",\n")
    f.write("};\n")
