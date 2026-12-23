/*
 * BIBLIA98 - Bíblia ACF para Windows 95/98/ME e Windows NT 4.0 (também em PowerPC).
 * C89, Win32 puro. Lê ACF.MET, ACF.IDX e ACF.DAT do BibliaDOS (texto em CP850)
 * e converte para Windows-1252 ao carregar.
 *
 * Este arquivo está em Windows-1252 (abre certo no Bloco de Notas do 98).
 * Compilar: BUILDOW.BAT (Open Watcom), BUILD.BAT (Dev-C++ / GCC) ou build.sh; NTPPC\build.sh para o PowerPC.
 *
 * © Eliel 2026 - licença MIT
 */
#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "TABELAS.H"

#define APP_VERSION "2.0"
#define APP_TITLE   "Bíblia 98"
#ifdef _M_PPC
#define APP_SYSTEM   "Windows NT 4.0 PowerPC"
#define APP_COMPILER "Feito com GCC."
#else
#define APP_SYSTEM   "Windows 95, 98, ME e NT 4.0"
#define APP_COMPILER "Feito em C e Win32 puro."
#endif
#define IDI_APP     1
#define IDB_TOOLS   2

#ifndef WM_MOUSEWHEEL
#define WM_MOUSEWHEEL 0x020A
#endif
#ifndef VK_OEM_PLUS
#define VK_OEM_PLUS  0xBB
#define VK_OEM_MINUS 0xBD
#endif
#ifndef TBSTYLE_FLAT
#define TBSTYLE_FLAT 0x0800
#endif

#define MAX_BOOKS  80
#define MAX_CHAPS  1300
#define MAX_RES    5000
#define MAX_ITEMS  400             /* versículos num capítulo */
#define MAX_TEXT   1000            /* letras num versículo */
#define MAX_MARKS  200
#define MAX_HIST   50
#define MAX_TERMS  8

/* ids */
#define ID_BOOKS    101
#define ID_CHAPS    102
#define ID_PANE     103
#define ID_EGOTO    104
#define ID_BGOTO    105
#define ID_EFIND    106
#define ID_BFIND    107
#define ID_SCOPE    108
#define ID_RES      109
#define ID_MARKS    110
#define ID_BREMOVE  111
#define ID_TABS     112
#define ID_BAR      113
#define ID_STATUS   114
#define CM_GOTO     201
#define CM_FIND     202
#define CM_COPY     203
#define CM_COPYCH   204
#define CM_BIGGER   205
#define CM_SMALLER  206
#define CM_ABOUT    207
#define CM_EXIT     208
#define CM_PREVCH   209
#define CM_NEXTCH   210
#define CM_BACK     211
#define CM_FORWARD  212
#define CM_MARK     213
#define CM_NEXTRES  214
#define CM_PREVRES  215
#define CM_TOOLBAR  216
#define CM_STATUS   217
#define CM_MARKS    218
#define CM_BOOKS    219
#define CM_CLEAR    220

/* layout */
#define GAP     6
#define EDIT_H  21
#define HEAD_H  42
#define CHAPS_W 46
#define GUTTER  56

/* Cores que existem em qualquer modo de vídeo, também em 256 cores. */
#define C_PAPER RGB(255, 251, 240)
#define C_SEL   RGB(166, 202, 240)
#define C_NUM   RGB(128, 0, 0)
#define C_FOUND RGB(255, 255, 0)

typedef struct {
    char name[48];
    char abbr[12];
    int  chaps;
    int  base;      /* índice do 1º capítulo em g_cvc/g_cstart */
} Book;

typedef struct {
    int  y, h;
} Item;

typedef struct {
    int bk, ch, sel, end;
} Place;

typedef struct {
    char s[80];
    int  n, prefix;
} Term;

static Book  g_book[MAX_BOOKS];
static int   g_nbooks, g_nchaps, g_ntstart;
static long  g_nverses;
static int   g_cvc[MAX_CHAPS];
static long  g_cstart[MAX_CHAPS];
static unsigned char *g_dat;
static unsigned long  g_datsz;
static unsigned char *g_idx;

static HINSTANCE g_inst;
static HWND g_hwnd, g_books, g_chaps, g_pane, g_egoto, g_efind, g_bgoto, g_bfind;
static HWND g_scope, g_list, g_marks, g_bremove, g_tabs, g_bar, g_stat;
static HFONT g_font, g_bold, g_big, g_text, g_num;
static HICON g_icon, g_icon_sm;
static char g_dir[MAX_PATH], g_ini[MAX_PATH];

/* estado */
static int  g_bk = 42, g_ch = 3;
static int  g_sel, g_end;          /* versículos marcados com o cursor; g_sel é onde a seleção começou */
static int  g_fsize = 17, g_left = 216, g_tab, g_drag, g_showbar = 1, g_showstat = 1;
static Item g_items[MAX_ITEMS];
static int  g_nitems, g_total_h, g_scroll;
static long g_res[MAX_RES], g_res_total = -1;
static int  g_nres;
static Term g_terms[MAX_TERMS];
static int  g_nterms;
static long g_mark[MAX_MARKS];     /* em ordem da Bíblia */
static int  g_nmarks;
static Place g_hist[MAX_HIST];
static int  g_nhist, g_hpos = -1;
static RECT g_head;                /* título do capítulo, na janela principal */

static void open_chapter(int bk, int ch, int sel, int end, int remember);

/* ------------------------------------------------------------ dados */

