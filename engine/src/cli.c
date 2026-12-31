#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <io.h>
#include <direct.h>
#else
#include <dirent.h>
#endif
#include "../include/cli.h"
#include "../include/vm.h"
#include "../include/memory.h"
#include "../include/scanner.h"
#include "../include/stdlib_krb.h"

static char *read_file_from_disk(const char *path)
{
    char *buffer = krb_read_file_alloc(path, NULL);
    if (buffer == NULL)
        fprintf(stderr, "Could not open file \"%s\".\n", path);
    return buffer;
}

static int get_unclosed_depth(const char *src)
{
    krb_init_scanner(src);
    int depth = 0;
    for (;;)
    {
        Token t = krb_scan_token();
        if (t.type == TOKEN_EOF)
            break;
        if (t.type == TOKEN_THEN || t.type == TOKEN_DO ||
            t.type == TOKEN_LEFT_PAREN || t.type == TOKEN_LEFT_BRACKET || t.type == TOKEN_LEFT_BRACE)
            depth++;
        else if (t.type == TOKEN_END ||
                 t.type == TOKEN_RIGHT_PAREN || t.type == TOKEN_RIGHT_BRACKET || t.type == TOKEN_RIGHT_BRACE)
            depth--;
    }
    return depth > 0 ? depth : 0;
}

static void repl(void)
{
    printf("\x1b[36m   _  ___   _ ____   ___  ____    _    \x1b[0m\n");
    printf("\x1b[36m  | |/ / | | |  _ \\ / _ \\| __ )  / \\   \x1b[0m\n");
    printf("\x1b[36m  | ' /| | | | |_) | | | |  _ \\ / _ \\  \x1b[0m\n");
    printf("\x1b[36m  | . \\| |_| |  _ <| |_| | |_) / ___ \\ \x1b[0m\n");
    printf("\x1b[36m  |_|\\_\\\\___/|_| \\_\\\\___/|____/_/   \\_\\  \x1b[33mv1.1.3 Interactive Shell\x1b[0m\n");
    printf("\x1b[90m  Type 'exit;' or press Ctrl+C to quit, 'clear;' to clear screen.\x1b[0m\n");

    krb_init_vm();
    char line[2048];
    char buffer[32768];
    buffer[0] = '\0';

    for (;;)
    {
        printf(buffer[0] == '\0' ? "\x1b[32m>>> \x1b[0m" : "\x1b[33m... \x1b[0m");
        fflush(stdout);

        if (!fgets(line, sizeof(line), stdin))
        {
            printf("\n");
            break;
        }

        size_t len = strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
            line[--len] = '\0';

        char *p = line;
        while (*p == ' ' || *p == '\t')
            p++;

        if (strcmp(p, "exit()") == 0 || strcmp(p, "exit") == 0 || strcmp(p, "exit;") == 0)
            break;
        if (strcmp(p, "clear()") == 0 || strcmp(p, "clear") == 0 || strcmp(p, "clear;") == 0)
        {
            printf("\x1b[2J\x1b[H");
            fflush(stdout);
            buffer[0] = '\0';
            continue;
        }

        if (buffer[0] != '\0')
            strcat(buffer, "\n");
        strcat(buffer, line);

        if (get_unclosed_depth(buffer) <= 0)
        {
            krb_interpret_source(buffer);
            buffer[0] = '\0';
        }
    }

    krb_free_vm();
}

typedef struct {
    char **items;
    int count;
    int cap;
} TestFileList;

static void tfl_push(TestFileList *list, const char *path)
{
    if (list->count >= list->cap)
    {
        list->cap = list->cap ? list->cap * 2 : 16;
        list->items = (char **)realloc(list->items, (size_t)list->cap * sizeof(char *));
    }
    list->items[list->count++] = _strdup(path);
}

static bool has_krb_suffix(const char *name)
{
    size_t len = strlen(name);
    return len > 4 && strcmp(name + len - 4, ".krb") == 0;
}

static bool has_test_suffix(const char *name)
{
    size_t len = strlen(name);
    const char *suf = ".test.krb";
    size_t slen = strlen(suf);
    return len > slen && strcmp(name + len - slen, suf) == 0;
}

static bool should_skip_dir(const char *name)
{
    return strcmp(name, ".") == 0 || strcmp(name, "..") == 0 ||
           strcmp(name, ".git") == 0 || strcmp(name, "node_modules") == 0 ||
           strcmp(name, "engine") == 0 || strcmp(name, "web") == 0 ||
           strcmp(name, "extension") == 0 || strcmp(name, ".vscode") == 0;
}

