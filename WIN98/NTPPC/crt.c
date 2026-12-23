/* crt.c: a biblioteca de C do porte para Windows NT PowerPC, só com o que o BIBLIA98.C usa, e a entrada do programa.
 * É incluído pelo main.c, porque todas as funções precisam dividir o mesmo TOC. */

size_t strlen(const char *s)
{
    const char *p = s;
    while (*p) p++;
    return (size_t)(p - s);
}

int strncmp(const char *a, const char *b, size_t n)
{
    for (; n; n--, a++, b++) {
        if (*a != *b) return (unsigned char)*a - (unsigned char)*b;
        if (!*a) break;
    }
    return 0;
}

int strcmp(const char *a, const char *b)
{
    while (*a && *a == *b) a++, b++;
    return (unsigned char)*a - (unsigned char)*b;
}

char *strcpy(char *to, const char *from)
{
    char *p = to;
    while ((*p++ = *from++) != 0) ;
    return to;
}

char *strncpy(char *to, const char *from, size_t n)
{
    size_t i;
    for (i = 0; i < n && from[i]; i++) to[i] = from[i];
    for (; i < n; i++) to[i] = 0;
    return to;
}

char *strcat(char *to, const char *from)
{
    strcpy(to + strlen(to), from);
    return to;
}

char *strchr(const char *s, int c)
{
    for (;; s++) {
        if (*s == (char)c) return (char *)s;
        if (!*s) return NULL;
    }
}

char *strrchr(const char *s, int c)
{
    const char *found = NULL;
    for (;; s++) {
        if (*s == (char)c) found = s;
        if (!*s) return (char *)found;
    }
}

char *strstr(const char *s, const char *find)
{
    size_t n = strlen(find);
    for (;; s++) {
        if (!strncmp(s, find, n)) return (char *)s;
        if (!*s) return NULL;
    }
}

static void move(char *to, const char *from, size_t n)
{
    if (to <= from) while (n--) *to++ = *from++;
    else while (n--) to[n] = from[n];
}

void *memmove(void *to, const void *from, size_t n)
{
    move(to, from, n);
    return to;
}

void *memcpy(void *to, const void *from, size_t n)
{
    move(to, from, n);
    return to;
}

void *memset(void *to, int c, size_t n)
{
    char *p = to;
    while (n--) *p++ = (char)c;
    return to;
}

int memcmp(const void *a, const void *b, size_t n)
{
    const unsigned char *x = a, *y = b;
    for (; n; n--, x++, y++)
        if (*x != *y) return *x - *y;
    return 0;
}

void *malloc(size_t n) { return HeapAlloc(GetProcessHeap(), 0, n ? n : 1); }
void free(void *p) { if (p) HeapFree(GetProcessHeap(), 0, p); }

/* ------------------------------------------------------------------ números */

int atoi(const char *s)
{
    int v = 0, neg = 0;
    while (*s == ' ' || *s == '\t') s++;
    if (*s == '-' || *s == '+') neg = *s++ == '-';
    for (; *s >= '0' && *s <= '9'; s++) v = v * 10 + (*s - '0');
    return neg ? -v : v;
}

/* %d %s %c e %%, com zero à esquerda, largura e precisão: o que o programa pede */
static int digits(char *out, unsigned v, int min)
{
    char t[12];
    int n = 0, i;
    do t[n++] = (char)('0' + v % 10); while ((v /= 10) != 0);
    while (n < min && n < (int)sizeof(t)) t[n++] = '0';
    for (i = 0; i < n; i++) out[i] = t[n - 1 - i];
    return n;
}

int sprintf(char *out, const char *f, ...)
{
    char *o = out, t[48];
    va_list ap;
    va_start(ap, f);
    for (; *f; f++) {
        int zero = 0, width = 0, prec = -1, n = 0, neg = 0;
        const char *s = t;
        if (*f != '%') {
            *o++ = *f;
            continue;
        }
        f++;
        if (*f == '0') zero = 1, f++;
        while (*f >= '0' && *f <= '9') width = width * 10 + (*f++ - '0');
        if (*f == '.')
            for (f++, prec = 0; *f >= '0' && *f <= '9'; f++) prec = prec * 10 + (*f - '0');
        if (*f == 'l') f++;
        switch (*f) {
        case 'd': {
            int v = va_arg(ap, int);
            neg = v < 0;
            n = digits(t, neg ? 0u - (unsigned)v : (unsigned)v, 1);
            break;
        }
        case 's':
            s = va_arg(ap, const char *);
            while ((prec < 0 || n < prec) && s[n]) n++;
            zero = 0;
            break;
        case 'c':
            t[0] = (char)va_arg(ap, int);
            n = 1;
            break;
        default:
            t[0] = *f;
            n = 1;
        }
        if (neg && zero) *o++ = '-';
        for (width -= n + neg; width > 0; width--) *o++ = zero ? '0' : ' ';
        if (neg && !zero) *o++ = '-';
        while (n--) *o++ = *s++;
    }
    va_end(ap);
    *o = 0;
    return (int)(o - out);
}

/* ------------------------------------------------------------------ entrada */

void ProgramEntry(void)
{
    STARTUPINFO si;
    char *line = GetCommandLine();
    if (*line == '"') {
        for (line++; *line && *line != '"'; line++) ;
        if (*line) line++;
    } else
        while (*line && *line != ' ') line++;
    while (*line == ' ') line++;
    si.dwFlags = 0;
    GetStartupInfo(&si);
    ExitProcess((UINT)WinMain(GetModuleHandle(NULL), NULL, line, si.dwFlags & STARTF_USESHOWWINDOW ? si.wShowWindow : SW_SHOWDEFAULT));
}
