/*
 * BIBLIA98 - Bíblia ACF para Windows 95/98/ME
 * C89, Win32 puro. Lê ACF.MET, ACF.IDX e ACF.DAT do BibliaDOS (texto em CP850)
 * e converte para Windows-1252 ao carregar.
 *
 * Este arquivo está em Windows-1252 (abre certo no Bloco de Notas do 98).
 * Compilar: BUILDOW.BAT (Open Watcom) ou BUILD.BAT (Dev-C++ / GCC).
 *
 * (c) Copyright Eliel9012 2026 - licença MIT
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "TABELAS.H"

#define APP_VERSION "1.0"
#define APP_TITLE   "Bíblia 98"
#define IDI_APP     1

#ifndef WM_MOUSEWHEEL
#define WM_MOUSEWHEEL 0x020A
#endif
#ifndef VK_OEM_PLUS
#define VK_OEM_PLUS  0xBB
#define VK_OEM_MINUS 0xBD
#endif

#define MAX_BOOKS  80
#define MAX_CHAPS  1300
#define MAX_RES    1000
#define MAX_ITEMS  1000

/* ids */
#define ID_BOOKS    101
#define ID_CHAPS    102
#define ID_PANE     103
#define ID_EGOTO    104
#define ID_BGOTO    105
#define ID_EFIND    106
#define ID_BFIND    107
#define ID_PREV     108
#define ID_NEXT     109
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

/* layout */
#define HEAD_H  50
#define LBL_H   24
#define BOOKS_W 170
#define CHAPS_W 58
#define PHEAD_H 46
#define STAT_H  22
#define GUTTER  44

/* cores */
#define C_HEAD    RGB(110, 32, 32)
#define C_HEAD2   RGB(240, 210, 140)
#define C_GOLD    RGB(232, 190, 90)
#define C_PAPER   RGB(252, 249, 240)
#define C_INK     RGB(34, 30, 28)
#define C_NUM     RGB(160, 70, 40)
#define C_SEL     RGB(246, 232, 190)
#define C_LBL     RGB(238, 232, 220)
#define C_MUTED   RGB(120, 110, 100)
#define C_LINE    RGB(225, 218, 205)

typedef struct {
    char name[48];
    char abbr[12];
    int  chaps;
    int  base;      /* índice do 1º capítulo em g_cvc/g_cstart */
} Book;

typedef struct {
    long gi;        /* índice global do versículo */
    int  y, h;
} Item;

static Book  g_book[MAX_BOOKS];
static int   g_nbooks, g_nchaps, g_ntstart;
static long  g_nverses;
static int   g_cvc[MAX_CHAPS];
static long  g_cstart[MAX_CHAPS];
static unsigned char *g_dat;
static unsigned long  g_datsz;
static unsigned long *g_off;

static HINSTANCE g_inst;
static HWND g_hwnd, g_books, g_chaps, g_pane, g_egoto, g_efind;
static HWND g_bgoto, g_bfind, g_bprev, g_bnext;
static HFONT g_font, g_bold, g_big, g_small, g_text, g_num;
static HICON g_icon, g_icon_sm;
static HACCEL g_acc;
static WNDPROC g_old_edit;
static char g_dir[MAX_PATH], g_ini[MAX_PATH];
static char g_status[256];

/* estado */
static int  g_bk = 42, g_ch = 3, g_sel = 0, g_fsize = 17;
static int  g_mode = 0;            /* 0 = capítulo, 1 = busca */
static Item g_items[MAX_ITEMS];
static int  g_nitems, g_total_h, g_scroll;
static long g_res[MAX_RES];
static int  g_nres;
static long g_res_total;
static char g_query[128];
static int  g_res_scroll;

/* ------------------------------------------------------------ dados */

static int read_file(const char *name, unsigned char **buf, unsigned long *size)
{
    char path[MAX_PATH];
    FILE *f;
    long n;
    sprintf(path, "%s%s", g_dir, name);
    f = fopen(path, "rb");
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n <= 0) { fclose(f); return 0; }
    *buf = (unsigned char *)malloc(n + 1);
    if (!*buf) { fclose(f); return 0; }
    if (fread(*buf, 1, n, f) != (size_t)n) { fclose(f); free(*buf); return 0; }
    fclose(f);
    *size = (unsigned long)n;
    return 1;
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
    g_off = (unsigned long *)idx;          /* x86: little-endian, já serve */
    if (!read_file("ACF.DAT", &g_dat, &g_datsz)) return "Não consegui ler o ACF.DAT.";
    for (vi = 0; vi < g_nverses; vi++) {
        unsigned long o = g_off[vi];
        if (o + 2 > g_datsz) return "ACF.DAT não confere com o ACF.IDX.";
        n = g_dat[o] | (g_dat[o + 1] << 8);
        if (o + 2 + n > g_datsz) return "ACF.DAT não confere com o ACF.IDX.";
        cp850_to_1252(g_dat + o + 2, n);
    }
    return NULL;
}