static void discover_files(const char *dir, TestFileList *out, bool testsOnly)
{
#ifdef _WIN32
    char pattern[1024];
    snprintf(pattern, sizeof(pattern), "%s\\*", dir);
    struct _finddata_t ffd;
    intptr_t hFind = _findfirst(pattern, &ffd);
    if (hFind == -1)
        return;
    do
    {
        const char *name = ffd.name;
        if (ffd.attrib & _A_SUBDIR)
        {
            if (should_skip_dir(name))
                continue;
            char sub[1024];
            snprintf(sub, sizeof(sub), "%s\\%s", dir, name);
            discover_files(sub, out, testsOnly);
        }
        else if (testsOnly ? has_test_suffix(name) : has_krb_suffix(name))
        {
            char full[1024];
            snprintf(full, sizeof(full), "%s\\%s", dir, name);
            tfl_push(out, full);
        }
    } while (_findnext(hFind, &ffd) == 0);
    _findclose(hFind);
#else
    DIR *d = opendir(dir);
    if (!d)
        return;
    struct dirent *ent;
    while ((ent = readdir(d)) != NULL)
    {
        const char *name = ent->d_name;
        char full[1024];
        snprintf(full, sizeof(full), "%s/%s", dir, name);
        struct stat st;
        if (stat(full, &st) != 0)
            continue;
        if (S_ISDIR(st.st_mode))
        {
            if (!should_skip_dir(name))
                discover_files(full, out, testsOnly);
        }
        else if (testsOnly ? has_test_suffix(name) : has_krb_suffix(name))
        {
            tfl_push(out, full);
        }
    }
    closedir(d);
#endif
}

static void discover_test_files(const char *dir, TestFileList *out)
{
    discover_files(dir, out, true);
}

/* ============================================================================
 * Native Kuroba Code Formatter (`kuroba fmt` / `--fmt` [--check])
 * ============================================================================ */

typedef struct {
    char *data;
    size_t len;
    size_t cap;
} FmtBuf;

static void fb_init(FmtBuf *b, size_t initial)
{
    b->cap = initial > 64 ? initial : 64;
    b->len = 0;
    b->data = (char *)malloc(b->cap);
    b->data[0] = '\0';
}

static void fb_append_n(FmtBuf *b, const char *s, size_t n)
{
    if (b->len + n + 1 > b->cap)
    {
        while (b->len + n + 1 > b->cap)
            b->cap *= 2;
        b->data = (char *)realloc(b->data, b->cap);
    }
    memcpy(b->data + b->len, s, n);
    b->len += n;
    b->data[b->len] = '\0';
}

static void fb_push(FmtBuf *b, char c)
{
    fb_append_n(b, &c, 1);
}

static bool fmt_is_ident_char(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
           (c >= '0' && c <= '9') || c == '_';
}

/* Pass 1: Collapse multi-line `[ ... ]` lists whose single-line form is < 16 chars */
static char *fmt_collapse_short_lists(const char *src)
{
    size_t n = strlen(src);
    FmtBuf out;
    fb_init(&out, n + 32);

    size_t i = 0;
    while (i < n)
    {
        /* Preserve triple-quoted strings verbatim */
        if (src[i] == '"' && i + 2 < n && src[i + 1] == '"' && src[i + 2] == '"')
        {
            size_t start = i;
            i += 3;
            while (i + 2 < n && !(src[i] == '"' && src[i + 1] == '"' && src[i + 2] == '"'))
                i++;
            if (i + 2 < n)
                i += 3;
            fb_append_n(&out, src + start, i - start);
            continue;
        }
        /* Preserve single/double quoted strings verbatim */
        if (src[i] == '"' || src[i] == '\'')
        {
            char q = src[i];
            size_t start = i++;
            while (i < n && src[i] != q)
            {
                if (src[i] == '\\' && i + 1 < n)
                    i++;
                i++;
            }
            if (i < n)
                i++;
            fb_append_n(&out, src + start, i - start);
            continue;
        }
        /* Preserve line comments verbatim */
        if (src[i] == '~' && i + 1 < n && src[i + 1] == '~')
        {
            size_t start = i;
            while (i < n && src[i] != '\n')
                i++;
            fb_append_n(&out, src + start, i - start);
            continue;
        }
        /* Candidate list literal `[` */
        if (src[i] == '[')
        {
            size_t j = i + 1;
            bool hasNewline = false;
            bool canCollapse = true;
            while (j < n && src[j] != ']')
            {
                if (src[j] == '\n')
                    hasNewline = true;
                else if (src[j] == '[' || src[j] == '{' || src[j] == '(')
                {
                    canCollapse = false;
                    break;
                }
                else if (src[j] == '~' && j + 1 < n && src[j + 1] == '~')
                {
                    canCollapse = false;
                    break;
                }
                else if (src[j] == '"' || src[j] == '\'')
                {
                    char q = src[j++];
                    while (j < n && src[j] != q)
                    {
                        if (src[j] == '\\' && j + 1 < n)
                            j++;
                        if (src[j] == '\n')
                        {
                            canCollapse = false;
                            break;
                        }
                        j++;
                    }
                    if (!canCollapse || j >= n)
                    {
                        canCollapse = false;
                        break;
                    }
                }
                j++;
            }
            if (canCollapse && hasNewline && j < n && src[j] == ']')
            {
                char collapsed[64];
                size_t cl = 0;
                collapsed[cl++] = '[';
                size_t k = i + 1;
                bool inStr = false;
                char q = 0;
                bool needSpace = false;
                while (k < j && cl < sizeof(collapsed) - 2)
                {
                    char c = src[k++];
                    if (inStr)
                    {
                        collapsed[cl++] = c;
                        if (c == '\\' && k < j && cl < sizeof(collapsed) - 2)
                            collapsed[cl++] = src[k++];
                        else if (c == q)
                            inStr = false;
                        continue;
                    }
                    if (c == ' ' || c == '\t' || c == '\r' || c == '\n')
                    {
                        if (cl > 1 && collapsed[cl - 1] != ' ' && collapsed[cl - 1] != '[')
                            needSpace = true;
                        continue;
                    }
                    if (c == ',')
                    {
                        if (cl > 1 && collapsed[cl - 1] == ' ')
                            cl--;
                        collapsed[cl++] = ',';
                        needSpace = true;
                        continue;
                    }
                    if (needSpace && cl > 1 && collapsed[cl - 1] != '[')
                    {
                        collapsed[cl++] = ' ';
                    }
                    needSpace = false;
                    if (c == '"' || c == '\'')
                    {
                        inStr = true;
                        q = c;
                    }
                    collapsed[cl++] = c;
                }
                while (cl > 1 && (collapsed[cl - 1] == ' ' || collapsed[cl - 1] == ','))
                    cl--;
                collapsed[cl++] = ']';
                collapsed[cl] = '\0';

                if (cl < 16)
                {
                    fb_append_n(&out, collapsed, cl);
                    i = j + 1;
                    continue;
                }
            }
        }
        fb_push(&out, src[i++]);
    }
    return out.data;
}

