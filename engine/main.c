/**
 * Kuroba (KRB) Native Engine — Phase 9 (v1.1.1)
 * ============================================
 * MOTEUR C NATIF COMPLET (FULL KUROBA VM)
 */

#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <io.h>
__declspec(dllimport) int __stdcall SetConsoleOutputCP(unsigned int wCodePageID);
__declspec(dllimport) int __stdcall SetConsoleCP(unsigned int wCodePageID);
#else
#include <dirent.h>
#include <sys/time.h>
#endif
#include "include/vm.h"
#include "include/scanner.h"
#include "include/stdlib_krb.h"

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
        if (t.type == TOKEN_THEN || t.type == TOKEN_DO)
            depth++;
        else if (t.type == TOKEN_END)
            depth--;
        else if (t.type == TOKEN_LEFT_PAREN)
            depth++;
        else if (t.type == TOKEN_RIGHT_PAREN)
            depth--;
        else if (t.type == TOKEN_LEFT_BRACKET)
            depth++;
        else if (t.type == TOKEN_RIGHT_BRACKET)
            depth--;
        else if (t.type == TOKEN_LEFT_BRACE)
            depth++;
        else if (t.type == TOKEN_RIGHT_BRACE)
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
    printf("\x1b[36m  |_|\\_\\\\___/|_| \\_\\\\___/|____/_/   \\_\\  \x1b[33mv1.1.1 Interactive Shell\x1b[0m\n");
    printf("\x1b[90m  Type 'exit()' or press Ctrl+C to quit, 'clear()' to clear screen.\x1b[0m\n");

    krb_init_vm();
    char line[2048];
    char buffer[32768];
    buffer[0] = '\0';

    for (;;)
    {
        if (buffer[0] == '\0')
        {
            printf("\x1b[32m>>> \x1b[0m");
        }
        else
        {
            printf("\x1b[33m... \x1b[0m");
        }
        fflush(stdout);

        if (!fgets(line, sizeof(line), stdin))
        {
            printf("\n");
            break;
        }

        size_t len = strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
        {
            line[--len] = '\0';
        }

        char *p = line;
        while (*p == ' ' || *p == '\t')
            p++;

        if (strcmp(p, "exit()") == 0 || strcmp(p, "exit") == 0)
        {
            break;
        }
        if (strcmp(p, "clear()") == 0 || strcmp(p, "clear") == 0)
        {
            system("cls");
            buffer[0] = '\0';
            continue;
        }

        if (buffer[0] != '\0')
        {
            strcat(buffer, "\n");
        }
        strcat(buffer, line);

        if (get_unclosed_depth(buffer) <= 0)
        {
            krb_interpret_source(buffer);
            buffer[0] = '\0';
        }
    }

    krb_free_vm();
}

static int64_t cli_time_ms(void)
{
#ifdef _WIN32
    return (int64_t)((double)clock() * 1000.0 / (double)CLOCKS_PER_SEC);
#else
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (int64_t)tv.tv_sec * 1000 + (tv.tv_usec / 1000);
#endif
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

static void discover_test_files(const char *dir, TestFileList *out)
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
            discover_test_files(sub, out);
        }
        else if (has_test_suffix(name))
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
                discover_test_files(full, out);
        }
        else if (has_test_suffix(name))
        {
            tfl_push(out, full);
        }
    }
    closedir(d);
#endif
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
    int64_t tStart = cli_time_ms();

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

    int64_t totalMs = cli_time_ms() - tStart;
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

int main(int argc, char *argv[])
{
#ifdef _WIN32
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif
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
            printf("Kuroba (KRB) v1.1.1 (Native C Engine)\n");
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
            printf("  --no-warnings              Disable non-fatal compiler and runtime warnings\n");
            printf("  -v, --version              Show language version\n");
            printf("  -h, --help                 Show this help message\n");
            return 0;
        }

        struct stat st;
        if (has_test_suffix(argv[argIdx]) || (stat(argv[argIdx], &st) == 0 && (st.st_mode & S_IFDIR) != 0))
        {
            return run_test_target(argv[argIdx]);
        }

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