static const char *vtext(long gi, int *len)
{
    unsigned char *p = g_dat + g_off[gi];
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

static void set_status(const char *s)
{
    RECT rc;
    strncpy(g_status, s, sizeof(g_status) - 1);
    g_status[sizeof(g_status) - 1] = 0;
    GetClientRect(g_hwnd, &rc);
    rc.top = rc.bottom - STAT_H;
    InvalidateRect(g_hwnd, &rc, FALSE);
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

/* ------------------------------------------------------------ fontes */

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

/* ------------------------------------------------------------ painel de leitura */

static int pane_width(void)
{
    RECT rc;
    GetClientRect(g_pane, &rc);
    return rc.right;
}

static void pane_scrollbar(void)
{
    SCROLLINFO si;
    RECT rc;
    GetClientRect(g_pane, &rc);
    if (g_scroll > g_total_h - rc.bottom) g_scroll = g_total_h - rc.bottom;
    if (g_scroll < 0) g_scroll = 0;
    si.cbSize = sizeof(si);
    si.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
    si.nMin = 0;
    si.nMax = g_total_h > 0 ? g_total_h - 1 : 0;
    si.nPage = rc.bottom;
    si.nPos = g_scroll;
    SetScrollInfo(g_pane, SB_VERT, &si, TRUE);
}

static void layout_pane(void)
{
    HDC dc;
    HFONT old;
    RECT r;
    int i, y = 14, w, len;
    const char *t;

    w = pane_width();
    if (w < 120) w = 120;
    dc = GetDC(g_pane);
    old = (HFONT)SelectObject(dc, g_text);
    for (i = 0; i < g_nitems; i++) {
        t = vtext(g_items[i].gi, &len);
        if (g_mode == 0) SetRect(&r, 0, 0, w - GUTTER - 20, 0);
        else SetRect(&r, 0, 0, w - 40, 0);
        DrawText(dc, t, len, &r, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
        g_items[i].y = y;
        g_items[i].h = r.bottom + (g_mode == 0 ? 8 : 34);
        y += g_items[i].h;
    }
    SelectObject(dc, old);
    ReleaseDC(g_pane, dc);
    g_total_h = y + 20;
    pane_scrollbar();
}

static void scroll_to_item(int i)
{
    RECT rc;
    GetClientRect(g_pane, &rc);
    if (i < 0 || i >= g_nitems) { g_scroll = 0; return; }
    if (g_items[i].y < g_scroll + 8 || g_items[i].y + g_items[i].h > g_scroll + rc.bottom)
        g_scroll = g_items[i].y - rc.bottom / 4;
    pane_scrollbar();
}

static void paint_pane(HWND hwnd)
{
    PAINTSTRUCT ps;
    HDC dc, mem;
    HBITMAP bmp, oldb;
    HBRUSH br;
    HPEN pen, oldp;
    RECT rc, r;
    int i, y, len, b, c, v;
    char num[16], ref[80];
    const char *t;

    dc = BeginPaint(hwnd, &ps);
    GetClientRect(hwnd, &rc);
    mem = CreateCompatibleDC(dc);
    bmp = CreateCompatibleBitmap(dc, rc.right, rc.bottom);
    oldb = (HBITMAP)SelectObject(mem, bmp);
    br = CreateSolidBrush(C_PAPER);
    FillRect(mem, &rc, br);
    DeleteObject(br);
    SetBkMode(mem, TRANSPARENT);

    if (g_mode == 1 && g_nitems == 0) {
        SelectObject(mem, g_font);
        SetTextColor(mem, C_MUTED);
        r = rc; r.top = 40;
        DrawText(mem, "Nenhum versículo encontrado.", -1, &r, DT_CENTER | DT_NOPREFIX);
    }
    for (i = 0; i < g_nitems; i++) {
        y = g_items[i].y - g_scroll;
        if (y + g_items[i].h < 0) continue;
        if (y > rc.bottom) break;
        t = vtext(g_items[i].gi, &len);
        locate(g_items[i].gi, &b, &c, &v);
        if (g_mode == 0) {
            if (v == g_sel) {
                br = CreateSolidBrush(C_SEL);
                SetRect(&r, 8, y - 3, rc.right - 8, y + g_items[i].h - 3);
                FillRect(mem, &r, br);
                DeleteObject(br);
            }
            sprintf(num, "%d", v);
            SelectObject(mem, g_num);
            SetTextColor(mem, C_NUM);
            SetRect(&r, 4, y + 2, GUTTER - 8, y + 30);
            DrawText(mem, num, -1, &r, DT_RIGHT | DT_SINGLELINE | DT_NOPREFIX);
            SelectObject(mem, g_text);
            SetTextColor(mem, C_INK);
            SetRect(&r, GUTTER, y, rc.right - 20, y + g_items[i].h);
            DrawText(mem, t, len, &r, DT_WORDBREAK | DT_NOPREFIX);
        } else {
            sprintf(ref, "%s %d:%d", g_book[b].name, c, v);
            SelectObject(mem, g_bold);
            SetTextColor(mem, C_NUM);
            TextOut(mem, 20, y, ref, (int)strlen(ref));
            SelectObject(mem, g_text);
            SetTextColor(mem, C_INK);
            SetRect(&r, 20, y + 18, rc.right - 20, y + g_items[i].h);
            DrawText(mem, t, len, &r, DT_WORDBREAK | DT_NOPREFIX);
            pen = CreatePen(PS_SOLID, 1, C_LINE);
            oldp = (HPEN)SelectObject(mem, pen);
            MoveToEx(mem, 20, y + g_items[i].h - 8, NULL);
            LineTo(mem, rc.right - 20, y + g_items[i].h - 8);
            SelectObject(mem, oldp);
            DeleteObject(pen);
        }
    }
    BitBlt(dc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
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

static void refresh_header(void)
{
    RECT rc;
    GetClientRect(g_hwnd, &rc);
    SetRect(&rc, BOOKS_W + CHAPS_W, HEAD_H, rc.right, HEAD_H + PHEAD_H);
    InvalidateRect(g_hwnd, &rc, FALSE);
    ShowWindow(g_bnext, g_mode == 0 ? SW_SHOW : SW_HIDE);
    SetWindowText(g_bprev, g_mode == 0 ? "« Anterior" : "« Voltar");
    InvalidateRect(g_bprev, NULL, FALSE);
}

static int book_item(int bk)
{
    return bk < g_ntstart ? bk + 1 : bk + 2;
}

static void fill_chaps(void)
{
    int i;
    char s[8];
    SendMessage(g_chaps, WM_SETREDRAW, FALSE, 0);
    SendMessage(g_chaps, LB_RESETCONTENT, 0, 0);
    for (i = 1; i <= g_book[g_bk].chaps; i++) {
        sprintf(s, "%d", i);
        SendMessage(g_chaps, LB_ADDSTRING, 0, (LPARAM)s);
    }
    SendMessage(g_chaps, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(g_chaps, NULL, TRUE);
}

static void open_chapter(int bk, int ch, int sel)
{
    int i, n, newbook = (bk != g_bk);
    char s[128];
    if (bk < 0 || bk >= g_nbooks) return;
    if (ch < 1) ch = 1;
    if (ch > g_book[bk].chaps) ch = g_book[bk].chaps;
    g_bk = bk; g_ch = ch;
    n = chap_verses(bk, ch);
    if (sel > n) sel = n;
    g_sel = sel;
    g_mode = 0;
    g_nitems = n < MAX_ITEMS ? n : MAX_ITEMS;
    for (i = 0; i < g_nitems; i++) g_items[i].gi = verse_gi(bk, ch, i + 1);
    layout_pane();
    g_scroll = 0;
    if (sel > 0) scroll_to_item(sel - 1);
    pane_scrollbar();
    InvalidateRect(g_pane, NULL, FALSE);
    SendMessage(g_books, LB_SETCURSEL, book_item(bk), 0);
    if (newbook || SendMessage(g_chaps, LB_GETCOUNT, 0, 0) != g_book[bk].chaps) fill_chaps();
    SendMessage(g_chaps, LB_SETCURSEL, ch - 1, 0);
    refresh_header();
    if (sel > 0) {
        sprintf(s, "%s %d:%d - duplo clique copia o versículo", g_book[bk].name, ch, sel);
        set_status(s);
    } else if (g_nres > 0) {
        set_status("Setas: rolar | Esquerda/Direita: capítulo | Esc: volta para a busca");
    } else {
        set_status("Setas: rolar | Esquerda/Direita: capítulo | Ctrl+F: buscar | Ctrl+G: ir para");
    }
}

static void move_chapter(int d)
{
    int bk = g_bk, ch = g_ch + d;
    if (ch < 1) {
        if (bk == 0) return;
        bk--; ch = g_book[bk].chaps;
    } else if (ch > g_book[bk].chaps) {
        if (bk == g_nbooks - 1) return;
        bk++; ch = 1;
    }
    open_chapter(bk, ch, 0);
}

static void show_search(void)
{
    int i;
    char s[160];
    g_mode = 1;
    g_nitems = g_nres;
    for (i = 0; i < g_nres; i++) g_items[i].gi = g_res[i];
    layout_pane();
    g_scroll = g_res_scroll;
    pane_scrollbar();
    InvalidateRect(g_pane, NULL, FALSE);
    refresh_header();
    sprintf(s, "Clique num versículo para abrir o capítulo | Esc: volta para %s %d | Dica: amor* acha amores, amorosa...",
            g_book[g_bk].name, g_ch);
    set_status(s);
}

static int is_word(unsigned char c)
{
    return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c >= 0xC0;
}

/* palavra inteira; com * no fim do termo, só o começo da palavra ("amor*" acha amores) */
static int word_match(const char *t, const char *q)
{
    char qq[128];
    int n = strlen(q), pre = 0;
    const char *p = t;
    if (n > 0 && q[n - 1] == '*') { pre = 1; n--; }
    if (n <= 0) return 0;
    memcpy(qq, q, n); qq[n] = 0;
    while ((p = strstr(p, qq)) != NULL) {
        if ((p == t || !is_word((unsigned char)p[-1])) && (pre || !is_word((unsigned char)p[n])))
            return 1;
        p++;
    }
    return 0;
}

static void do_search(void)
{
    char q[128], tmp[1100];
    long gi;
    int len, qn;
    const char *t;
    HCURSOR oc;

    GetWindowText(g_efind, g_query, sizeof(g_query));
    qn = strlen(g_query);
    while (qn > 0 && g_query[qn - 1] == ' ') g_query[--qn] = 0;
    if (qn < 2) { set_status("Digite pelo menos 2 letras. Use * no fim para achar o começo da palavra: amor*"); return; }
    fold_str(g_query, qn, q);
    oc = SetCursor(LoadCursor(NULL, IDC_WAIT));
    g_nres = 0; g_res_total = 0; g_res_scroll = 0;
    for (gi = 0; gi < g_nverses; gi++) {
        t = vtext(gi, &len);
        if (len > 1000) len = 1000;
        fold_str(t, len, tmp);
        if (word_match(tmp, q)) {
            if (g_nres < MAX_RES) g_res[g_nres++] = gi;
            g_res_total++;
        }
    }
    SetCursor(oc);
    show_search();
    SetFocus(g_pane);
}

static int parse_ref(const char *in, int *bk, int *ch, int *v)
{
    char s[80], name[80], fname[80], lname[80], cand[80];
    int n, i, j, k, best = -1, pass;

    strncpy(s, in, sizeof(s) - 1); s[sizeof(s) - 1] = 0;
    n = strlen(s);
    while (n > 0 && s[n - 1] == ' ') s[--n] = 0;
    i = n;
    while (i > 0 && ((s[i - 1] >= '0' && s[i - 1] <= '9') || s[i - 1] == ':' || s[i - 1] == '.' ||
                     s[i - 1] == ',' || s[i - 1] == ' '))
        i--;
    /* "1 co" e "1co": o dígito do começo é do nome do livro */
    if (i == 0) return 0;
    *ch = 1; *v = 0;
    if (i < n) {
        const char *p = s + i;
        while (*p == ' ') p++;
        *ch = atoi(p);
        while (*p >= '0' && *p <= '9') p++;
        while (*p == ':' || *p == '.' || *p == ',' || *p == ' ') p++;
        if (*p) *v = atoi(p);
        if (*ch < 1) *ch = 1;
    }
    for (j = 0, k = 0; j < i; j++) if (s[j] != ' ') name[k++] = s[j];
    name[k] = 0;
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
            fold_str(cand, strlen(cand), cand);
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
    int bk, ch, v;
    GetWindowText(g_egoto, s, sizeof(s));
    if (!parse_ref(s, &bk, &ch, &v)) {
        sprintf(msg, "Não entendi \"%s\". Exemplos: jo 3:16, sl 23, 1co 13, romanos 8:28", s);
        set_status(msg);
        return;
    }
    open_chapter(bk, ch, v);
    SetFocus(g_pane);
}

static void copy_verse(void)
{
    char buf[1300], ref[80];
    int len;
    const char *t;
    long gi;
    if (g_mode != 0 || g_sel < 1) { set_status("Clique num versículo primeiro."); return; }
    gi = verse_gi(g_bk, g_ch, g_sel);
    t = vtext(gi, &len);
    if (len > 1100) len = 1100;
    ref_str(gi, ref);
    memcpy(buf, t, len);
    sprintf(buf + len, "\r\n(%s ACF)", ref);
    copy_text(buf);
    sprintf(buf, "%s copiado.", ref);
    set_status(buf);
}

static void copy_chapter(void)
{
    int n = chap_verses(g_bk, g_ch), i, len, pos;
    char *buf;
    const char *t;
    buf = (char *)malloc(n * 520 + 200);
    if (!buf) return;
    pos = sprintf(buf, "%s %d (ACF)\r\n\r\n", g_book[g_bk].name, g_ch);
    for (i = 1; i <= n; i++) {
        t = vtext(verse_gi(g_bk, g_ch, i), &len);
        if (len > 510) len = 510;
        pos += sprintf(buf + pos, "%d ", i);
        memcpy(buf + pos, t, len); pos += len;
        buf[pos++] = '\r'; buf[pos++] = '\n';
    }
    buf[pos] = 0;
    copy_text(buf);
    free(buf);
    set_status("Capítulo copiado.");
}

static void set_font_size(int s)
{
    if (s < 12) s = 12;
    if (s > 30) s = 30;
    g_fsize = s;
    make_text_fonts();
    layout_pane();
    if (g_mode == 0 && g_sel > 0) scroll_to_item(g_sel - 1);
    InvalidateRect(g_pane, NULL, FALSE);
}

/* ------------------------------------------------------------ janela de leitura */

static LRESULT CALLBACK PaneProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    RECT rc;
    int i, b, c, v;
    switch (msg) {
    case WM_PAINT:
        paint_pane(hwnd);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_SIZE:
        if (g_nitems) layout_pane();
        return 0;
    case WM_VSCROLL:
        GetClientRect(hwnd, &rc);
        switch (LOWORD(wp)) {
        case SB_LINEUP: pane_scroll_by(-30); break;
        case SB_LINEDOWN: pane_scroll_by(30); break;
        case SB_PAGEUP: pane_scroll_by(-(rc.bottom - 30)); break;
        case SB_PAGEDOWN: pane_scroll_by(rc.bottom - 30); break;
        case SB_THUMBTRACK: case SB_THUMBPOSITION:
            g_scroll = HIWORD(wp); pane_scroll_by(0); break;
        }
        return 0;
    case WM_MOUSEWHEEL:
        pane_scroll_by(-(short)HIWORD(wp) / 120 * 60);
        return 0;
    case WM_LBUTTONDOWN:
        SetFocus(hwnd);
        i = item_at((short)HIWORD(lp));
        if (i < 0) return 0;
        if (g_mode == 1) {
            g_res_scroll = g_scroll;
            locate(g_items[i].gi, &b, &c, &v);
            open_chapter(b, c, v);
        } else {
            char st[128];
            locate(g_items[i].gi, &b, &c, &v);
            g_sel = v;
            InvalidateRect(hwnd, NULL, FALSE);
            sprintf(st, "%s %d:%d - duplo clique copia o versículo", g_book[b].name, c, v);
            set_status(st);
        }
        return 0;
    case WM_LBUTTONDBLCLK:
        if (g_mode == 0) copy_verse();
        return 0;
    case WM_GETDLGCODE:
        return DLGC_WANTARROWS;
    case WM_KEYDOWN:
        GetClientRect(hwnd, &rc);
        switch (wp) {
        case VK_UP: pane_scroll_by(-30); break;
        case VK_DOWN: pane_scroll_by(30); break;
        case VK_PRIOR: pane_scroll_by(-(rc.bottom - 30)); break;
        case VK_NEXT: case VK_SPACE: pane_scroll_by(rc.bottom - 30); break;
        case VK_HOME: g_scroll = 0; pane_scroll_by(0); break;
        case VK_END: g_scroll = g_total_h; pane_scroll_by(0); break;
        case VK_LEFT: if (g_mode == 0) move_chapter(-1); break;
        case VK_RIGHT: if (g_mode == 0) move_chapter(1); break;
        case VK_ESCAPE: SendMessage(g_hwnd, WM_COMMAND, CM_BACK, 0); break;
        }
        return 0;
    }
    return DefWindowProc(hwnd, msg, wp, lp);
}

static LRESULT CALLBACK EditProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == WM_KEYDOWN && wp == VK_RETURN) {
        SendMessage(g_hwnd, WM_COMMAND, hwnd == g_egoto ? ID_BGOTO : ID_BFIND, 0);
        return 0;
    }
    if (msg == WM_KEYDOWN && wp == VK_ESCAPE) { SetFocus(g_pane); return 0; }
    if (msg == WM_CHAR && (wp == '\r' || wp == 27)) return 0;
    return CallWindowProc(g_old_edit, hwnd, msg, wp, lp);
}

/* ------------------------------------------------------------ janela principal */

static void draw_button(DRAWITEMSTRUCT *d)
{
    char s[40];
    HBRUSH br;
    COLORREF bg, fg;
    int head = (d->CtlID == ID_BGOTO || d->CtlID == ID_BFIND);
    bg = head ? C_GOLD : RGB(240, 236, 228);
    fg = head ? RGB(60, 20, 10) : C_INK;
    if (d->itemState & ODS_SELECTED) bg = head ? RGB(200, 160, 70) : RGB(220, 214, 204);
    br = CreateSolidBrush(head ? C_HEAD : RGB(255, 255, 255));
    FillRect(d->hDC, &d->rcItem, br);
    DeleteObject(br);
    br = CreateSolidBrush(bg);
    SelectObject(d->hDC, br);
    SelectObject(d->hDC, GetStockObject(head ? NULL_PEN : BLACK_PEN));
    if (!head) {
        HPEN pen = CreatePen(PS_SOLID, 1, RGB(200, 192, 180));
        SelectObject(d->hDC, pen);
        RoundRect(d->hDC, d->rcItem.left, d->rcItem.top, d->rcItem.right, d->rcItem.bottom, 6, 6);
        SelectObject(d->hDC, GetStockObject(BLACK_PEN));
        DeleteObject(pen);
    } else {
        RoundRect(d->hDC, d->rcItem.left, d->rcItem.top, d->rcItem.right + 1, d->rcItem.bottom + 1, 6, 6);
    }
    DeleteObject(br);
    GetWindowText(d->hwndItem, s, sizeof(s));
    SetBkMode(d->hDC, TRANSPARENT);
    SetTextColor(d->hDC, fg);
    SelectObject(d->hDC, g_bold);
    DrawText(d->hDC, s, -1, &d->rcItem, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    if (d->itemState & ODS_FOCUS) {
        RECT r = d->rcItem;
        InflateRect(&r, -3, -3);
        DrawFocusRect(d->hDC, &r);
    }
}

static void draw_list_item(DRAWITEMSTRUCT *d)
{
    char s[64];
    HBRUSH br;
    RECT r = d->rcItem;
    int data, sel = (d->itemState & ODS_SELECTED) != 0;
    if (d->itemID == (UINT)-1) return;
    if (d->CtlID == ID_BOOKS) {
        data = (int)SendMessage(d->hwndItem, LB_GETITEMDATA, d->itemID, 0);
        if (data < 0) {
            br = CreateSolidBrush(C_LBL);
            FillRect(d->hDC, &r, br);
            DeleteObject(br);
            SetBkMode(d->hDC, TRANSPARENT);
            SetTextColor(d->hDC, C_MUTED);
            SelectObject(d->hDC, g_small);
            r.left += 10;
            DrawText(d->hDC, data == -1 ? "ANTIGO TESTAMENTO" : "NOVO TESTAMENTO", -1, &r,
                     DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            return;
        }
        strcpy(s, g_book[data].name);
    } else {
        sprintf(s, "%d", d->itemID + 1);
    }
    br = CreateSolidBrush(sel ? C_HEAD : RGB(255, 255, 255));
    FillRect(d->hDC, &r, br);
    DeleteObject(br);
    SetBkMode(d->hDC, TRANSPARENT);
    SetTextColor(d->hDC, sel ? RGB(255, 255, 255) : C_INK);
    SelectObject(d->hDC, sel ? g_bold : g_font);
    if (d->CtlID == ID_BOOKS) {
        r.left += 14;
        DrawText(d->hDC, s, -1, &r, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
    } else {
        DrawText(d->hDC, s, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
}

static void paint_main(HWND hwnd)
{
    PAINTSTRUCT ps;
    HDC dc;
    RECT rc, r;
    HBRUSH br;
    HPEN pen, oldp;
    char s[200];
    int x;

    dc = BeginPaint(hwnd, &ps);
    GetClientRect(hwnd, &rc);
    SetBkMode(dc, TRANSPARENT);

    /* cabeçalho */
    br = CreateSolidBrush(C_HEAD);
    SetRect(&r, 0, 0, rc.right, HEAD_H);
    FillRect(dc, &r, br);
    DeleteObject(br);
    DrawIconEx(dc, 12, 9, g_icon, 32, 32, 0, NULL, DI_NORMAL);
    SelectObject(dc, g_big);
    SetTextColor(dc, RGB(255, 255, 255));
    TextOut(dc, 52, 8, "Bíblia Sagrada", 14);
    SelectObject(dc, g_small);
    SetTextColor(dc, C_HEAD2);
    TextOut(dc, 53, 28, "Almeida Corrigida Fiel", 22);
    SelectObject(dc, g_font);
    SetTextColor(dc, RGB(255, 255, 255));
    GetWindowRect(g_egoto, &r);
    MapWindowPoints(NULL, hwnd, (POINT *)&r, 2);
    x = r.left - 52;
    TextOut(dc, x, 17, "Ir para:", 8);
    GetWindowRect(g_efind, &r);
    MapWindowPoints(NULL, hwnd, (POINT *)&r, 2);
    TextOut(dc, r.left - 50, 17, "Buscar:", 7);

    /* rótulos das listas */
    br = CreateSolidBrush(C_LBL);
    SetRect(&r, 0, HEAD_H, BOOKS_W + CHAPS_W, HEAD_H + LBL_H);
    FillRect(dc, &r, br);
    DeleteObject(br);
    SelectObject(dc, g_small);
    SetTextColor(dc, C_MUTED);
    TextOut(dc, 12, HEAD_H + 6, "LIVROS", 6);
    TextOut(dc, BOOKS_W + 10, HEAD_H + 6, "CAP.", 4);

    /* cabeçalho do texto */
    br = CreateSolidBrush(RGB(255, 255, 255));
    SetRect(&r, BOOKS_W + CHAPS_W, HEAD_H, rc.right, HEAD_H + PHEAD_H);
    FillRect(dc, &r, br);
    DeleteObject(br);
    pen = CreatePen(PS_SOLID, 1, C_LINE);
    oldp = (HPEN)SelectObject(dc, pen);
    MoveToEx(dc, BOOKS_W + CHAPS_W, HEAD_H + PHEAD_H - 1, NULL);
    LineTo(dc, rc.right, HEAD_H + PHEAD_H - 1);
    MoveToEx(dc, BOOKS_W + CHAPS_W - 1, HEAD_H, NULL);
    LineTo(dc, BOOKS_W + CHAPS_W - 1, rc.bottom - STAT_H);
    SelectObject(dc, oldp);
    DeleteObject(pen);
    x = BOOKS_W + CHAPS_W + 18;
    SelectObject(dc, g_big);
    SetTextColor(dc, C_INK);
    if (g_mode == 0) sprintf(s, "%s %d", g_book[g_bk].name, g_ch);
    else sprintf(s, "Busca: \"%s\"", g_query);
    TextOut(dc, x, HEAD_H + 6, s, (int)strlen(s));
    SelectObject(dc, g_small);
    SetTextColor(dc, C_MUTED);
    if (g_mode == 0)
        sprintf(s, "Capítulo %d de %d  ·  %d versículos", g_ch, g_book[g_bk].chaps, chap_verses(g_bk, g_ch));
    else if (g_res_total > MAX_RES)
        sprintf(s, "%ld versículos encontrados  ·  mostrando os primeiros %d", g_res_total, MAX_RES);
    else
        sprintf(s, "%ld versículo%s encontrado%s", g_res_total, g_res_total == 1 ? "" : "s",
                g_res_total == 1 ? "" : "s");
    TextOut(dc, x + 1, HEAD_H + 26, s, (int)strlen(s));

    /* barra de status */
    br = CreateSolidBrush(GetSysColor(COLOR_BTNFACE));
    SetRect(&r, 0, rc.bottom - STAT_H, rc.right, rc.bottom);
    FillRect(dc, &r, br);
    DeleteObject(br);
    DrawEdge(dc, &r, BDR_SUNKENOUTER, BF_TOP);
    SelectObject(dc, g_font);
    SetTextColor(dc, GetSysColor(COLOR_BTNTEXT));
    r.left += 8; r.top += 2;
    DrawText(dc, g_status, -1, &r, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);

    EndPaint(hwnd, &ps);
}

static void layout_main(int cx, int cy)
{
    int x = cx - 10, px = BOOKS_W + CHAPS_W;
    MoveWindow(g_bfind, x - 60, 14, 60, 23, TRUE);
    MoveWindow(g_efind, x - 60 - 6 - 150, 14, 150, 22, TRUE);
    x = x - 60 - 6 - 150 - 50 - 18;
    MoveWindow(g_bgoto, x - 34, 14, 34, 23, TRUE);
    MoveWindow(g_egoto, x - 34 - 6 - 96, 14, 96, 22, TRUE);
    MoveWindow(g_books, 0, HEAD_H + LBL_H, BOOKS_W, cy - HEAD_H - LBL_H - STAT_H, TRUE);
    MoveWindow(g_chaps, BOOKS_W, HEAD_H + LBL_H, CHAPS_W - 1, cy - HEAD_H - LBL_H - STAT_H, TRUE);
    MoveWindow(g_pane, px, HEAD_H + PHEAD_H, cx - px, cy - HEAD_H - PHEAD_H - STAT_H, TRUE);
    MoveWindow(g_bnext, cx - 14 - 96, HEAD_H + 10, 96, 26, TRUE);
    MoveWindow(g_bprev, cx - 14 - 96 - 6 - 96, HEAD_H + 10, 96, 26, TRUE);
    InvalidateRect(g_hwnd, NULL, FALSE);
}

static HMENU build_menu(void)
{
    HMENU bar = CreateMenu(), m1 = CreatePopupMenu(), m2 = CreatePopupMenu(), m3 = CreatePopupMenu();
    AppendMenu(m1, MF_STRING, CM_GOTO, "&Ir para...\tCtrl+G");
    AppendMenu(m1, MF_STRING, CM_FIND, "&Buscar...\tCtrl+F");
    AppendMenu(m1, MF_SEPARATOR, 0, NULL);
    AppendMenu(m1, MF_STRING, CM_PREVCH, "Capítulo &anterior\tAlt+Esquerda");
    AppendMenu(m1, MF_STRING, CM_NEXTCH, "&Próximo capítulo\tAlt+Direita");
    AppendMenu(m1, MF_SEPARATOR, 0, NULL);
    AppendMenu(m1, MF_STRING, CM_COPY, "&Copiar versículo\tCtrl+C");
    AppendMenu(m1, MF_STRING, CM_COPYCH, "Copiar ca&pítulo inteiro");
    AppendMenu(m1, MF_SEPARATOR, 0, NULL);
    AppendMenu(m1, MF_STRING, CM_EXIT, "&Sair");
    AppendMenu(m2, MF_STRING, CM_BIGGER, "Letra &maior\tCtrl++");
    AppendMenu(m2, MF_STRING, CM_SMALLER, "Letra m&enor\tCtrl+-");
    AppendMenu(m3, MF_STRING, CM_ABOUT, "&Sobre a Bíblia 98");
    AppendMenu(bar, MF_POPUP, (UINT)m1, "&Bíblia");
    AppendMenu(bar, MF_POPUP, (UINT)m2, "&Exibir");
    AppendMenu(bar, MF_POPUP, (UINT)m3, "&Ajuda");
    return bar;
}

static void save_state(void)
{
    char s[16];
    WINDOWPLACEMENT wp;
    sprintf(s, "%d", g_bk + 1); WritePrivateProfileString("biblia", "livro", s, g_ini);
    sprintf(s, "%d", g_ch); WritePrivateProfileString("biblia", "capitulo", s, g_ini);
    sprintf(s, "%d", g_fsize); WritePrivateProfileString("biblia", "letra", s, g_ini);
    wp.length = sizeof(wp);
    if (GetWindowPlacement(g_hwnd, &wp)) {
        sprintf(s, "%d", (int)(wp.rcNormalPosition.right - wp.rcNormalPosition.left));
        WritePrivateProfileString("janela", "largura", s, g_ini);
        sprintf(s, "%d", (int)(wp.rcNormalPosition.bottom - wp.rcNormalPosition.top));
        WritePrivateProfileString("janela", "altura", s, g_ini);
    }
}

static LRESULT CALLBACK MainProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    int i, data;
    char s[400];
    HWND f;
    switch (msg) {
    case WM_CREATE:
        g_hwnd = hwnd;
        g_books = CreateWindowEx(0, "LISTBOX", "", WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY |
                                 LBS_OWNERDRAWFIXED | LBS_NOINTEGRALHEIGHT,
                                 0, 0, 0, 0, hwnd, (HMENU)ID_BOOKS, g_inst, NULL);
        g_chaps = CreateWindowEx(0, "LISTBOX", "", WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY |
                                 LBS_OWNERDRAWFIXED | LBS_HASSTRINGS | LBS_NOINTEGRALHEIGHT,
                                 0, 0, 0, 0, hwnd, (HMENU)ID_CHAPS, g_inst, NULL);
        g_pane = CreateWindowEx(0, "Biblia98Texto", "", WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_TABSTOP,
                                0, 0, 0, 0, hwnd, (HMENU)ID_PANE, g_inst, NULL);
        g_egoto = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                                 0, 0, 0, 0, hwnd, (HMENU)ID_EGOTO, g_inst, NULL);
        g_efind = CreateWindowEx(WS_EX_CLIENTEDGE, "EDIT", "", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                                 0, 0, 0, 0, hwnd, (HMENU)ID_EFIND, g_inst, NULL);
        g_bgoto = CreateWindow("BUTTON", "Ir", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)ID_BGOTO, g_inst, NULL);
        g_bfind = CreateWindow("BUTTON", "Buscar", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)ID_BFIND, g_inst, NULL);
        g_bprev = CreateWindow("BUTTON", "« Anterior", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)ID_PREV, g_inst, NULL);
        g_bnext = CreateWindow("BUTTON", "Próximo »", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 0, 0, 0, 0, hwnd, (HMENU)ID_NEXT, g_inst, NULL);
        SendMessage(g_egoto, WM_SETFONT, (WPARAM)g_font, 0);
        SendMessage(g_efind, WM_SETFONT, (WPARAM)g_font, 0);
        SendMessage(g_egoto, EM_LIMITTEXT, 40, 0);
        SendMessage(g_efind, EM_LIMITTEXT, 60, 0);
        g_old_edit = (WNDPROC)SetWindowLong(g_egoto, GWL_WNDPROC, (LONG)EditProc);
        SetWindowLong(g_efind, GWL_WNDPROC, (LONG)EditProc);
        for (i = 0; i < g_nbooks; i++) {
            if (i == 0) { data = (int)SendMessage(g_books, LB_ADDSTRING, 0, 0); SendMessage(g_books, LB_SETITEMDATA, data, -1); }
            if (i == g_ntstart && i < g_nbooks) { data = (int)SendMessage(g_books, LB_ADDSTRING, 0, 0); SendMessage(g_books, LB_SETITEMDATA, data, -2); }
            data = (int)SendMessage(g_books, LB_ADDSTRING, 0, 0);
            SendMessage(g_books, LB_SETITEMDATA, data, i);
        }
        return 0;
    case WM_MEASUREITEM:
        ((MEASUREITEMSTRUCT *)lp)->itemHeight = 20;
        return TRUE;
    case WM_DRAWITEM:
        if (wp == ID_BOOKS || wp == ID_CHAPS) draw_list_item((DRAWITEMSTRUCT *)lp);
        else draw_button((DRAWITEMSTRUCT *)lp);
        return TRUE;
    case WM_SIZE:
        layout_main(LOWORD(lp), HIWORD(lp));
        return 0;
    case WM_GETMINMAXINFO:
        ((MINMAXINFO *)lp)->ptMinTrackSize.x = 760;
        ((MINMAXINFO *)lp)->ptMinTrackSize.y = 420;
        return 0;
    case WM_PAINT:
        paint_main(hwnd);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_SETFOCUS:
        SetFocus(g_pane);
        return 0;
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case ID_BOOKS:
            if (HIWORD(wp) == LBN_SELCHANGE) {
                i = (int)SendMessage(g_books, LB_GETCURSEL, 0, 0);
                data = (int)SendMessage(g_books, LB_GETITEMDATA, i, 0);
                if (data < 0) SendMessage(g_books, LB_SETCURSEL, book_item(g_bk), 0);
                else open_chapter(data, 1, 0);
            }
            break;
        case ID_CHAPS:
            if (HIWORD(wp) == LBN_SELCHANGE)
                open_chapter(g_bk, (int)SendMessage(g_chaps, LB_GETCURSEL, 0, 0) + 1, 0);
            break;
        case ID_BGOTO: do_goto(); break;
        case ID_BFIND: do_search(); break;
        case ID_PREV: if (g_mode == 1) open_chapter(g_bk, g_ch, g_sel); else move_chapter(-1); SetFocus(g_pane); break;
        case ID_NEXT: move_chapter(1); SetFocus(g_pane); break;
        case CM_PREVCH: if (g_mode == 0) move_chapter(-1); break;
        case CM_NEXTCH: if (g_mode == 0) move_chapter(1); break;
        case CM_BACK:
            if (g_mode == 1) open_chapter(g_bk, g_ch, g_sel);
            else if (g_nres > 0) show_search();
            break;
        case CM_GOTO: SetFocus(g_egoto); SendMessage(g_egoto, EM_SETSEL, 0, -1); break;
        case CM_FIND: SetFocus(g_efind); SendMessage(g_efind, EM_SETSEL, 0, -1); break;
        case CM_COPY:
            f = GetFocus();
            if (f == g_egoto || f == g_efind) SendMessage(f, WM_COPY, 0, 0);
            else copy_verse();
            break;
        case CM_COPYCH: copy_chapter(); break;
        case CM_BIGGER: set_font_size(g_fsize + 2); break;
        case CM_SMALLER: set_font_size(g_fsize - 2); break;
        case CM_ABOUT:
            sprintf(s, "Bíblia 98 %s - Almeida Corrigida Fiel\n\n"
                    "%d livros, %d capítulos, %ld versículos.\n"
                    "Versão para Windows 95/98/ME do BibliaDOS, em C e Win32 puro.\n\n"
                    "Ctrl+G vai para uma referência (jo 3:16, sl 23).\n"
                    "Ctrl+F busca uma palavra na Bíblia toda (amor* acha amores, amorosa...).\n"
                    "Duplo clique num versículo copia o texto.\n\n"
                    "© Copyright Eliel9012 2026",
                    APP_VERSION, g_nbooks, g_nchaps, g_nverses);
            MessageBox(hwnd, s, APP_TITLE, MB_ICONINFORMATION);
            break;
        case CM_EXIT: SendMessage(hwnd, WM_CLOSE, 0, 0); break;
        }
        return 0;
    case WM_DESTROY:
        save_state();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hwnd, msg, wp, lp);
}

int WINAPI WinMain(HINSTANCE inst, HINSTANCE prev, LPSTR cmd, int show)
{
    WNDCLASS wc;
    MSG msg;
    HWND old;
    const char *err;
    int w, h;
    ACCEL acc[8];
    (void)prev; (void)cmd;

    old = FindWindow("Biblia98Main", NULL);
    if (old) { ShowWindow(old, SW_RESTORE); SetForegroundWindow(old); return 0; }
    g_inst = inst;
    err = load_data();
    if (err) { MessageBox(NULL, err, APP_TITLE, MB_ICONERROR); return 1; }

    g_bk = GetPrivateProfileInt("biblia", "livro", 43, g_ini) - 1;
    g_ch = GetPrivateProfileInt("biblia", "capitulo", 3, g_ini);
    g_fsize = GetPrivateProfileInt("biblia", "letra", 17, g_ini);
    if (g_bk < 0 || g_bk >= g_nbooks) g_bk = 0;
    if (g_fsize < 12 || g_fsize > 30) g_fsize = 17;
    w = GetPrivateProfileInt("janela", "largura", 900, g_ini);
    h = GetPrivateProfileInt("janela", "altura", 620, g_ini);

    g_font = mkfont("MS Sans Serif", -11, 0);
    g_bold = mkfont("MS Sans Serif", -11, 1);
    g_small = mkfont("MS Sans Serif", -11, 0);
    g_big = mkfont("MS Sans Serif", -16, 1);
    make_text_fonts();
    g_icon = (HICON)LoadImage(inst, MAKEINTRESOURCE(IDI_APP), IMAGE_ICON, 32, 32, 0);
    g_icon_sm = (HICON)LoadImage(inst, MAKEINTRESOURCE(IDI_APP), IMAGE_ICON, 16, 16, 0);
    if (!g_icon) g_icon = LoadIcon(NULL, IDI_APPLICATION);

    memset(&wc, 0, sizeof(wc));
    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = PaneProc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = "Biblia98Texto";
    RegisterClass(&wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = MainProc;
    wc.hIcon = g_icon;
    wc.lpszClassName = "Biblia98Main";
    RegisterClass(&wc);

    CreateWindow("Biblia98Main", APP_TITLE " - Almeida Corrigida Fiel", WS_OVERLAPPEDWINDOW,
                 CW_USEDEFAULT, CW_USEDEFAULT, w, h, NULL, build_menu(), inst, NULL);
    if (g_icon_sm) SendMessage(g_hwnd, WM_SETICON, ICON_SMALL, (LPARAM)g_icon_sm);
    open_chapter(g_bk, g_ch, 0);
    ShowWindow(g_hwnd, show);
    UpdateWindow(g_hwnd);
    SetFocus(g_pane);

    acc[0].fVirt = FCONTROL | FVIRTKEY; acc[0].key = 'G'; acc[0].cmd = CM_GOTO;
    acc[1].fVirt = FCONTROL | FVIRTKEY; acc[1].key = 'F'; acc[1].cmd = CM_FIND;
    acc[2].fVirt = FCONTROL | FVIRTKEY; acc[2].key = 'C'; acc[2].cmd = CM_COPY;
    acc[3].fVirt = FCONTROL | FVIRTKEY; acc[3].key = VK_ADD; acc[3].cmd = CM_BIGGER;
    acc[4].fVirt = FCONTROL | FVIRTKEY; acc[4].key = VK_OEM_PLUS; acc[4].cmd = CM_BIGGER;
    acc[5].fVirt = FCONTROL | FVIRTKEY; acc[5].key = VK_SUBTRACT; acc[5].cmd = CM_SMALLER;
    acc[6].fVirt = FCONTROL | FVIRTKEY; acc[6].key = VK_OEM_MINUS; acc[6].cmd = CM_SMALLER;
    acc[7].fVirt = FALT | FVIRTKEY; acc[7].key = VK_LEFT; acc[7].cmd = CM_PREVCH;
    g_acc = CreateAcceleratorTable(acc, 8);

    while (GetMessage(&msg, NULL, 0, 0)) {
        if (msg.message == WM_SYSKEYDOWN && msg.wParam == VK_RIGHT) {
            SendMessage(g_hwnd, WM_COMMAND, CM_NEXTCH, 0);
            continue;
        }
        if (TranslateAccelerator(g_hwnd, g_acc, &msg)) continue;
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return (int)msg.wParam;
}