static bool fmt_word_eq(const char *s, size_t len, const char *kw)
{
    return strlen(kw) == len && memcmp(s, kw, len) == 0;
}

/* Pass 2: Normalize indentation (4 spaces), trim trailing spaces, preserve triple-quoted strings */
static char *krb_format_source(const char *rawSrc)
{
    char *pre = fmt_collapse_short_lists(rawSrc);
    size_t n = strlen(pre);
    FmtBuf out;
    fb_init(&out, n + 64);

    int indentStack[512];
    int indentTop = 0;
    int indent = 0;
    bool inTriple = false;
    int consecutiveBlanks = 0;
    size_t pos = 0;

    while (pos < n)
    {
        size_t lineStart = pos;
        while (pos < n && pre[pos] != '\n')
            pos++;
        size_t lineEnd = pos;
        if (pos < n && pre[pos] == '\n')
            pos++;

        /* Trim CR and trailing horizontal whitespace */
        while (lineEnd > lineStart && (pre[lineEnd - 1] == '\r' || pre[lineEnd - 1] == ' ' || pre[lineEnd - 1] == '\t'))
            lineEnd--;

        if (inTriple)
        {
            /* Keep triple-quoted string content verbatim */
            fb_append_n(&out, pre + lineStart, lineEnd - lineStart);
            fb_push(&out, '\n');
            for (size_t k = lineStart; k + 2 < lineEnd; k++)
            {
                if (pre[k] == '"' && pre[k + 1] == '"' && pre[k + 2] == '"')
                {
                    inTriple = false;
                    k += 2;
                }
            }
            consecutiveBlanks = 0;
            continue;
        }

        /* Skip leading whitespace */
        size_t trimStart = lineStart;
        while (trimStart < lineEnd && (pre[trimStart] == ' ' || pre[trimStart] == '\t'))
            trimStart++;

        size_t tLen = lineEnd - trimStart;
        if (tLen == 0)
        {
            consecutiveBlanks++;
            if (consecutiveBlanks <= 1 && out.len > 0)
                fb_push(&out, '\n');
            continue;
        }
        consecutiveBlanks = 0;

        const char *line = pre + trimStart;

        /* Scan ordered open/close/mid events on this line (ignoring strings and ~~ comments) */
        enum { EV_OPEN = 1, EV_CLOSE = 2, EV_MID = 3 };
        typedef struct { int kind; bool leading; } FmtEv;
        FmtEv events[256];
        int evCount = 0;
        bool atLineStart = true;
        bool lineHasThen = false, lineHasTry = false, lineHasCatch = false;
        bool lineHasElse = false, lineHasFinally = false, lineStartsWhile = false;

        size_t k = 0;
        while (k < tLen)
        {
            char c = line[k];
            if (c == '~' && k + 1 < tLen && line[k + 1] == '~')
                break;
            if (c == '"' && k + 2 < tLen && line[k + 1] == '"' && line[k + 2] == '"')
            {
                inTriple = !inTriple;
                k += 3;
                atLineStart = false;
                continue;
            }
            if (c == '"' || c == '\'')
            {
                char q = c;
                k++;
                while (k < tLen && line[k] != q)
                {
                    if (line[k] == '\\' && k + 1 < tLen)
                        k++;
                    k++;
                }
                if (k < tLen)
                    k++;
                atLineStart = false;
                continue;
            }
            if (c == '{' || c == '[' || c == '(')
            {
                if (evCount < 256) { events[evCount].kind = EV_OPEN; events[evCount++].leading = false; }
                atLineStart = false;
                k++;
                continue;
            }
            if (c == '}' || c == ']' || c == ')')
            {
                if (evCount < 256) { events[evCount].kind = EV_CLOSE; events[evCount++].leading = atLineStart; }
                k++;
                continue;
            }
            if (fmt_is_ident_char(c))
            {
                size_t ws = k;
                while (k < tLen && fmt_is_ident_char(line[k]))
                    k++;
                size_t wl = k - ws;
                const char *w = line + ws;
                bool isProp = (ws > 0 && line[ws - 1] == '.');
                if (!isProp)
                {
                    if (atLineStart && (fmt_word_eq(w, wl, "elif") || fmt_word_eq(w, wl, "else") ||
                                        fmt_word_eq(w, wl, "catch") || fmt_word_eq(w, wl, "finally")))
                    {
                        if (evCount < 256) { events[evCount].kind = EV_MID; events[evCount++].leading = true; }
                    }
                    else if (atLineStart && fmt_word_eq(w, wl, "while"))
                    {
                        lineStartsWhile = true;
                    }
                    if (fmt_word_eq(w, wl, "then")) { lineHasThen = true; if (evCount < 256) { events[evCount].kind = EV_OPEN; events[evCount++].leading = false; } }
                    else if (fmt_word_eq(w, wl, "do")) { if (evCount < 256) { events[evCount].kind = EV_OPEN; events[evCount++].leading = false; } }
                    else if (fmt_word_eq(w, wl, "try")) lineHasTry = true;
                    else if (fmt_word_eq(w, wl, "catch")) lineHasCatch = true;
                    else if (fmt_word_eq(w, wl, "else")) lineHasElse = true;
                    else if (fmt_word_eq(w, wl, "finally")) lineHasFinally = true;
                    else if (fmt_word_eq(w, wl, "end"))
                    {
                        if (evCount < 256) { events[evCount].kind = EV_CLOSE; events[evCount++].leading = atLineStart; }
                        continue; /* keep atLineStart true so `end);` also dedents trailing closers */
                    }
                }
                atLineStart = false;
                continue;
            }
            if (c != ' ' && c != '\t')
                atLineStart = false;
            k++;
        }

        if (lineHasTry && !lineHasThen && evCount < 256) { events[evCount].kind = EV_OPEN; events[evCount++].leading = false; }
        if (lineHasCatch && !lineHasThen && evCount < 256) { events[evCount].kind = EV_OPEN; events[evCount++].leading = false; }
        if (lineHasElse && !lineHasThen && evCount < 256) { events[evCount].kind = EV_OPEN; events[evCount++].leading = false; }
        if (lineHasFinally && !lineHasThen && evCount < 256) { events[evCount].kind = EV_OPEN; events[evCount++].leading = false; }

        if (lineStartsWhile && !lineHasThen)
        {
            int popped = (indentTop > 0) ? indentStack[--indentTop] : 0;
            indent -= popped;
            if (indent < 0) indent = 0;
        }

        int idx = 0;
        while (idx < evCount && events[idx].leading)
        {
            int popped = (indentTop > 0) ? indentStack[--indentTop] : 0;
            indent -= popped;
            if (indent < 0) indent = 0;
            idx++;
        }

        for (int s = 0; s < indent * 4; s++)
            fb_push(&out, ' ');
        fb_append_n(&out, line, tLen);
        fb_push(&out, '\n');

        int lineOpens = 0;
        for (; idx < evCount; idx++)
        {
            if (events[idx].kind == EV_OPEN)
            {
                int step = (lineOpens == 0) ? 1 : 0;
                lineOpens++;
                if (indentTop < 512) indentStack[indentTop++] = step;
                indent += step;
            }
            else if (events[idx].kind == EV_CLOSE)
            {
                int popped = (indentTop > 0) ? indentStack[--indentTop] : 0;
                indent -= popped;
                if (indent < 0) indent = 0;
                if (lineOpens > 0) lineOpens--;
            }
        }
    }

    /* Strip trailing extra blank lines, keep single final newline */
    while (out.len >= 2 && out.data[out.len - 1] == '\n' && out.data[out.len - 2] == '\n')
        out.data[--out.len] = '\0';

    free(pre);
    return out.data;
}

