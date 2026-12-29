#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <io.h>
#else
#include <dirent.h>
#endif
#include "../include/cli.h"
#include "../include/vm.h"
#include "../include/scanner.h"
#include "../include/stdlib_krb.h"

static char *read_file_from_disk(const char *path)
{
    FILE *file = fopen(path, "rb");
    if (file == NULL)
    {
        fprintf(stderr, "Could not open file \"%s\".\n", path);
        return NULL;
    }

    fseek(file, 0L, SEEK_END);
    size_t fileSize = ftell(file);
    rewind(file);

    char *buffer = (char *)malloc(fileSize + 1);
    if (buffer == NULL)
    {
        fprintf(stderr, "Not enough memory to read \"%s\".\n", path);
        fclose(file);
        return NULL;
    }

    size_t bytesRead = fread(buffer, sizeof(char), fileSize, file);
    buffer[bytesRead] = '\0';

    fclose(file);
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

        /* Scan code tokens on this line (ignoring strings and ~~ comments) */
        int leadClosers = 0;
        bool atLineStart = true;
        bool leadDedented = false;
        int delta = 0;
        bool lineHasThen = false;
        bool lineHasTry = false;
        bool lineHasCatch = false;
        bool lineHasElse = false;
        bool lineHasFinally = false;
        bool lineStartsWhile = false;

        /* First quick check for leading closer chars (`}`, `]`, `)`) */
        size_t k = 0;
        while (k < tLen && (line[k] == '}' || line[k] == ']' || line[k] == ')'))
        {
            leadClosers++;
            k++;
        }

        k = 0;
        while (k < tLen)
        {
            char c = line[k];
            if (c == '~' && k + 1 < tLen && line[k + 1] == '~')
                break; /* line comment */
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
                delta++;
                atLineStart = false;
                k++;
                continue;
            }
            if (c == '}' || c == ']' || c == ')')
            {
                delta--;
                atLineStart = false;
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

                /* Skip member names after `.` (e.g. `obj.end`, `obj.do`) */
                bool isProp = (ws > 0 && line[ws - 1] == '.');
                if (!isProp)
                {
                    if (atLineStart)
                    {
                        if (fmt_word_eq(w, wl, "end") || fmt_word_eq(w, wl, "elif") ||
                            fmt_word_eq(w, wl, "else") || fmt_word_eq(w, wl, "catch") ||
                            fmt_word_eq(w, wl, "finally"))
                        {
                            leadDedented = true;
                        }
                        else if (fmt_word_eq(w, wl, "while"))
                        {
                            lineStartsWhile = true;
                        }
                    }

                    if (fmt_word_eq(w, wl, "then"))
                    {
                        lineHasThen = true;
                        delta++;
                    }
                    else if (fmt_word_eq(w, wl, "do"))
                    {
                        delta++;
                    }
                    else if (fmt_word_eq(w, wl, "try"))
                    {
                        lineHasTry = true;
                    }
                    else if (fmt_word_eq(w, wl, "catch"))
                    {
                        lineHasCatch = true;
                    }
                    else if (fmt_word_eq(w, wl, "else"))
                    {
                        lineHasElse = true;
                    }
                    else if (fmt_word_eq(w, wl, "finally"))
                    {
                        lineHasFinally = true;
                    }
                    else if (fmt_word_eq(w, wl, "end"))
                    {
                        delta--;
                    }
                }
                atLineStart = false;
                continue;
            }
            if (c != ' ' && c != '\t')
                atLineStart = false;
            k++;
        }

        /* `try`, `catch`, `else`, `finally` without `then` still open a block (+1) */
        if (lineHasTry && !lineHasThen) delta++;
        if (lineHasCatch && !lineHasThen) delta++;
        if (lineHasElse && !lineHasThen) delta++;
        if (lineHasFinally && !lineHasThen) delta++;

        /* `do then ... while (...);` closes the `do` block when `while` has no `then` */
        bool isDoWhileClose = (lineStartsWhile && !lineHasThen);
        if (isDoWhileClose)
        {
            leadDedented = true;
            delta--;
        }

        /* Compute print indent for this line */
        int preDedent = leadClosers + (leadDedented ? 1 : 0);
        int lineIndent = indent - preDedent;
        if (lineIndent < 0)
            lineIndent = 0;

        for (int s = 0; s < lineIndent * 4; s++)
            fb_push(&out, ' ');
        fb_append_n(&out, line, tLen);
        fb_push(&out, '\n');

        /* Advance indent for next line */
        if (leadDedented && !isDoWhileClose && !(lineHasElse || lineHasCatch || lineHasFinally || lineHasThen))
        {
            /* `end` line already decremented via `delta` */
        }
        indent += delta;
        /* `elif`, `else`, `catch`, `finally` closed the previous sibling (-1) and opened their own (+1) -> net 0,
           so subtract the 1 implicit close since `delta` only saw their open (+1) */
        if (leadDedented && (lineHasElse || lineHasCatch || lineHasFinally || (lineHasThen && !isDoWhileClose && strncmp(line, "elif", 4) == 0)))
        {
            indent--;
        }
        if (indent < 0)
            indent = 0;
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
            printf("  fmt <file.krb | dir>       Format Kuroba source files (add --check for CI)\n");
            printf("  --no-warnings              Disable non-fatal compiler and runtime warnings\n");
            printf("  -v, --version              Show language version\n");
            printf("  -h, --help                 Show this help message\n");
            return 0;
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