static int read_file(const char *name, unsigned char **buf, unsigned long *size)
{
    char path[MAX_PATH];
    HANDLE f;
    DWORD n, got = 0;
    sprintf(path, "%s%s", g_dir, name);
    f = CreateFile(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return 0;
    n = GetFileSize(f, NULL);
    *buf = n && n != 0xFFFFFFFF ? (unsigned char *)malloc(n + 1) : NULL;
    if (*buf && (!ReadFile(f, *buf, n, &got, NULL) || got != n)) {
        free(*buf);
        *buf = NULL;
    }
    CloseHandle(f);
    *size = n;
    return *buf != NULL;
}

static void cp850_to_1252(unsigned char *p, int n)
{
    int i;
    for (i = 0; i < n; i++)
        if (p[i] >= 128) p[i] = T850[p[i] - 128];
}

static int find_data_dir(void)
{
    char path[MAX_PATH], *p;
    GetModuleFileName(NULL, g_dir, sizeof(g_dir));
    p = strrchr(g_dir, '\\');
    if (p) p[1] = 0;
    strcpy(g_ini, g_dir);
    strcat(g_ini, "BIBLIA98.INI");
    sprintf(path, "%sACF.MET", g_dir);
    if (GetFileAttributes(path) != 0xFFFFFFFF) return 1;
    strcat(g_dir, "..\\");                 /* layout do repositório: WIN98\..\ACF.* */
    sprintf(path, "%sACF.MET", g_dir);
    return GetFileAttributes(path) != 0xFFFFFFFF;
}

static unsigned long voff(long gi)
{
    const unsigned char *p = g_idx + gi * 4;
    return p[0] | ((unsigned long)p[1] << 8) | ((unsigned long)p[2] << 16) | ((unsigned long)p[3] << 24);
}

static const char *load_data(void)
{
    unsigned char *m, *idx;
    unsigned long msz, isz, p;
    int i, j, ver, n, c;
    long vi;

    if (!find_data_dir())
        return "Não achei o ACF.MET.\nPonha ACF.MET, ACF.IDX e ACF.DAT na mesma pasta do BIBLIA98.EXE.";
    if (!read_file("ACF.MET", &m, &msz)) return "Não consegui ler o ACF.MET.";
    if (msz < 14 || memcmp(m, "ACFMET", 6) != 0) return "ACF.MET inválido.";
    ver = m[6];
    if (ver != 1 && ver != 2) return "Versão do ACF.MET não suportada.";
    g_nbooks = m[7];
    g_nchaps = m[8] | (m[9] << 8);
    g_nverses = (long)m[10] | ((long)m[11] << 8) | ((long)m[12] << 16) | ((long)m[13] << 24);
    if (g_nbooks < 1 || g_nbooks > MAX_BOOKS || g_nchaps > MAX_CHAPS) return "ACF.MET grande demais.";
    p = 14;
    for (i = 0; i < g_nbooks; i++) {
        if (p + 1 > msz) return "ACF.MET cortado.";
        n = m[p++];
        if (p + n > msz) return "ACF.MET cortado.";
        j = n < 47 ? n : 47;
        memcpy(g_book[i].name, m + p, j); g_book[i].name[j] = 0;
        cp850_to_1252((unsigned char *)g_book[i].name, j);
        p += n;
        g_book[i].abbr[0] = 0;
        if (ver >= 2) {
            if (p + 1 > msz) return "ACF.MET cortado.";
            n = m[p++];
            if (p + n > msz) return "ACF.MET cortado.";
            j = n < 11 ? n : 11;
            memcpy(g_book[i].abbr, m + p, j); g_book[i].abbr[j] = 0;
            cp850_to_1252((unsigned char *)g_book[i].abbr, j);
            p += n;
        }
        if (p + 1 > msz) return "ACF.MET cortado.";
        g_book[i].chaps = m[p++];
    }
    c = 0; vi = 0;
    for (i = 0; i < g_nbooks; i++) {
        g_book[i].base = c;
        for (j = 0; j < g_book[i].chaps; j++) {
            if (c >= MAX_CHAPS || p + 2 > msz) return "ACF.MET cortado.";
            g_cvc[c] = m[p] | (m[p + 1] << 8);
            if (g_cvc[c] > MAX_ITEMS) return "ACF.MET inconsistente.";
            g_cstart[c] = vi;
            vi += g_cvc[c];
            p += 2; c++;
        }
    }
    free(m);
    if (c != g_nchaps || vi != g_nverses) return "ACF.MET inconsistente.";
    g_ntstart = (g_nbooks == 66) ? 39 : g_nbooks;

    if (!read_file("ACF.IDX", &idx, &isz)) return "Não consegui ler o ACF.IDX.";
    if (isz < (unsigned long)g_nverses * 4) return "ACF.IDX curto demais.";
    g_idx = idx;
    if (!read_file("ACF.DAT", &g_dat, &g_datsz)) return "Não consegui ler o ACF.DAT.";
    for (vi = 0; vi < g_nverses; vi++) {
        unsigned long o = voff(vi);
        if (o + 2 > g_datsz) return "ACF.DAT não confere com o ACF.IDX.";
        n = g_dat[o] | (g_dat[o + 1] << 8);
        if (n > MAX_TEXT || o + 2 + n > g_datsz) return "ACF.DAT não confere com o ACF.IDX.";
        cp850_to_1252(g_dat + o + 2, n);
    }
    return NULL;
}

static const char *vtext(long gi, int *len)
{
    unsigned char *p = g_dat + voff(gi);
    *len = p[0] | (p[1] << 8);
    return (const char *)p + 2;
}

static long verse_gi(int bk, int ch, int v)
{
    return g_cstart[g_book[bk].base + ch - 1] + v - 1;
}

static void locate(long gi, int *bk, int *ch, int *v)
{
    int lo = 0, hi = g_nchaps - 1, mid, b;
    while (lo < hi) {
        mid = (lo + hi + 1) / 2;
        if (g_cstart[mid] <= gi) lo = mid; else hi = mid - 1;
    }
    for (b = g_nbooks - 1; b > 0 && g_book[b].base > lo; b--) ;
    *bk = b;
    *ch = lo - g_book[b].base + 1;
    *v = (int)(gi - g_cstart[lo]) + 1;
}

static int chap_verses(int bk, int ch)
{
    return g_cvc[g_book[bk].base + ch - 1];
}

/* ------------------------------------------------------------ texto */

static void fold_str(const char *s, int n, char *out)
{
    int i;
    for (i = 0; i < n; i++) out[i] = (char)FOLD[(unsigned char)s[i]];
    out[n] = 0;
}

static void ref_str(long gi, char *out)
{
    int b, c, v;
    locate(gi, &b, &c, &v);
    sprintf(out, "%s %d:%d", g_book[b].name, c, v);
}

static HFONT mkfont(const char *face, int h, int bold)
{
    return CreateFont(h, 0, 0, 0, bold ? FW_BOLD : FW_NORMAL, 0, 0, 0, ANSI_CHARSET,
                      OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                      DEFAULT_PITCH | FF_DONTCARE, face);
}

static void make_text_fonts(void)
{
    if (g_text) DeleteObject(g_text);
    if (g_num) DeleteObject(g_num);
    g_text = mkfont("Times New Roman", -g_fsize, 0);
    g_num = mkfont("MS Sans Serif", -(g_fsize * 6 / 10 + 2), 1);
}

static void set_status(const char *s)
{
    SendMessage(g_stat, SB_SETTEXT, 0, (LPARAM)s);
}

static void copy_text(const char *s)
{
    HGLOBAL h;
    char *p;
    size_t n = strlen(s) + 1;
    if (!OpenClipboard(g_hwnd)) return;
    EmptyClipboard();
    h = GlobalAlloc(GMEM_MOVEABLE, n);
    if (h) {
        p = (char *)GlobalLock(h);
        memcpy(p, s, n);
        GlobalUnlock(h);
        SetClipboardData(CF_TEXT, h);
    }
    CloseClipboard();
}

/* ------------------------------------------------------------ busca */

static int is_word(unsigned char c)
{
    return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c >= 0xC0;
}

/* Onde o termo aparece em t (já sem acento), a partir de from; -1 se não aparece. Só vale palavra inteira;
 * com * no fim do termo, basta o começo da palavra ("amor*" acha amores). */
static int find_term(const char *t, const Term *q, int from)
{
    const char *p = t + from;
    while ((p = strstr(p, q->s)) != NULL) {
        if ((p == t || !is_word((unsigned char)p[-1])) && (q->prefix || !is_word((unsigned char)p[q->n])))
            return (int)(p - t);
        p++;
    }
    return -1;
}

/* Separa a busca em termos: palavras soltas (todas têm de aparecer) e "frases entre aspas". */
static void parse_query(const char *text)
{
    char q[128];
    int i = 0, n = (int)strlen(text), quoted;
    Term *t;
    if (n > 127) n = 127;
    fold_str(text, n, q);
    g_nterms = 0;
    while (q[i] && g_nterms < MAX_TERMS) {
        quoted = q[i] == '"';
        if (!quoted && q[i] != '*' && !is_word((unsigned char)q[i])) {
            i++;
            continue;
        }
        i += quoted;
        t = &g_terms[g_nterms];
        t->n = t->prefix = 0;
        while (q[i] && q[i] != '"' && (quoted || q[i] != ' ')) {
            if (t->n < (int)sizeof(t->s) - 1) t->s[t->n++] = q[i];
            i++;
        }
        i += q[i] == '"';
        while (t->n && !is_word((unsigned char)t->s[t->n - 1])) {
            if (t->s[t->n - 1] == '*') t->prefix = 1;
            t->n--;
        }
        t->s[t->n] = 0;
        if (t->n) g_nterms++;
    }
}

/* Marca em hit as letras do versículo que fazem parte da busca; devolve a posição da primeira, ou -1. */
static int mark_found(const char *t, int len, char *hit)
{
    char f[MAX_TEXT + 1];
    int i, p, first = -1;
    memset(hit, 0, len);
    if (!g_nterms) return -1;
    fold_str(t, len, f);
    for (i = 0; i < g_nterms; i++)
        for (p = 0; (p = find_term(f, &g_terms[i], p)) >= 0; p += g_terms[i].n) {
            memset(hit + p, 1, g_terms[i].n);
            if (first < 0 || p < first) first = p;
        }
    return first;
}

/* ------------------------------------------------------------ painel de leitura */

static int light_window(void)
{
    COLORREF c = GetSysColor(COLOR_WINDOW);
    return GetRValue(c) + GetGValue(c) + GetBValue(c) > 384;
}

/* Cor chapada: com pincel, algumas placas de vídeo pontilham a cor. */
static void fill(HDC dc, int l, int t, int r, int b, COLORREF color)
{
    RECT rc;
    COLORREF old = SetBkColor(dc, color);
    SetRect(&rc, l, t, r, b);
    ExtTextOut(dc, 0, 0, ETO_OPAQUE, &rc, "", 0, NULL);
    SetBkColor(dc, old);
}

/* Escreve o texto quebrando as linhas na largura w e pinta as palavras achadas. Com draw = 0, só mede. Devolve a altura. */
static int flow(HDC dc, const char *t, int len, int x, int y, int w, int draw)
{
    TEXTMETRIC tm;
    SIZE word, full;
    char hit[MAX_TEXT + 1];
    int i = 0, end, next, cx = 0, top = y, a, b;
    GetTextMetrics(dc, &tm);
    if (draw) mark_found(t, len, hit);
    while (i < len) {
        for (end = i; end < len && t[end] != ' '; end++) ;
        for (next = end; next < len && t[next] == ' '; next++) ;
        GetTextExtentPoint32(dc, t + i, end - i, &word);
        if (cx && cx + word.cx > w) {
            cx = 0;
            y += tm.tmHeight;
        }
        GetTextExtentPoint32(dc, t + i, next - i, &full);
        if (draw) {
            for (a = i; a < end && !hit[a]; a++) ;
            for (b = end; b > a && !hit[b - 1]; b--) ;
            if (a < b) {
                SIZE s0, s1;
                COLORREF old = SetTextColor(dc, RGB(0, 0, 0));
                GetTextExtentPoint32(dc, t + i, a - i, &s0);
                GetTextExtentPoint32(dc, t + i, b - i, &s1);
                fill(dc, x + cx + s0.cx, y + 1, x + cx + s1.cx, y + tm.tmHeight, C_FOUND);
                TextOut(dc, x + cx, y, t + i, end - i);
                SetTextColor(dc, old);
            } else TextOut(dc, x + cx, y, t + i, end - i);
        }
        cx += full.cx;
        i = next;
    }
    return y - top + tm.tmHeight;
}

static void pane_size(int *w, int *h)
{
    RECT rc;
    GetClientRect(g_pane, &rc);
    *w = rc.right;
    *h = rc.bottom;
}

static void pane_scrollbar(void)
{
    SCROLLINFO si;
    int w, h;
    pane_size(&w, &h);
    if (g_scroll > g_total_h - h) g_scroll = g_total_h - h;
    if (g_scroll < 0) g_scroll = 0;
    memset(&si, 0, sizeof(si));
    si.cbSize = sizeof(si);
    si.fMask = SIF_RANGE | SIF_PAGE | SIF_POS | SIF_DISABLENOSCROLL;
    si.nMax = g_total_h > 0 ? g_total_h - 1 : 0;
    si.nPage = h;
    si.nPos = g_scroll;
    SetScrollInfo(g_pane, SB_VERT, &si, TRUE);
}

static void layout_pane(void)
{
    HDC dc;
    HFONT old;
    const char *t;
    int i, y = 10, w, h, len;
    pane_size(&w, &h);
    w -= GUTTER + 14;
    if (w < 80) w = 80;
    dc = GetDC(g_pane);
    old = (HFONT)SelectObject(dc, g_text);
    for (i = 0; i < g_nitems; i++) {
        t = vtext(verse_gi(g_bk, g_ch, i + 1), &len);
        g_items[i].y = y;
        g_items[i].h = flow(dc, t, len, 0, 0, w, 0) + 6;
        y += g_items[i].h;
    }
    SelectObject(dc, old);
    ReleaseDC(g_pane, dc);
    g_total_h = y + 10;
    pane_scrollbar();
}

/* Rola o mínimo para o versículo i aparecer inteiro; com far, quem está fora da tela fica com folga em cima. */
static void show_item(int i, int far_top)
{
    int w, h, top, bottom;
    if (i < 0 || i >= g_nitems) return;
    pane_size(&w, &h);
    top = g_items[i].y - 6;
    bottom = g_items[i].y + g_items[i].h;
    if (top < g_scroll || bottom > g_scroll + h) {
        if (far_top) g_scroll = top - h / 4;
        else if (top < g_scroll || bottom - top > h) g_scroll = top;
        else g_scroll = bottom - h;
    }
    pane_scrollbar();
}

static int find_mark(long gi)
{
    int i;
    for (i = 0; i < g_nmarks; i++) if (g_mark[i] == gi) return i;
    return -1;
}

/* fita vermelha na margem */
static void draw_ribbon(HDC dc, int x, int y)
{
    POINT p[5];
    HBRUSH br = CreateSolidBrush(RGB(255, 0, 0)), oldb = (HBRUSH)SelectObject(dc, br);
    HPEN pen = CreatePen(PS_SOLID, 1, C_NUM), oldp = (HPEN)SelectObject(dc, pen);
    p[0].x = x;     p[0].y = y;
    p[1].x = x + 8; p[1].y = y;
    p[2].x = x + 8; p[2].y = y + 13;
    p[3].x = x + 4; p[3].y = y + 9;
    p[4].x = x;     p[4].y = y + 13;
    Polygon(dc, p, 5);
    SelectObject(dc, oldp);
    SelectObject(dc, oldb);
    DeleteObject(pen);
    DeleteObject(br);
}

static void paint_pane(HWND hwnd)
{
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(hwnd, &ps), mem = CreateCompatibleDC(dc);
    HBITMAP bmp, oldb;
    HFONT oldf;
    RECT r;
    int i, y, w, h, len, light = light_window(), lo = g_sel < g_end ? g_sel : g_end, hi = g_sel < g_end ? g_end : g_sel, sel;
    COLORREF ink = light ? RGB(0, 0, 0) : GetSysColor(COLOR_WINDOWTEXT);
    TEXTMETRIC tt, tn;
    char num[16];
    const char *t;

    pane_size(&w, &h);
    bmp = CreateCompatibleBitmap(dc, w, h);
    oldb = (HBITMAP)SelectObject(mem, bmp);
    fill(mem, 0, 0, w, h, light ? C_PAPER : GetSysColor(COLOR_WINDOW));
    SetBkMode(mem, TRANSPARENT);
    oldf = (HFONT)SelectObject(mem, g_num);
    GetTextMetrics(mem, &tn);
    SelectObject(mem, g_text);
    GetTextMetrics(mem, &tt);
    for (i = 0; i < g_nitems; i++) {
        y = g_items[i].y - g_scroll;
        if (y + g_items[i].h < 0) continue;
        if (y > h) break;
        sel = i + 1 >= lo && i + 1 <= hi;
        if (sel) fill(mem, 0, y - 3, w, y + g_items[i].h - 3, light ? C_SEL : GetSysColor(COLOR_HIGHLIGHT));
        if (find_mark(verse_gi(g_bk, g_ch, i + 1)) >= 0) draw_ribbon(mem, 6, y + 1);
        sprintf(num, "%d", i + 1);
        SelectObject(mem, g_num);
        SetTextColor(mem, sel && !light ? GetSysColor(COLOR_HIGHLIGHTTEXT) : light ? C_NUM : ink);
        SetRect(&r, 0, y + tt.tmAscent - tn.tmAscent, GUTTER - 10, y + 60);
        DrawText(mem, num, -1, &r, DT_RIGHT | DT_SINGLELINE | DT_NOPREFIX);
        SelectObject(mem, g_text);
        SetTextColor(mem, sel && !light ? GetSysColor(COLOR_HIGHLIGHTTEXT) : ink);
        t = vtext(verse_gi(g_bk, g_ch, i + 1), &len);
        flow(mem, t, len, GUTTER, y, w - GUTTER - 14 < 80 ? 80 : w - GUTTER - 14, 1);
    }
    BitBlt(dc, 0, 0, w, h, mem, 0, 0, SRCCOPY);
    SelectObject(mem, oldf);
    SelectObject(mem, oldb);
    DeleteObject(bmp);
    DeleteDC(mem);
    EndPaint(hwnd, &ps);
}

static int item_at(int y)
{
    int i;
    y += g_scroll;
    for (i = 0; i < g_nitems; i++)
        if (y >= g_items[i].y - 3 && y < g_items[i].y + g_items[i].h - 3) return i;
    return -1;
}

static void pane_scroll_by(int dy)
{
    g_scroll += dy;
    pane_scrollbar();
    InvalidateRect(g_pane, NULL, FALSE);
}

/* ------------------------------------------------------------ navegação */

static int book_item(int bk)
{
    return bk < g_ntstart ? bk + 1 : bk + 2;
}

static void enable(int id, int on)
{
    SendMessage(g_bar, TB_ENABLEBUTTON, id, MAKELONG(on != 0, 0));
    EnableMenuItem(GetMenu(g_hwnd), id, MF_BYCOMMAND | (on ? MF_ENABLED : MF_GRAYED));
}

/* "João 3:16-18", ou só o capítulo quando nada está selecionado */
static void sel_ref(char *out)
{
    int lo = g_sel < g_end ? g_sel : g_end, hi = g_sel < g_end ? g_end : g_sel;
    sprintf(out, "%s %d", g_book[g_bk].name, g_ch);
    if (lo > 0) sprintf(out + strlen(out), ":%d", lo);
    if (hi > lo) sprintf(out + strlen(out), "-%d", hi);
}

static void update_state(void)
{
    char s[80];
    int marked = g_sel > 0 && find_mark(verse_gi(g_bk, g_ch, g_sel)) >= 0;
    sel_ref(s);
    SendMessage(g_stat, SB_SETTEXT, 1, (LPARAM)s);
    enable(CM_BACK, g_hpos > 0);
    enable(CM_FORWARD, g_hpos < g_nhist - 1);
    enable(CM_PREVCH, g_bk > 0 || g_ch > 1);
    enable(CM_NEXTCH, g_bk < g_nbooks - 1 || g_ch < g_book[g_bk].chaps);
    enable(CM_MARK, g_sel > 0);
    enable(CM_COPY, g_sel > 0);
    enable(CM_CLEAR, g_nterms > 0 || g_sel > 0);
    enable(CM_NEXTRES, g_nres > 0);
    enable(CM_PREVRES, g_nres > 0);
    enable(CM_BIGGER, g_fsize < 30);
    enable(CM_SMALLER, g_fsize > 12);
    CheckMenuItem(GetMenu(g_hwnd), CM_MARK, MF_BYCOMMAND | (marked ? MF_CHECKED : MF_UNCHECKED));
    SendMessage(g_bar, TB_CHECKBUTTON, CM_MARK, MAKELONG(marked, 0));
}

static void fill_chaps(void)
{
    int i;
    SendMessage(g_chaps, WM_SETREDRAW, FALSE, 0);
    SendMessage(g_chaps, LB_RESETCONTENT, 0, 0);
    for (i = 1; i <= g_book[g_bk].chaps; i++) SendMessage(g_chaps, LB_ADDSTRING, 0, i);
    SendMessage(g_chaps, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(g_chaps, NULL, TRUE);
}

static void select_verses(int sel, int end)
{
    g_sel = sel;
    g_end = end;
    if (g_hpos >= 0) {
        g_hist[g_hpos].sel = sel;
        g_hist[g_hpos].end = end;
    }
    InvalidateRect(g_pane, NULL, FALSE);
    update_state();
}

static void open_chapter(int bk, int ch, int sel, int end, int remember)
{
    char s[80];
    if (bk < 0 || bk >= g_nbooks) return;
    if (ch < 1) ch = 1;
    if (ch > g_book[bk].chaps) ch = g_book[bk].chaps;
    if (remember && (g_hpos < 0 || g_hist[g_hpos].bk != bk || g_hist[g_hpos].ch != ch)) {
        if (g_hpos == MAX_HIST - 1) memmove(g_hist, g_hist + 1, sizeof(Place) * --g_hpos + sizeof(Place));
        g_hpos++;
        g_nhist = g_hpos + 1;                        /* ir a outro lugar apaga o que havia para "Avançar" */
        g_hist[g_hpos].bk = bk;
        g_hist[g_hpos].ch = ch;
    }
    g_nitems = chap_verses(bk, ch);
    if (sel < 0) sel = 0;
    if (sel > g_nitems) sel = g_nitems;
    if (end < sel) end = sel;
    if (end > g_nitems) end = g_nitems;
    if (bk != g_bk || SendMessage(g_chaps, LB_GETCOUNT, 0, 0) != g_book[bk].chaps) {
        g_bk = bk;
        fill_chaps();
    }
    g_ch = ch;
    g_scroll = 0;
    layout_pane();
    if (sel > 0) {
        show_item(end - 1, 1);
        show_item(sel - 1, 1);
    }
    select_verses(sel, end);
    SendMessage(g_books, LB_SETCURSEL, book_item(bk), 0);
    SendMessage(g_chaps, LB_SETCURSEL, ch - 1, 0);
    sprintf(s, "%s %d - " APP_TITLE, g_book[bk].name, ch);
    SetWindowText(g_hwnd, s);
    InvalidateRect(g_hwnd, &g_head, FALSE);
    set_status(sel > 0 ? "Shift+clique seleciona vários versículos; duplo clique copia."
                       : "Setas: versículo; Esquerda e Direita: capítulo; Ctrl+F: buscar; Ctrl+G: ir para.");
}

static void move_chapter(int d)
{
    int bk = g_bk, ch = g_ch + d;
    if (ch < 1) {
        if (bk == 0) return;
        bk--;
        ch = g_book[bk].chaps;
    } else if (ch > g_book[bk].chaps) {
        if (bk == g_nbooks - 1) return;
        bk++;
        ch = 1;
    }
    open_chapter(bk, ch, 0, 0, 1);
}

static void move_history(int d)
{
    Place *p;
    if (g_hpos + d < 0 || g_hpos + d >= g_nhist) return;
    g_hpos += d;
    p = &g_hist[g_hpos];
    open_chapter(p->bk, p->ch, p->sel, p->end, 0);
}

static void open_verse(long gi)
{
    int b, c, v;
    locate(gi, &b, &c, &v);
    open_chapter(b, c, v, v, 1);
}

static void show_tab(int tab)
{
    int i;
    HWND all[3][5];
    memset(all, 0, sizeof(all));
    all[0][0] = g_egoto; all[0][1] = g_bgoto; all[0][2] = g_books; all[0][3] = g_chaps;
    all[1][0] = g_efind; all[1][1] = g_bfind; all[1][2] = g_scope; all[1][3] = g_list;
    all[2][0] = g_marks; all[2][1] = g_bremove;
    g_tab = tab;
    SendMessage(g_tabs, TCM_SETCURSEL, tab, 0);
    for (i = 0; i < 15; i++) if (all[i / 5][i % 5]) ShowWindow(all[i / 5][i % 5], i / 5 == tab ? SW_SHOW : SW_HIDE);
}

static void do_search(void)
{
    static const char *const where[4] = { "na Bíblia toda", "no Antigo Testamento", "no Novo Testamento", "neste livro" };
    char q[128], f[MAX_TEXT + 1], s[160];
    long gi, from = 0, to = g_nverses, nt = g_ntstart < g_nbooks ? verse_gi(g_ntstart, 1, 1) : g_nverses;
    int i, len, letters = 0, scope = (int)SendMessage(g_scope, CB_GETCURSEL, 0, 0);
    const char *t;
    HCURSOR oc;

    GetWindowText(g_efind, q, sizeof(q));
    parse_query(q);
    for (i = 0; i < g_nterms; i++) letters += g_terms[i].n;
    if (letters < 2) {
        g_nterms = 0;
        set_status("Digite pelo menos 2 letras. Exemplos: amor, amor*, fé esperança, \"no princípio\"");
        MessageBeep(MB_OK);
        return;
    }
    if (scope == 1) to = nt;
    if (scope == 2) from = nt;
    if (scope == 3) {
        from = verse_gi(g_bk, 1, 1);
        to = verse_gi(g_bk, g_book[g_bk].chaps, 1) + chap_verses(g_bk, g_book[g_bk].chaps);
    }
    oc = SetCursor(LoadCursor(NULL, IDC_WAIT));
    g_nres = 0;
    g_res_total = 0;
    for (gi = from; gi < to; gi++) {
        t = vtext(gi, &len);
        fold_str(t, len, f);
        for (i = 0; i < g_nterms && find_term(f, &g_terms[i], 0) >= 0; i++) ;
        if (i < g_nterms) continue;
        if (g_nres < MAX_RES) g_res[g_nres++] = gi;
        g_res_total++;
    }
    SendMessage(g_list, WM_SETREDRAW, FALSE, 0);
    SendMessage(g_list, LB_RESETCONTENT, 0, 0);
    for (i = 0; i < g_nres; i++) SendMessage(g_list, LB_ADDSTRING, 0, i);
    SendMessage(g_list, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(g_list, NULL, TRUE);
    SetCursor(oc);
    InvalidateRect(g_pane, NULL, FALSE);
    update_state();
    if (scope < 0 || scope > 3) scope = 0;
    if (!g_nres) {
        sprintf(s, "Nenhum versículo %s. Dica: amor* também acha amores e amorosa.", where[scope]);
        MessageBeep(MB_OK);
    } else if (g_res_total > g_nres) sprintf(s, "%ld versículos %s; a lista mostra os primeiros %d.", g_res_total, where[scope], g_nres);
    else sprintf(s, "%ld versículo%s %s. F3 vai para o próximo.", g_res_total, g_res_total == 1 ? "" : "s", where[scope]);
    set_status(s);
    if (g_nres) SetFocus(g_list);
}

static void next_result(int d)
{
    int i = (int)SendMessage(g_list, LB_GETCURSEL, 0, 0);
    if (!g_nres) return;
    i = i < 0 ? (d > 0 ? 0 : g_nres - 1) : (i + d + g_nres) % g_nres;
    SendMessage(g_list, LB_SETCURSEL, i, 0);
    open_verse(g_res[i]);
}

static int parse_ref(const char *in, int *bk, int *ch, int *v, int *end)
{
    char s[80], name[80], fname[80], lname[80], cand[80];
    int n, i, j, k, best = -1, pass;

    strncpy(s, in, sizeof(s) - 1); s[sizeof(s) - 1] = 0;
    n = (int)strlen(s);
    while (n > 0 && s[n - 1] == ' ') s[--n] = 0;
    i = n;
    while (i > 0 && ((s[i - 1] >= '0' && s[i - 1] <= '9') || s[i - 1] == ':' || s[i - 1] == '.' ||
                     s[i - 1] == ',' || s[i - 1] == '-' || s[i - 1] == ' '))
        i--;
    /* "1 co" e "1co": o dígito do começo é do nome do livro */
    if (i == 0) return 0;
    *ch = 1; *v = *end = 0;
    if (i < n) {
        const char *p = s + i;
        while (*p == ' ') p++;
        *ch = atoi(p);
        while (*p >= '0' && *p <= '9') p++;
        while (*p == ':' || *p == '.' || *p == ',' || *p == ' ') p++;
        if (*p) *v = atoi(p);
        while (*p >= '0' && *p <= '9') p++;          /* jo 3:16-18 */
        while (*p == '-' || *p == ' ') p++;
        if (*v > 0 && *p) *end = atoi(p);
        if (*ch < 1) *ch = 1;
    }
    for (j = 0, k = 0; j < i; j++) if (s[j] != ' ') name[k++] = s[j];
    name[k] = 0;
    if (!k) return 0;
    fold_str(name, k, fname);
    strcpy(lname, name);
    CharLower(lname);
    /* 1) abreviação exata ("jó" é Jó, "jo" é João)  2) sem acento  3) nome  4) começo do nome */
    for (pass = 0; pass < 4 && best < 0; pass++) {
        for (j = 0; j < g_nbooks && best < 0; j++) {
            int m;
            if (pass < 2) {
                strcpy(cand, g_book[j].abbr);
            } else {
                for (m = 0, k = 0; g_book[j].name[m]; m++)
                    if (g_book[j].name[m] != ' ') cand[k++] = g_book[j].name[m];
                cand[k] = 0;
            }
            if (pass == 0) { if (strcmp(lname, cand) == 0) best = j; continue; }
            fold_str(cand, (int)strlen(cand), cand);
            if (pass == 3) { if (strncmp(cand, fname, strlen(fname)) == 0) best = j; }
            else if (strcmp(cand, fname) == 0) best = j;
        }
    }
    if (best < 0) return 0;
    *bk = best;
    return 1;
}

static void do_goto(void)
{
    char s[80], msg[160];
    int bk, ch, v, end;
    GetWindowText(g_egoto, s, sizeof(s));
    if (!parse_ref(s, &bk, &ch, &v, &end)) {
        sprintf(msg, "Não entendi \"%s\". Exemplos: jo 3:16, sl 23, 1co 13:4-7, romanos 8:28", s);
        set_status(msg);
        MessageBeep(MB_OK);
        return;
    }
    open_chapter(bk, ch, v, end, 1);
    SetFocus(g_pane);
}

/* Copia os versículos selecionados (ou o capítulo todo) com a referência. */
static void copy_verses(int whole)
{
    int lo = g_sel < g_end ? g_sel : g_end, hi = g_sel < g_end ? g_end : g_sel, i, len, pos = 0;
    char *buf, ref[80], s[120];
    const char *t;
    sel_ref(ref);
    if (whole) {
        lo = 1;
        hi = g_nitems;
        sprintf(ref, "%s %d", g_book[g_bk].name, g_ch);
    }
    if (lo < 1) {
        set_status("Clique num versículo primeiro.");
        return;
    }
    buf = (char *)malloc((hi - lo + 1) * (MAX_TEXT + 16) + 200);
    if (!buf) return;
    for (i = lo; i <= hi; i++) {
        t = vtext(verse_gi(g_bk, g_ch, i), &len);
        if (hi > lo) pos += sprintf(buf + pos, "%d ", i);
        memcpy(buf + pos, t, len);
        pos += len;
        buf[pos++] = '\r';
        buf[pos++] = '\n';
    }
    sprintf(buf + pos, "(%s ACF)", ref);
    copy_text(buf);
    free(buf);
    sprintf(s, "%s: copiado para a área de transferência.", ref);
    set_status(s);
}

static void set_font_size(int s)
{
    int top;
    if (s < 12) s = 12;
    if (s > 30) s = 30;
    if (s == g_fsize) return;
    top = item_at(12);                               /* mantém no alto o versículo que já estava lá */
    g_fsize = s;
    make_text_fonts();
    layout_pane();
    if (top >= 0) g_scroll = g_items[top].y - 10;
    pane_scrollbar();
    InvalidateRect(g_pane, NULL, FALSE);
    update_state();
}

/* ------------------------------------------------------------ marcadores */

static void write_int(const char *section, const char *key, int v)
{
    char s[16];
    sprintf(s, "%d", v);
    WritePrivateProfileString(section, key, s, g_ini);
}

static void fill_marks(int sel)
{
    int i;
    SendMessage(g_marks, WM_SETREDRAW, FALSE, 0);
    SendMessage(g_marks, LB_RESETCONTENT, 0, 0);
    for (i = 0; i < g_nmarks; i++) SendMessage(g_marks, LB_ADDSTRING, 0, i);
    if (sel >= g_nmarks) sel = g_nmarks - 1;
    if (sel >= 0) SendMessage(g_marks, LB_SETCURSEL, sel, 0);
    SendMessage(g_marks, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(g_marks, NULL, TRUE);
    EnableWindow(g_bremove, sel >= 0);
}

/* No INI cada marcador é "livro capítulo versículo", para continuar valendo se os dados mudarem. */
static void save_marks(void)
{
    char key[16], s[48];
    int i, b, c, v;
    WritePrivateProfileString("marcadores", NULL, NULL, g_ini);
    for (i = 0; i < g_nmarks; i++) {
        locate(g_mark[i], &b, &c, &v);
        sprintf(key, "%d", i + 1);
        sprintf(s, "%d %d %d", b + 1, c, v);
        WritePrivateProfileString("marcadores", key, s, g_ini);
    }
}

static void add_mark(long gi)
{
    int i;
    if (g_nmarks >= MAX_MARKS || find_mark(gi) >= 0) return;
    for (i = g_nmarks++; i > 0 && g_mark[i - 1] > gi; i--) g_mark[i] = g_mark[i - 1];
    g_mark[i] = gi;
}

static void remove_mark(int i)
{
    if (i < 0 || i >= g_nmarks) return;
    g_nmarks--;
    memmove(g_mark + i, g_mark + i + 1, (g_nmarks - i) * sizeof(g_mark[0]));
}

static void load_marks(void)
{
    char key[16], s[48], *p;
    int i, b, c, v;
    for (i = 1; i <= MAX_MARKS; i++) {
        sprintf(key, "%d", i);
        GetPrivateProfileString("marcadores", key, "", s, sizeof(s), g_ini);
        if (!s[0]) return;
        b = atoi(s) - 1;
        p = strchr(s, ' ');
        c = p ? atoi(p + 1) : 0;
        p = p ? strchr(p + 1, ' ') : NULL;
        v = p ? atoi(p + 1) : 0;
        if (b < 0 || b >= g_nbooks || c < 1 || c > g_book[b].chaps || v < 1 || v > chap_verses(b, c)) continue;
        add_mark(verse_gi(b, c, v));
    }
}

static void toggle_mark(void)
{
    char s[120], ref[80];
    long gi;
    int i;
    if (g_sel < 1) return;
    gi = verse_gi(g_bk, g_ch, g_sel);
    ref_str(gi, ref);
    i = find_mark(gi);
    if (i >= 0) {
        remove_mark(i);
        sprintf(s, "%s: marcador removido.", ref);
    } else if (g_nmarks >= MAX_MARKS) sprintf(s, "Já há %d marcadores. Remova algum primeiro.", MAX_MARKS);
    else {
        add_mark(gi);
        sprintf(s, "%s: marcado. Veja na aba Marcadores.", ref);
    }
    save_marks();
    fill_marks(find_mark(gi));
    InvalidateRect(g_pane, NULL, FALSE);
    update_state();
    set_status(s);
}

/* ------------------------------------------------------------ janela Sobre */

static int g_modal_done;

static HWND label(HWND parent, const char *text, int x, int y, int w, int h, HFONT font)
{
    HWND c = CreateWindow("STATIC", text, WS_CHILD | WS_VISIBLE | SS_NOPREFIX, x, y, w, h, parent, (HMENU)-1, g_inst, NULL);
    SendMessage(c, WM_SETFONT, (WPARAM)font, FALSE);
    return c;
}

static HWND control(HWND parent, const char *cls, const char *text, DWORD style, int x, int y, int w, int h, int id)
{
    HWND c = CreateWindowEx(strcmp(cls, "EDIT") ? 0 : WS_EX_CLIENTEDGE, cls, text, WS_CHILD | WS_VISIBLE | WS_TABSTOP | style,
                            x, y, w, h, parent, (HMENU)id, g_inst, NULL);
    SendMessage(c, WM_SETFONT, (WPARAM)g_font, FALSE);
    return c;
}

static LRESULT CALLBACK DialogProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == WM_CLOSE || (msg == WM_COMMAND && (LOWORD(wp) == IDOK || LOWORD(wp) == IDCANCEL))) {
        g_modal_done = 1;
        return 0;
    }
    if (msg == DM_GETDEFID) return MAKELONG(IDOK, DC_HASDEFID);
    return DefWindowProc(hwnd, msg, wp, lp);
}

static void center(HWND hwnd, int w, int h)
{
    RECT m, wa;
    int x, y;
    if (!SystemParametersInfo(SPI_GETWORKAREA, 0, &wa, 0)) SetRect(&wa, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN));
    if (g_hwnd && IsWindowVisible(g_hwnd) && !IsIconic(g_hwnd)) GetWindowRect(g_hwnd, &m);
    else m = wa;
    x = m.left + (m.right - m.left - w) / 2;
    y = m.top + (m.bottom - m.top - h) / 2;
    if (x + w > wa.right) x = wa.right - w;
    if (y + h > wa.bottom) y = wa.bottom - h;
    if (x < wa.left) x = wa.left;
    if (y < wa.top) y = wa.top;
    SetWindowPos(hwnd, NULL, x, y, w, h, SWP_NOZORDER | SWP_NOACTIVATE);
}

static HWND dialog(const char *title, int w, int h)
{
    RECT r;
    HWND hwnd;
    SetRect(&r, 0, 0, w, h);
    AdjustWindowRectEx(&r, WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_DLGFRAME, FALSE, WS_EX_DLGMODALFRAME);
    hwnd = CreateWindowEx(WS_EX_DLGMODALFRAME, "Biblia98Dialogo", title, WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_DLGFRAME,
                          0, 0, 10, 10, g_hwnd, NULL, g_inst, NULL);
    if (hwnd) center(hwnd, r.right - r.left, r.bottom - r.top);
    return hwnd;
}

/* Roda a janela até fechar; devolve 1 se foi com OK. */
static int run_dialog(HWND hwnd, HWND focus)
{
    MSG msg;
    g_modal_done = 0;
    if (g_hwnd) EnableWindow(g_hwnd, FALSE);
    ShowWindow(hwnd, SW_SHOW);
    SetFocus(focus);
    while (!g_modal_done && GetMessage(&msg, NULL, 0, 0) > 0) {
        if (IsDialogMessage(hwnd, &msg)) continue;
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    if (!g_modal_done) PostQuitMessage(0);            /* o Windows está fechando */
    if (g_hwnd) EnableWindow(g_hwnd, TRUE);
    DestroyWindow(hwnd);
    if (g_hwnd) SetFocus(g_pane);
    return g_modal_done == 2;
}

static void about(void)
{
    HWND d = dialog("Sobre a Bíblia 98", 340, 204), c;
    char s[100];
    if (!d) return;
    c = CreateWindow("STATIC", NULL, WS_CHILD | WS_VISIBLE | SS_ICON, 14, 14, 32, 32, d, (HMENU)-1, g_inst, NULL);
    SendMessage(c, STM_SETICON, (WPARAM)g_icon, 0);
    label(d, "Bíblia 98 versão " APP_VERSION, 60, 14, 268, 14, g_bold);
    label(d, "Para " APP_SYSTEM ".", 60, 30, 268, 14, g_font);
    label(d, "Almeida Corrigida Fiel (ACF)", 60, 54, 268, 14, g_font);
    sprintf(s, "%d livros, %d capítulos, %ld versículos", g_nbooks, g_nchaps, g_nverses);
    label(d, s, 60, 70, 268, 14, g_font);
    label(d, "Usa os mesmos arquivos de texto do BibliaDOS.", 60, 86, 268, 14, g_font);
    label(d, APP_COMPILER, 60, 110, 268, 14, g_font);
    label(d, "© Eliel 2026", 60, 134, 268, 14, g_bold);
    CreateWindow("STATIC", NULL, WS_CHILD | WS_VISIBLE | SS_ETCHEDHORZ, 12, 161, 316, 2, d, (HMENU)-1, g_inst, NULL);
    run_dialog(d, control(d, "BUTTON", "OK", BS_DEFPUSHBUTTON, 253, 171, 75, 23, IDOK));
}

/* ------------------------------------------------------------ janela de leitura */

static void pane_menu(int x, int y)
{
    HMENU m = CreatePopupMenu();
    int none = g_sel > 0 ? 0 : MF_GRAYED;
    AppendMenu(m, MF_STRING | none, CM_COPY, "&Copiar\tCtrl+C");
    AppendMenu(m, MF_STRING, CM_COPYCH, "Copiar ca&pítulo inteiro");
    AppendMenu(m, MF_SEPARATOR, 0, NULL);
    AppendMenu(m, MF_STRING | none, CM_MARK, g_sel > 0 && find_mark(verse_gi(g_bk, g_ch, g_sel)) >= 0 ? "Tirar o &marcador\tCtrl+D" : "&Marcar\tCtrl+D");
    TrackPopupMenu(m, TPM_LEFTALIGN | TPM_RIGHTBUTTON, x, y, 0, g_hwnd, NULL);
    DestroyMenu(m);
}

static void move_verse(int d)
{
    int extend = GetKeyState(VK_SHIFT) < 0, v = g_end;
    if (v < 1) {                                     /* nada selecionado: começa pelo que está na tela */
        v = item_at(12) + 1;
        if (v < 1) v = 1;
    } else v += d;
    if (v < 1 || v > g_nitems) {
        pane_scroll_by(d * 30);
        return;
    }
    show_item(v - 1, 0);
    select_verses(extend && g_sel > 0 ? g_sel : v, v);
}

static LRESULT CALLBACK PaneProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    int i, w, h, lo, hi;
    POINT pt;
    pane_size(&w, &h);
    switch (msg) {
    case WM_PAINT:
        paint_pane(hwnd);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_SIZE:
        if (g_nitems) {
            i = item_at(12);
            layout_pane();
            if (i > 0) g_scroll = g_items[i].y - 10;
            pane_scrollbar();
        }
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;
    case WM_VSCROLL:
        switch (LOWORD(wp)) {
        case SB_LINEUP: pane_scroll_by(-30); break;
        case SB_LINEDOWN: pane_scroll_by(30); break;
        case SB_PAGEUP: pane_scroll_by(-(h - 30)); break;
        case SB_PAGEDOWN: pane_scroll_by(h - 30); break;
        case SB_THUMBTRACK: case SB_THUMBPOSITION:
            g_scroll = HIWORD(wp);
            pane_scroll_by(0);
            break;
        }
        return 0;
    case WM_MOUSEWHEEL:
        pane_scroll_by(-(short)HIWORD(wp) * 60 / 120);
        return 0;
    case WM_LBUTTONDOWN:
        SetFocus(hwnd);
        i = item_at((short)HIWORD(lp)) + 1;
        if (i > 0) select_verses((wp & MK_SHIFT) && g_sel > 0 ? g_sel : i, i);
        return 0;
    case WM_RBUTTONDOWN:
        SetFocus(hwnd);
        i = item_at((short)HIWORD(lp)) + 1;
        lo = g_sel < g_end ? g_sel : g_end;
        hi = g_sel < g_end ? g_end : g_sel;
        if (i > 0 && (i < lo || i > hi)) select_verses(i, i);
        return 0;
    case WM_RBUTTONUP:
        pt.x = (short)LOWORD(lp);
        pt.y = (short)HIWORD(lp);
        ClientToScreen(hwnd, &pt);
        pane_menu(pt.x, pt.y);
        return 0;
    case WM_LBUTTONDBLCLK:
        if (item_at((short)HIWORD(lp)) >= 0) copy_verses(0);
        return 0;
    case WM_GETDLGCODE:
        return DLGC_WANTARROWS | DLGC_WANTCHARS;
    case WM_KEYDOWN:
        switch (wp) {
        case VK_UP: move_verse(-1); break;
        case VK_DOWN: move_verse(1); break;
        case VK_PRIOR: pane_scroll_by(-(h - 30)); break;
        case VK_NEXT: case VK_SPACE: pane_scroll_by(h - 30); break;
        case VK_HOME: g_scroll = 0; pane_scroll_by(0); break;
        case VK_END: g_scroll = g_total_h; pane_scroll_by(0); break;
        case VK_LEFT: move_chapter(-1); break;
        case VK_RIGHT: move_chapter(1); break;
        case VK_BACK: move_history(-1); break;
        }
        return 0;
    }
    return DefWindowProc(hwnd, msg, wp, lp);
}

/* ------------------------------------------------------------ janela principal */

/* Linha de resultado ou marcador: referência em cima e o texto embaixo, começando perto da palavra achada. */
static void draw_verse_item(HDC dc, RECT *r, long gi, int sel, int found)
{
    char ref[80], hit[MAX_TEXT + 1], s[140];
    const char *t;
    int len, p = -1, n;
    ref_str(gi, ref);
    t = vtext(gi, &len);
    if (found) p = mark_found(t, len, hit);
    p = p < 14 ? 0 : p - 10;
    while (p > 0 && t[p - 1] != ' ') p--;
    n = len - p < 120 ? len - p : 120;
    strcpy(s, p ? "..." : "");
    lstrcpyn(s + strlen(s), t + p, n + 1);
    SetTextColor(dc, GetSysColor(sel ? COLOR_HIGHLIGHTTEXT : COLOR_WINDOWTEXT));
    r->left += 4;
    r->right -= 2;
    r->top += 1;
    SelectObject(dc, g_bold);
    DrawText(dc, ref, -1, r, DT_SINGLELINE | DT_NOPREFIX);
    r->top += 14;
    SelectObject(dc, g_font);
    DrawText(dc, s, -1, r, DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
}

static void draw_list_item(DRAWITEMSTRUCT *d)
{
    char s[64];
    RECT r = d->rcItem;
    HFONT old;
    int sel = (d->itemState & ODS_SELECTED) != 0, data = (int)d->itemData;
    if (d->itemID == (UINT)-1) return;
    if (d->CtlID == ID_BOOKS && data < 0) {
        FillRect(d->hDC, &r, GetSysColorBrush(COLOR_BTNFACE));
        old = (HFONT)SelectObject(d->hDC, g_bold);
        SetBkMode(d->hDC, TRANSPARENT);
        SetTextColor(d->hDC, GetSysColor(COLOR_BTNTEXT));
        r.left += 4;
        DrawText(d->hDC, data == -1 ? "Antigo Testamento" : "Novo Testamento", -1, &r, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        SelectObject(d->hDC, old);
        return;
    }
    FillRect(d->hDC, &r, GetSysColorBrush(sel ? COLOR_HIGHLIGHT : COLOR_WINDOW));
    SetBkMode(d->hDC, TRANSPARENT);
    SetTextColor(d->hDC, GetSysColor(sel ? COLOR_HIGHLIGHTTEXT : COLOR_WINDOWTEXT));
    old = (HFONT)SelectObject(d->hDC, g_font);
    if (d->CtlID == ID_BOOKS) {
        r.left += 12;
        DrawText(d->hDC, g_book[data].name, -1, &r, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
    } else if (d->CtlID == ID_CHAPS) {
        sprintf(s, "%d", data);
        DrawText(d->hDC, s, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    } else if (d->CtlID == ID_RES) {
        if (data < g_nres) draw_verse_item(d->hDC, &r, g_res[data], sel, 1);
    } else if (data < g_nmarks) draw_verse_item(d->hDC, &r, g_mark[data], sel, 0);
    SelectObject(d->hDC, old);
    if (d->itemState & ODS_FOCUS) {
        SetTextColor(d->hDC, RGB(0, 0, 0));
        SetBkColor(d->hDC, RGB(255, 255, 255));
        DrawFocusRect(d->hDC, &d->rcItem);
    }
}

static void paint_main(HWND hwnd)
{
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(hwnd, &ps);
    HFONT old;
    RECT rc, r = g_head;
    char s[100];
    GetClientRect(hwnd, &rc);
    FillRect(dc, &rc, GetSysColorBrush(COLOR_BTNFACE));
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, GetSysColor(COLOR_BTNTEXT));
    old = (HFONT)SelectObject(dc, g_big);
    r.left += 4;
    sprintf(s, "%s %d", g_book[g_bk].name, g_ch);
    DrawText(dc, s, -1, &r, DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
    SelectObject(dc, g_font);
    r.top += 23;
    sprintf(s, "Capítulo %d de %d, %d versículos", g_ch, g_book[g_bk].chaps, chap_verses(g_bk, g_ch));
    DrawText(dc, s, -1, &r, DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
    SelectObject(dc, old);
    EndPaint(hwnd, &ps);
}

static void place(HWND h, int x, int y, int cx, int cy)
{
    SetWindowPos(h, NULL, x, y, cx < 0 ? 0 : cx, cy < 0 ? 0 : cy, SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOCOPYBITS);
}

static int bar_height(HWND h, int on)
{
    RECT r;
    if (!on) return 0;
    GetWindowRect(h, &r);
    return r.bottom - r.top;
}

static void layout_main(void)
{
    RECT rc, t;
    int top, bottom, parts[2], x;
    if (!g_stat) return;
    SendMessage(g_bar, TB_AUTOSIZE, 0, 0);
    SendMessage(g_stat, WM_SIZE, 0, 0);
    GetClientRect(g_hwnd, &rc);
    parts[1] = rc.right;
    parts[0] = rc.right - 180;
    SendMessage(g_stat, SB_SETPARTS, 2, (LPARAM)parts);
    top = bar_height(g_bar, g_showbar) + GAP;
    bottom = rc.bottom - bar_height(g_stat, g_showstat) - GAP;
    if (g_left > rc.right - 240) g_left = rc.right - 240;
    if (g_left < 190) g_left = 190;
    place(g_tabs, GAP, top, g_left - GAP, bottom - top);
    SetRect(&t, GAP, top, g_left, bottom);
    SendMessage(g_tabs, TCM_ADJUSTRECT, FALSE, (LPARAM)&t);
    InflateRect(&t, -4, -4);
    place(g_egoto, t.left, t.top, t.right - t.left - 40, EDIT_H);
    place(g_bgoto, t.right - 36, t.top, 36, EDIT_H);
    x = t.top + EDIT_H + GAP;
    place(g_books, t.left, x, t.right - t.left - CHAPS_W - 4, t.bottom - x);
    place(g_chaps, t.right - CHAPS_W, x, CHAPS_W, t.bottom - x);
    place(g_efind, t.left, t.top, t.right - t.left - 58, EDIT_H);
    place(g_bfind, t.right - 54, t.top, 54, EDIT_H);
    place(g_scope, t.left, x, t.right - t.left, 120);
    place(g_list, t.left, x + EDIT_H + GAP, t.right - t.left, t.bottom - x - EDIT_H - GAP);
    place(g_marks, t.left, t.top, t.right - t.left, t.bottom - t.top - 23 - GAP);
    place(g_bremove, t.right - 75, t.bottom - 23, 75, 23);
    x = g_left + GAP;
    SetRect(&g_head, x, top, rc.right - GAP, top + HEAD_H);
    place(g_pane, x, top + HEAD_H, rc.right - GAP - x, bottom - top - HEAD_H);
}

static const struct { int cmd; const char *text, *tip; } TOOL[9] = {
    { CM_BACK, "Voltar", "Voltar ao lugar anterior (Backspace)" },
    { CM_FORWARD, "Avançar", "Desfazer o Voltar" },
    { CM_PREVCH, "Anterior", "Capítulo anterior (Alt+Esquerda)" },
    { CM_NEXTCH, "Próximo", "Próximo capítulo (Alt+Direita)" },
    { CM_MARK, "Marcar", "Marcar o versículo selecionado (Ctrl+D)" },
    { CM_COPY, "Copiar", "Copiar os versículos selecionados (Ctrl+C)" },
    { CM_BIGGER, "Maior", "Aumentar a letra (Ctrl e +)" },
    { CM_SMALLER, "Menor", "Diminuir a letra (Ctrl e -)" },
    { CM_ABOUT, "Sobre", "Sobre a Bíblia 98 (F1)" }
};

static void create_toolbar(void)
{
    TBBUTTON b;
    TBADDBITMAP image;
    char text[24];
    int i;
    g_bar = CreateWindowEx(0, TOOLBARCLASSNAME, NULL, WS_CHILD | (g_showbar ? WS_VISIBLE : 0) | TBSTYLE_TOOLTIPS | TBSTYLE_FLAT,
                           0, 0, 0, 0, g_hwnd, (HMENU)ID_BAR, g_inst, NULL);
    SendMessage(g_bar, TB_BUTTONSTRUCTSIZE, sizeof(TBBUTTON), 0);
    SendMessage(g_bar, WM_SETFONT, (WPARAM)g_font, FALSE);
    SendMessage(g_bar, TB_SETBITMAPSIZE, 0, MAKELONG(20, 20));
    image.hInst = NULL;
    image.nID = (UINT)LoadImage(g_inst, MAKEINTRESOURCE(IDB_TOOLS), IMAGE_BITMAP, 0, 0, LR_LOADMAP3DCOLORS);
    SendMessage(g_bar, TB_ADDBITMAP, 9, (LPARAM)&image);
    for (i = 0; i < 9; i++) {
        memset(&b, 0, sizeof(b));
        if (i == 2 || i == 4 || i == 6 || i == 8) {
            b.fsStyle = TBSTYLE_SEP;
            SendMessage(g_bar, TB_ADDBUTTONS, 1, (LPARAM)&b);
        }
        memset(text, 0, sizeof(text));               /* TB_ADDSTRING quer dois zeros no fim */
        strcpy(text, TOOL[i].text);
        b.iBitmap = i;
        b.idCommand = TOOL[i].cmd;
        b.fsState = TBSTATE_ENABLED;
        b.fsStyle = (BYTE)(TOOL[i].cmd == CM_MARK ? TBSTYLE_CHECK : TBSTYLE_BUTTON);
        b.iString = SendMessage(g_bar, TB_ADDSTRING, 0, (LPARAM)text);
        SendMessage(g_bar, TB_ADDBUTTONS, 1, (LPARAM)&b);
    }
    SendMessage(g_bar, TB_AUTOSIZE, 0, 0);
}

static HMENU build_menu(void)
{
    static const struct { int id; const char *text; } item[] = {
        { -1, "&Arquivo" }, { CM_EXIT, "Sai&r\tAlt+F4" },
        { -1, "&Editar" }, { CM_COPY, "&Copiar versículos\tCtrl+C" }, { CM_COPYCH, "Copiar ca&pítulo inteiro" }, { 0, NULL },
        { CM_MARK, "&Marcar versículo\tCtrl+D" }, { CM_CLEAR, "&Limpar destaques\tEsc" },
        { -1, "E&xibir" }, { CM_TOOLBAR, "Barra de &ferramentas" }, { CM_STATUS, "Barra de &status" }, { 0, NULL },
        { CM_BIGGER, "Letra &maior\tCtrl e +" }, { CM_SMALLER, "Letra m&enor\tCtrl e -" },
        { -1, "&Ir" }, { CM_BACK, "&Voltar\tBackspace" }, { CM_FORWARD, "&Avançar" }, { 0, NULL },
        { CM_PREVCH, "Capítulo a&nterior\tAlt+Esquerda" }, { CM_NEXTCH, "&Próximo capítulo\tAlt+Direita" }, { 0, NULL },
        { CM_GOTO, "&Ir para...\tCtrl+G" }, { CM_MARKS, "&Marcadores\tCtrl+M" },
        { -1, "&Busca" }, { CM_FIND, "&Buscar...\tCtrl+F" }, { CM_NEXTRES, "&Próximo resultado\tF3" }, { CM_PREVRES, "Resultado &anterior\tShift+F3" },
        { -1, "Aj&uda" }, { CM_ABOUT, "&Sobre a Bíblia 98\tF1" }
    };
    HMENU bar = CreateMenu(), menu = NULL;
    int i;
    for (i = 0; i < (int)(sizeof(item) / sizeof(item[0])); i++) {
        if (item[i].id == -1) {
            menu = CreatePopupMenu();
            AppendMenu(bar, MF_POPUP, (UINT)menu, item[i].text);
        } else AppendMenu(menu, item[i].id ? MF_STRING : MF_SEPARATOR, item[i].id, item[i].text);
    }
    return bar;
}

static void save_state(void)
{
    WINDOWPLACEMENT wp;
    write_int("biblia", "livro", g_bk + 1);
    write_int("biblia", "capitulo", g_ch);
    write_int("biblia", "versiculo", g_sel);
    write_int("biblia", "letra", g_fsize);
    write_int("janela", "painel", g_left);
    write_int("janela", "aba", g_tab);
    write_int("janela", "ferramentas", g_showbar);
    write_int("janela", "status", g_showstat);
    wp.length = sizeof(wp);
    if (!GetWindowPlacement(g_hwnd, &wp)) return;
    write_int("janela", "x", wp.rcNormalPosition.left);
    write_int("janela", "y", wp.rcNormalPosition.top);
    write_int("janela", "largura", wp.rcNormalPosition.right - wp.rcNormalPosition.left);
    write_int("janela", "altura", wp.rcNormalPosition.bottom - wp.rcNormalPosition.top);
    write_int("janela", "maximizada", wp.showCmd == SW_SHOWMAXIMIZED || (wp.flags & WPF_RESTORETOMAXIMIZED) != 0);
}

static HWND child(const char *cls, const char *text, DWORD style, int id)
{
    int edge = !strcmp(cls, "EDIT") || !strcmp(cls, "LISTBOX") || !strcmp(cls, "Biblia98Texto");
    HWND h = CreateWindowEx(edge ? WS_EX_CLIENTEDGE : 0, cls, text, WS_CHILD | style, 0, 0, 10, 10, g_hwnd, (HMENU)id, g_inst, NULL);
    SendMessage(h, WM_SETFONT, (WPARAM)g_font, FALSE);
    return h;
}

static void create_children(void)
{
    static const char *const scope[4] = { "Bíblia toda", "Antigo Testamento", "Novo Testamento", "Livro aberto" };
    static const char *const tab[3] = { "Livros", "Busca", "Marcadores" };
    DWORD list = WS_VSCROLL | WS_TABSTOP | LBS_NOTIFY | LBS_OWNERDRAWFIXED | LBS_NOINTEGRALHEIGHT | LBS_DISABLENOSCROLL;
    TC_ITEM ti;
    int i;
    create_toolbar();
    g_egoto = child("EDIT", "", WS_TABSTOP | ES_AUTOHSCROLL, ID_EGOTO);
    g_bgoto = child("BUTTON", "Ir", WS_TABSTOP, ID_BGOTO);
    g_books = child("LISTBOX", "", list, ID_BOOKS);
    g_chaps = child("LISTBOX", "", list, ID_CHAPS);
    g_efind = child("EDIT", "", WS_TABSTOP | ES_AUTOHSCROLL, ID_EFIND);
    g_bfind = child("BUTTON", "Buscar", WS_TABSTOP, ID_BFIND);
    g_scope = child("COMBOBOX", "", WS_TABSTOP | CBS_DROPDOWNLIST, ID_SCOPE);
    g_list = child("LISTBOX", "", list, ID_RES);
    g_marks = child("LISTBOX", "", list, ID_MARKS);
    g_bremove = child("BUTTON", "Remover", WS_TABSTOP | WS_DISABLED, ID_BREMOVE);
    g_pane = child("Biblia98Texto", "", WS_VISIBLE | WS_VSCROLL | WS_TABSTOP, ID_PANE);
    g_tabs = child(WC_TABCONTROL, "", WS_VISIBLE | WS_TABSTOP | WS_CLIPSIBLINGS, ID_TABS);
    SetWindowPos(g_tabs, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    g_stat = child(STATUSCLASSNAME, "", g_showstat ? WS_VISIBLE : 0, ID_STATUS);
    memset(&ti, 0, sizeof(ti));
    ti.mask = TCIF_TEXT;
    for (i = 0; i < 3; i++) {
        ti.pszText = (char *)tab[i];
        SendMessage(g_tabs, TCM_INSERTITEM, i, (LPARAM)&ti);
    }
    for (i = 0; i < 4; i++) SendMessage(g_scope, CB_ADDSTRING, 0, (LPARAM)scope[i]);
    SendMessage(g_scope, CB_SETCURSEL, 0, 0);
    SendMessage(g_egoto, EM_LIMITTEXT, 40, 0);
    SendMessage(g_efind, EM_LIMITTEXT, 100, 0);
    for (i = 0; i < g_nbooks; i++) {
        if (i == 0) SendMessage(g_books, LB_ADDSTRING, 0, -1);
        if (i == g_ntstart) SendMessage(g_books, LB_ADDSTRING, 0, -2);
        SendMessage(g_books, LB_ADDSTRING, 0, i);
    }
    fill_marks(-1);
    show_tab(g_tab);
}

static int on_divider(int x, int y)
{
    return x >= g_left && x < g_left + GAP && y > g_head.top;
}

static void focus_edit(int tab, HWND edit)
{
    show_tab(tab);
    SetFocus(edit);
    SendMessage(edit, EM_SETSEL, 0, -1);
}

static void command(int id, int code)
{
    int i;
    HWND f = GetFocus();
    switch (id) {
    case ID_BOOKS:
        if (code != LBN_SELCHANGE) break;
        i = (int)SendMessage(g_books, LB_GETCURSEL, 0, 0);
        i = (int)SendMessage(g_books, LB_GETITEMDATA, i, 0);
        if (i < 0) i = i == -1 ? 0 : g_ntstart;      /* título do testamento: primeiro livro dele */
        if (i != g_bk) open_chapter(i, 1, 0, 0, 1);
        else SendMessage(g_books, LB_SETCURSEL, book_item(i), 0);
        break;
    case ID_CHAPS:
        if (code == LBN_SELCHANGE) open_chapter(g_bk, (int)SendMessage(g_chaps, LB_GETCURSEL, 0, 0) + 1, 0, 0, 1);
        break;
    case ID_RES:
        if (code != LBN_SELCHANGE && code != LBN_DBLCLK) break;
        i = (int)SendMessage(g_list, LB_GETCURSEL, 0, 0);
        if (i >= 0 && i < g_nres) open_verse(g_res[i]);
        if (code == LBN_DBLCLK) SetFocus(g_pane);
        break;
    case ID_MARKS:
        if (code != LBN_SELCHANGE && code != LBN_DBLCLK) break;
        i = (int)SendMessage(g_marks, LB_GETCURSEL, 0, 0);
        EnableWindow(g_bremove, i >= 0);
        if (i >= 0 && i < g_nmarks) open_verse(g_mark[i]);
        if (code == LBN_DBLCLK) SetFocus(g_pane);
        break;
    case ID_BREMOVE:
        i = (int)SendMessage(g_marks, LB_GETCURSEL, 0, 0);
        if (i < 0) break;
        remove_mark(i);
        save_marks();
        fill_marks(i);
        SetFocus(g_nmarks ? g_bremove : g_marks);
        InvalidateRect(g_pane, NULL, FALSE);
        update_state();
        set_status("Marcador removido.");
        break;
    case IDOK:                                       /* Enter */
        if (f == g_egoto) do_goto();
        else if (f == g_efind || f == g_scope) do_search();
        else if (f != g_pane && f != g_tabs) SetFocus(g_pane);
        break;
    case IDCANCEL:                                   /* Esc: volta ao texto; de novo, limpa os destaques */
        if (f != g_pane) {
            SetFocus(g_pane);
            break;
        }
        /* continua */
    case CM_CLEAR:
        g_nterms = 0;
        select_verses(0, 0);
        InvalidateRect(g_list, NULL, FALSE);
        break;
    case ID_BGOTO: do_goto(); break;
    case ID_BFIND: do_search(); break;
    case CM_PREVCH: move_chapter(-1); break;
    case CM_NEXTCH: move_chapter(1); break;
    case CM_BACK: move_history(-1); break;
    case CM_FORWARD: move_history(1); break;
    case CM_GOTO: focus_edit(0, g_egoto); break;
    case CM_FIND: focus_edit(1, g_efind); break;
    case CM_MARKS: show_tab(2); SetFocus(g_marks); break;
    case CM_NEXTRES: next_result(1); break;
    case CM_PREVRES: next_result(-1); break;
    case CM_MARK: toggle_mark(); break;
    case CM_COPY:
        if (f == g_egoto || f == g_efind) SendMessage(f, WM_COPY, 0, 0);
        else copy_verses(0);
        break;
    case CM_COPYCH: copy_verses(1); break;
    case CM_BIGGER: set_font_size(g_fsize + 2); break;
    case CM_SMALLER: set_font_size(g_fsize - 2); break;
    case CM_TOOLBAR:
    case CM_STATUS:
        if (id == CM_TOOLBAR) ShowWindow(g_bar, (g_showbar = !g_showbar) ? SW_SHOW : SW_HIDE);
        else ShowWindow(g_stat, (g_showstat = !g_showstat) ? SW_SHOW : SW_HIDE);
        layout_main();
        InvalidateRect(g_hwnd, NULL, TRUE);
        break;
    case CM_ABOUT: about(); break;
    case CM_EXIT: SendMessage(g_hwnd, WM_CLOSE, 0, 0); break;
    }
}

static LRESULT CALLBACK MainProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    POINT pt;
    int i;
    switch (msg) {
    case WM_CREATE:
        g_hwnd = hwnd;
        create_children();
        return 0;
    case WM_MEASUREITEM:
        ((MEASUREITEMSTRUCT *)lp)->itemHeight = wp == ID_RES || wp == ID_MARKS ? 31 : 17;
        return TRUE;
    case WM_DRAWITEM:
        draw_list_item((DRAWITEMSTRUCT *)lp);
        return TRUE;
    case WM_NOTIFY:
        if (((NMHDR *)lp)->code == TTN_NEEDTEXT) {
            for (i = 0; i < 9; i++)
                if (TOOL[i].cmd == (int)((NMHDR *)lp)->idFrom) ((TOOLTIPTEXT *)lp)->lpszText = (char *)TOOL[i].tip;
        } else if (((NMHDR *)lp)->code == TCN_SELCHANGE) show_tab((int)SendMessage(g_tabs, TCM_GETCURSEL, 0, 0));
        return 0;
    case WM_INITMENUPOPUP:
        CheckMenuItem(GetMenu(hwnd), CM_TOOLBAR, MF_BYCOMMAND | (g_showbar ? MF_CHECKED : MF_UNCHECKED));
        CheckMenuItem(GetMenu(hwnd), CM_STATUS, MF_BYCOMMAND | (g_showstat ? MF_CHECKED : MF_UNCHECKED));
        return 0;
    case WM_SIZE:
        if (wp == SIZE_MINIMIZED) return 0;
        layout_main();
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;
    case WM_GETMINMAXINFO:
        ((MINMAXINFO *)lp)->ptMinTrackSize.x = 480;
        ((MINMAXINFO *)lp)->ptMinTrackSize.y = 320;
        return 0;
    case WM_PAINT:
        paint_main(hwnd);
        return 0;
    case WM_ERASEBKGND:
        if (WindowFromDC((HDC)wp) != hwnd) {         /* a barra de ferramentas pede o fundo dela a esta janela */
            RECT r;
            GetClipBox((HDC)wp, &r);
            FillRect((HDC)wp, &r, GetSysColorBrush(COLOR_BTNFACE));
        }
        return 1;
    case WM_SYSCOLORCHANGE:
        SendMessage(g_bar, msg, wp, lp);
        SendMessage(g_stat, msg, wp, lp);
        SendMessage(g_tabs, msg, wp, lp);
        InvalidateRect(hwnd, NULL, TRUE);
        InvalidateRect(g_pane, NULL, FALSE);
        return 0;
    case WM_SETFOCUS:
        SetFocus(g_pane);
        return 0;
    case WM_MOUSEWHEEL:
        if (GetFocus() != g_pane) return SendMessage(g_pane, msg, wp, lp);
        return 0;
    case WM_SETCURSOR:
        if ((HWND)wp == hwnd && LOWORD(lp) == HTCLIENT) {
            GetCursorPos(&pt);
            ScreenToClient(hwnd, &pt);
            if (on_divider(pt.x, pt.y)) {
                SetCursor(LoadCursor(NULL, IDC_SIZEWE));
                return TRUE;
            }
        }
        break;
    case WM_LBUTTONDOWN:
        if (on_divider((short)LOWORD(lp), (short)HIWORD(lp))) {
            g_drag = 1;
            SetCapture(hwnd);
        }
        return 0;
    case WM_MOUSEMOVE:
        if (g_drag && (short)LOWORD(lp) - GAP / 2 != g_left) {
            g_left = (short)LOWORD(lp) - GAP / 2;
            layout_main();
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    case WM_LBUTTONUP:
        if (g_drag) ReleaseCapture();
        return 0;
    case WM_CAPTURECHANGED:
        g_drag = 0;
        return 0;
    case WM_COMMAND:
        command(LOWORD(wp), HIWORD(wp));
        return 0;
    case WM_ENDSESSION:
        if (wp) save_state();
        return 0;
    case WM_DESTROY:
        save_state();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hwnd, msg, wp, lp);
}

/* Janela no lugar da última vez; na primeira, centralizada. Sempre dentro da área útil da tela. */
static void window_rect(RECT *r)
{
    RECT wa;
    int aw, ah, w = GetPrivateProfileInt("janela", "largura", 640, g_ini), h = GetPrivateProfileInt("janela", "altura", 460, g_ini);
    if (!SystemParametersInfo(SPI_GETWORKAREA, 0, &wa, 0))
        SetRect(&wa, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN));
    aw = wa.right - wa.left;
    ah = wa.bottom - wa.top;
    if (w > aw) w = aw;
    if (h > ah) h = ah;
    r->left = GetPrivateProfileInt("janela", "x", (aw - w) / 2, g_ini);
    r->top = GetPrivateProfileInt("janela", "y", (ah - h) / 2, g_ini);
    if (r->left > aw - w) r->left = aw - w;
    if (r->top > ah - h) r->top = ah - h;
    if (r->left < 0) r->left = 0;
    if (r->top < 0) r->top = 0;
    r->right = w;
    r->bottom = h;
}

static void register_class(const char *name, WNDPROC proc, UINT style, HBRUSH brush)
{
    WNDCLASS wc;
    memset(&wc, 0, sizeof(wc));
    wc.style = style;
    wc.lpfnWndProc = proc;
    wc.hInstance = g_inst;
    wc.hIcon = g_icon;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = brush;
    wc.lpszClassName = name;
    RegisterClass(&wc);
}

int WINAPI WinMain(HINSTANCE inst, HINSTANCE prev, LPSTR cmd, int show)
{
    static const int KEY[][3] = {
        { FCONTROL, 'G', CM_GOTO }, { FCONTROL, 'F', CM_FIND }, { FCONTROL, 'C', CM_COPY }, { FCONTROL, 'D', CM_MARK },
        { FCONTROL, 'M', CM_MARKS }, { FCONTROL, VK_ADD, CM_BIGGER }, { FCONTROL, VK_OEM_PLUS, CM_BIGGER },
        { FCONTROL, VK_SUBTRACT, CM_SMALLER }, { FCONTROL, VK_OEM_MINUS, CM_SMALLER }, { FALT, VK_LEFT, CM_PREVCH },
        { FALT, VK_RIGHT, CM_NEXTCH }, { 0, VK_F3, CM_NEXTRES }, { FSHIFT, VK_F3, CM_PREVRES }, { 0, VK_F1, CM_ABOUT }
    };
    ACCEL acc[sizeof(KEY) / sizeof(KEY[0])];
    HACCEL table;
    MSG msg;
    HWND old;
    RECT r;
    const char *err;
    int i, n = (int)(sizeof(KEY) / sizeof(KEY[0])), v, max;
    (void)prev;
    (void)cmd;

    old = FindWindow("Biblia98Main", NULL);
    if (old) {
        if (IsIconic(old)) ShowWindow(old, SW_RESTORE);
        SetForegroundWindow(old);
        return 0;
    }
    g_inst = inst;
    InitCommonControls();
    err = load_data();
    if (err) {
        MessageBox(NULL, err, APP_TITLE, MB_ICONERROR);
        return 1;
    }
    g_bk = GetPrivateProfileInt("biblia", "livro", 43, g_ini) - 1;
    g_ch = GetPrivateProfileInt("biblia", "capitulo", 3, g_ini);
    v = GetPrivateProfileInt("biblia", "versiculo", 0, g_ini);
    g_fsize = GetPrivateProfileInt("biblia", "letra", 17, g_ini);
    g_left = GetPrivateProfileInt("janela", "painel", g_left, g_ini);
    g_tab = GetPrivateProfileInt("janela", "aba", 0, g_ini);
    g_showbar = GetPrivateProfileInt("janela", "ferramentas", 1, g_ini) != 0;
    g_showstat = GetPrivateProfileInt("janela", "status", 1, g_ini) != 0;
    max = GetPrivateProfileInt("janela", "maximizada", 0, g_ini);
    if (g_bk < 0 || g_bk >= g_nbooks) g_bk = 0;
    if (g_ch < 1 || g_ch > g_book[g_bk].chaps) g_ch = 1;
    if (g_fsize < 12 || g_fsize > 30) g_fsize = 17;
    if (g_tab < 0 || g_tab > 2) g_tab = 0;
    load_marks();

    g_font = mkfont("MS Sans Serif", -11, 0);
    g_bold = mkfont("MS Sans Serif", -11, 1);
    g_big = mkfont("Times New Roman", -21, 1);
    make_text_fonts();
    g_icon = LoadIcon(inst, MAKEINTRESOURCE(IDI_APP));
    g_icon_sm = (HICON)LoadImage(inst, MAKEINTRESOURCE(IDI_APP), IMAGE_ICON, 16, 16, 0);
    register_class("Biblia98Texto", PaneProc, CS_DBLCLKS, NULL);
    register_class("Biblia98Dialogo", DialogProc, 0, (HBRUSH)(COLOR_BTNFACE + 1));
    register_class("Biblia98Main", MainProc, 0, NULL);

    window_rect(&r);
    CreateWindow("Biblia98Main", APP_TITLE, WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, r.left, r.top, r.right, r.bottom, NULL, build_menu(), inst, NULL);
    if (!g_hwnd) return 1;
    if (g_icon_sm) SendMessage(g_hwnd, WM_SETICON, ICON_SMALL, (LPARAM)g_icon_sm);
    layout_main();                                   /* as listas precisam do tamanho certo para mostrar o livro aberto */
    open_chapter(g_bk, g_ch, v, v, 1);
    ShowWindow(g_hwnd, max && (show == SW_SHOWNORMAL || show == SW_SHOWDEFAULT) ? SW_SHOWMAXIMIZED : show);
    if (v > 0) show_item(v - 1, 1);
    UpdateWindow(g_hwnd);

    for (i = 0; i < n; i++) {
        acc[i].fVirt = (BYTE)(FVIRTKEY | KEY[i][0]);
        acc[i].key = (WORD)KEY[i][1];
        acc[i].cmd = (WORD)KEY[i][2];
    }
    table = CreateAcceleratorTable(acc, n);
    while (GetMessage(&msg, NULL, 0, 0) > 0) {
        if (TranslateAccelerator(g_hwnd, table, &msg)) continue;
        if ((msg.hwnd == g_hwnd || IsChild(g_hwnd, msg.hwnd)) && IsDialogMessage(g_hwnd, &msg)) continue;
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}