static int run_fmt_target(const char *target, bool checkOnly)
{
    TestFileList files = {NULL, 0, 0};

    struct stat st;
    if (stat(target, &st) != 0)
    {
        fprintf(stderr, "\x1b[31mkuroba fmt: error:\x1b[0m path not found: \"%s\"\n", target);
        return 1;
    }
    if ((st.st_mode & S_IFDIR) != 0)
        discover_files(target, &files, false);
    else
        tfl_push(&files, target);

    if (files.count == 0)
    {
        printf("\x1b[33mkuroba fmt:\x1b[0m no .krb files found in \"%s\".\n", target);
        return 0;
    }

    int64_t tStart = krb_now_ms();
    int changed = 0;
    for (int i = 0; i < files.count; i++)
    {
        char *src = read_file_from_disk(files.items[i]);
        if (!src)
            continue;
        char *formatted = krb_format_source(src);
        bool diff = (strcmp(src, formatted) != 0);
        if (diff)
        {
            changed++;
            if (checkOnly)
            {
                printf("  \x1b[33m[DIFF]\x1b[0m %s\n", files.items[i]);
            }
            else
            {
                FILE *f = fopen(files.items[i], "wb");
                if (f)
                {
                    fwrite(formatted, 1, strlen(formatted), f);
                    fclose(f);
                    printf("  \x1b[32m[FMT]\x1b[0m  %s\n", files.items[i]);
                }
            }
        }
        free(formatted);
        free(src);
    }

    int total = files.count;
    int unchanged = total - changed;
    int64_t elapsed = krb_now_ms() - tStart;

    for (int i = 0; i < files.count; i++)
        free(files.items[i]);
    free(files.items);

    if (changed > 0)
        printf("\n");

    if (checkOnly)
    {
        if (changed > 0)
        {
            printf("\x1b[31mkuroba fmt --check:\x1b[0m %d of %d %s %s formatting (%lldms)\n",
                   changed, total, total == 1 ? "file" : "files",
                   changed == 1 ? "requires" : "require", (long long)elapsed);
            printf("Run 'kuroba fmt %s' to apply fixes.\n", target);
            return 1;
        }
        printf("\x1b[32mkuroba fmt --check:\x1b[0m %d %s verified, all formatted (%lldms)\n",
               total, total == 1 ? "file" : "files", (long long)elapsed);
        return 0;
    }

    if (changed == 0)
    {
        printf("\x1b[32mkuroba fmt:\x1b[0m %d %s already formatted (%lldms)\n",
               total, total == 1 ? "file" : "files", (long long)elapsed);
    }
    else
    {
        printf("\x1b[32mkuroba fmt:\x1b[0m %d %s formatted, %d unchanged (%lldms)\n",
               changed, changed == 1 ? "file" : "files", unchanged, (long long)elapsed);
    }
    return 0;
}

static void set_base_dir_for_file(const char *filePath)
{
    char dir[1024];
    snprintf(dir, sizeof(dir), "%s", filePath);
    char *sep = strrchr(dir, '\\');
    char *sep2 = strrchr(dir, '/');
    if (sep2 && (!sep || sep2 > sep))
        sep = sep2;
    if (sep)
        *sep = '\0';
    else
        snprintf(dir, sizeof(dir), ".");
    krb_set_base_dir(dir);
    krb_mark_loaded_file(filePath);
}

static int run_test_target(const char *target)
{
    TestFileList files = {NULL, 0, 0};

    struct stat st;
    if (stat(target, &st) != 0)
    {
        fprintf(stderr, "\x1b[31mTest target not found: %s\x1b[0m\n", target);
        return 1;
    }
    if ((st.st_mode & S_IFDIR) != 0)
        discover_test_files(target, &files);
    else
        tfl_push(&files, target);

    if (files.count == 0)
    {
        printf("\x1b[33mNo *.test.krb files found in \"%s\".\x1b[0m\n", target);
        return 0;
    }

    int totalPassed = 0;
    int totalFailed = 0;
    int fileErrors = 0;
    int64_t tStart = krb_now_ms();

    for (int i = 0; i < files.count; i++)
    {
        printf("\x1b[36m> %s\x1b[0m\n", files.items[i]);
        fflush(stdout);
        char *src = read_file_from_disk(files.items[i]);
        if (!src)
        {
            fileErrors++;
            continue;
        }
        krb_init_vm();
        set_base_dir_for_file(files.items[i]);
        InterpretResult res = krb_interpret_source(src);
        int passed = krb_test_get_passed();
        int failed = krb_test_get_failed();
        krb_free_vm();
        free(src);

        totalPassed += passed;
        totalFailed += failed;
        if (res != INTERPRET_OK)
            fileErrors++;
        else if (passed == 0 && failed == 0)
            printf("  \x1b[33m[WARN]\x1b[0m No tests executed in \"%s\" (0 tests found)\n", files.items[i]);
    }

    int64_t totalMs = krb_now_ms() - tStart;
    int allFailed = totalFailed + fileErrors;
    printf("\n");
    if (allFailed > 0)
        printf("\x1b[31mFAIL\x1b[0m %d file(s) | %d passed, %d failed (%lldms)\n",
               files.count, totalPassed, allFailed, (long long)totalMs);
    else if (totalPassed == 0)
        printf("\x1b[33mWARN\x1b[0m %d file(s) | 0 tests executed (%lldms)\n",
               files.count, (long long)totalMs);
    else
        printf("\x1b[32mPASS\x1b[0m %d file(s) | %d passed, 0 failed (%lldms)\n",
               files.count, totalPassed, (long long)totalMs);

    for (int i = 0; i < files.count; i++)
        free(files.items[i]);
    free(files.items);

    return allFailed == 0 ? 0 : 1;
}

/* ============================================================================
 * Project Scaffolder (`kuroba init [name] [--web]`)
 * ============================================================================ */

static void cli_mkdir_p(const char *path)
{
    if (!path || !path[0] || strcmp(path, ".") == 0)
        return;
    char tmp[1024];
    snprintf(tmp, sizeof(tmp), "%s", path);
    size_t len = strlen(tmp);
    while (len > 1 && (tmp[len - 1] == '/' || tmp[len - 1] == '\\'))
        tmp[--len] = '\0';
    for (size_t i = 1; i < len; i++)
    {
        if (tmp[i] == '/' || tmp[i] == '\\')
        {
#ifdef _WIN32
            if (i == 2 && tmp[1] == ':')
                continue;
#endif
            char saved = tmp[i];
            tmp[i] = '\0';
#ifdef _WIN32
            _mkdir(tmp);
#else
            mkdir(tmp, 0755);
#endif
            tmp[i] = saved;
        }
    }
#ifdef _WIN32
    _mkdir(tmp);
#else
    mkdir(tmp, 0755);
#endif
}

static void cli_write_file(const char *path, const char *content, bool force, int *created, int *skipped)
{
    struct stat st;
    if (!force && stat(path, &st) == 0)
    {
        printf("  \x1b[33m[SKIP]\x1b[0m   %s (already exists)\n", path);
        (*skipped)++;
        return;
    }
    FILE *f = fopen(path, "wb");
    if (!f)
    {
        fprintf(stderr, "  \x1b[31m[ERROR]\x1b[0m  failed to write %s\n", path);
        return;
    }
    fwrite(content, 1, strlen(content), f);
    fclose(f);
    printf("  \x1b[32m[CREATE]\x1b[0m %s\n", path);
    (*created)++;
}

typedef struct {
    const char *name;
    bool tplWeb;
    bool tplKdat;
    bool tplLib;
    bool noTest;
    bool noGit;
    bool force;
} InitOpts;

static int run_init_target(const InitOpts *opt)
{
    bool isCurrentDir = (opt->name == NULL || strcmp(opt->name, ".") == 0);
    const char *root = isCurrentDir ? "." : opt->name;
    const char *projName = isCurrentDir ? "kuroba-app" : opt->name;
    const char *slash = strrchr(projName, '/');
    const char *bslash = strrchr(projName, '\\');
    if (bslash && (!slash || bslash > slash)) slash = bslash;
    if (slash && slash[1]) projName = slash + 1;

    if (!isCurrentDir)
        cli_mkdir_p(root);

    int created = 0, skipped = 0;
    const char *kindLabel = opt->tplWeb && opt->tplKdat ? "web+kdat" :
                            opt->tplWeb ? "web" :
                            opt->tplLib ? "lib" :
                            opt->tplKdat ? "kdat" : "cli";
    printf("\x1b[36mkuroba init:\x1b[0m scaffolding %s project \"%s\"...\n\n", kindLabel, projName);

    const char *gitignoreContent =
        ".env\n"
        "*.log\n"
        "saves/*.tmp\n";

    const char *testContent =
        "import Std ~Test;\n"
        "\n"
        "Test.run(\"sanity check\", function ~() then\n"
        "    ivar nums = [3, 1, 2];\n"
        "    nums.sort();\n"
        "    Test.assertEq(nums[0], 1);\n"
        "    Test.assertEq(nums.count(), 3);\n"
        "end);\n"
        "\n"
        "Test.summary();\n";

    const char *kdatDbContent =
        "namespace Db;\n"
        "\n"
        "import Std.Data ~Kdat;\n"
        "import Std.IO ~(Dir, File);\n"
        "\n"
        "iconst DATA_DIR = \"saves\";\n"
        "iconst DB_PATH = \"saves/store.kdat\";\n"
        "Dir.create(DATA_DIR);\n"
        "\n"
        "function loadStore() then\n"
        "    if (!File.exists(DB_PATH)) return { items: [] };\n"
        "    return Kdat.read(DB_PATH);\n"
        "end\n"
        "\n"
        "function saveStore(ivar data) then\n"
        "    return Kdat.write(DB_PATH, data, \"v1:store\");\n"
        "end\n"
        "\n"
        "export ~(loadStore, saveStore);\n";

    if (opt->tplWeb)
    {
        char pServer[1024], pIndex[1024], pEnv[1024];
        snprintf(pServer, sizeof(pServer), "%s/server", root);
        snprintf(pIndex, sizeof(pIndex), "%s/server/index.krb", root);
        snprintf(pEnv, sizeof(pEnv), "%s/.env", root);
        cli_mkdir_p(pServer);

        char webIndex[1280];
        snprintf(webIndex, sizeof(webIndex),
            "import Web ~Server;\n"
            "import Std ~(Process, Term);\n"
            "%s\n"
            "Process.Env.load(\".env\");\n"
            "\n"
            "iconst app = Server.create();\n"
            "app.cors(\"*\");\n"
            "app.logger();\n"
            "\n"
            "app.onError(function ~(ivar err, ivar req, ivar res) then\n"
            "    pasteLn(Term.red(~\"[{err.name}] {err.message} on {req.path}\"));\n"
            "    res.status(500).json({ error: \"Internal Server Error\" });\n"
            "end);\n"
            "\n"
            "app.get(\"/api/health\", function ~(ivar req, ivar res) then\n"
            "    res.json({ ok: TRUE, app: \"%s\", ip: req.ip });\n"
            "end);\n"
            "\n"
            "iconst~Int PORT = Process.Env.get(\"PORT\", 4056);\n"
            "app.listen(PORT, function ~() then\n"
            "    pasteLn(Term.green(~\"%s -> http://localhost:{PORT}\"));\n"
            "end);\n",
            opt->tplKdat ? "import Db;\n" : "", projName, projName);

        cli_write_file(pIndex, webIndex, opt->force, &created, &skipped);
        if (opt->tplKdat)
        {
            char pDb[1024];
            snprintf(pDb, sizeof(pDb), "%s/server/db.krb", root);
            cli_write_file(pDb, kdatDbContent, opt->force, &created, &skipped);
        }
        cli_write_file(pEnv, "PORT=4056\n", opt->force, &created, &skipped);
    }
    else if (opt->tplLib)
    {
        char pLib[1024], pMod[1024];
        snprintf(pLib, sizeof(pLib), "%s/lib", root);
        snprintf(pMod, sizeof(pMod), "%s/lib/index.krb", root);
        cli_mkdir_p(pLib);

        char libContent[512];
        snprintf(libContent, sizeof(libContent),
            "namespace Core;\n"
            "\n"
            "function greet(ivar name = \"world\") then\n"
            "    return ~\"Hello from %s, {name}!\";\n"
            "end\n"
            "\n"
            "export ~greet;\n",
            projName);

        cli_write_file(pMod, libContent, opt->force, &created, &skipped);
    }
    else if (opt->tplKdat)
    {
        char pMain[1024];
        snprintf(pMain, sizeof(pMain), "%s/main.krb", root);
        const char *kdatMain =
            "import Std.Data ~Kdat;\n"
            "import Std.IO ~Dir;\n"
            "\n"
            "Dir.create(\"saves\");\n"
            "iconst path = \"saves/data.kdat\";\n"
            "Kdat.write(path, { ok: TRUE, version: 1, items: [1, 2, 3] }, \"v1:demo\");\n"
            "pasteLn(~\"Meta: {Kdat.meta(path)}\");\n"
            "pasteLn(Kdat.read(path));\n";
        cli_write_file(pMain, kdatMain, opt->force, &created, &skipped);
    }
    else
    {
        char pMain[1024];
        snprintf(pMain, sizeof(pMain), "%s/main.krb", root);
        char mainContent[512];
        snprintf(mainContent, sizeof(mainContent),
            "import Std ~(Term, Time);\n"
            "\n"
            "iconst APP_NAME = \"%s\";\n"
            "\n"
            "pasteLn(Term.green(~\"Welcome to {APP_NAME}!\"));\n"
            "pasteLn(~\"Started at {Time.iso()}\");\n",
            projName);
        cli_write_file(pMain, mainContent, opt->force, &created, &skipped);
    }

    if (!opt->noTest)
    {
        char pTests[1024], pTestFile[1024];
        snprintf(pTests, sizeof(pTests), "%s/tests", root);
        snprintf(pTestFile, sizeof(pTestFile), "%s/tests/main.test.krb", root);
        cli_mkdir_p(pTests);
        cli_write_file(pTestFile, testContent, opt->force, &created, &skipped);
    }
    if (!opt->noGit)
    {
        char pGitignore[1024];
        snprintf(pGitignore, sizeof(pGitignore), "%s/.gitignore", root);
        cli_write_file(pGitignore, gitignoreContent, opt->force, &created, &skipped);
    }

    printf("\n\x1b[32mkuroba init:\x1b[0m %d file(s) created, %d skipped.\n", created, skipped);
    printf("Next steps:\n");
    if (!isCurrentDir)
        printf("  cd %s\n", root);
    if (opt->tplWeb)
        printf("  krb server/index.krb\n");
    else if (opt->tplLib)
        printf("  krb lib/index.krb\n");
    else
        printf("  krb main.krb\n");
    if (!opt->noTest)
        printf("  krb tests\n");
    return 0;
}

int krb_cli_run(int argc, char *argv[])
{
    int argIdx = 1;
    while (argIdx < argc && strcmp(argv[argIdx], "--no-warnings") == 0)
    {
        krb_warnings_enabled = false;
        argIdx++;
    }

    if (argIdx < argc)
    {
        if (strcmp(argv[argIdx], "-v") == 0 || strcmp(argv[argIdx], "--version") == 0)
        {
            printf("Kuroba (KRB) v1.1.3 (Native C Engine)\n");
            return 0;
        }
        if (strcmp(argv[argIdx], "-h") == 0 || strcmp(argv[argIdx], "--help") == 0)
        {
            printf("Usage:\n");
            printf("  kuroba [options] [file.krb | file.test.krb | dir] [args...]\n\n");
            printf("Options:\n");
            printf("  (no args)                  Start the interactive REPL shell\n");
            printf("  <file.krb>                 Execute the specified script\n");
            printf("  <file.test.krb | dir>      Auto-detect and run *.test.krb unit tests\n");
            printf("  init [-cli|-web|-kdat|-lib] [-no-test] [-no-git] [-force] [name]\n");
            printf("                             Scaffold a new Kuroba project\n");
            printf("  fmt <file.krb | dir>       Format Kuroba source files (add --check for CI)\n");
            printf("  --no-warnings              Disable non-fatal compiler and runtime warnings\n");
            printf("  -v, --version              Show language version\n");
            printf("  -h, --help                 Show this help message\n");
            return 0;
        }
        if (strcmp(argv[argIdx], "init") == 0)
        {
            InitOpts opt;
            memset(&opt, 0, sizeof(opt));
            for (int i = argIdx + 1; i < argc; i++)
            {
                const char *a = argv[i];
                if (strcmp(a, "-web") == 0 || strcmp(a, "--web") == 0)
                    opt.tplWeb = true;
                else if (strcmp(a, "-kdat") == 0 || strcmp(a, "--kdat") == 0)
                    opt.tplKdat = true;
                else if (strcmp(a, "-lib") == 0 || strcmp(a, "--lib") == 0)
                    opt.tplLib = true;
                else if (strcmp(a, "-cli") == 0 || strcmp(a, "--cli") == 0)
                    ; /* default */
                else if (strcmp(a, "-no-test") == 0 || strcmp(a, "--no-test") == 0)
                    opt.noTest = true;
                else if (strcmp(a, "-no-git") == 0 || strcmp(a, "--no-git") == 0)
                    opt.noGit = true;
                else if (strcmp(a, "-force") == 0 || strcmp(a, "--force") == 0)
                    opt.force = true;
                else if (a[0] == '-')
                {
                    fprintf(stderr, "\x1b[31mkuroba init: error:\x1b[0m unknown option \"%s\"\n", a);
                    fprintf(stderr, "Available options: -cli, -web, -kdat, -lib, -no-test, -no-git, -force\n");
                    return 1;
                }
                else
                    opt.name = a;
            }
            return run_init_target(&opt);
        }
        if (strcmp(argv[argIdx], "fmt") == 0 || strcmp(argv[argIdx], "--fmt") == 0)
        {
            bool checkOnly = false;
            const char *target = ".";
            for (int i = argIdx + 1; i < argc; i++)
            {
                if (strcmp(argv[i], "--check") == 0)
                    checkOnly = true;
                else
                    target = argv[i];
            }
            return run_fmt_target(target, checkOnly);
        }

        struct stat st;
        if (has_test_suffix(argv[argIdx]) || (stat(argv[argIdx], &st) == 0 && (st.st_mode & S_IFDIR) != 0))
            return run_test_target(argv[argIdx]);

        krb_init_vm();
        set_base_dir_for_file(argv[argIdx]);
        char *source = read_file_from_disk(argv[argIdx]);
        if (source != NULL)
        {
            krb_interpret_source(source);
            free(source);
        }
        krb_free_vm();
        return 0;
    }

    repl();
    return 0;
}
