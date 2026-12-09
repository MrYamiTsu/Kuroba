/**
 * Kuroba (KRB) Native Engine — Phase 11 (v1.1.2)
 * ==============================================
 * Entry point for the standalone Native C99 CLI.
 */

#ifdef _WIN32
__declspec(dllimport) int __stdcall SetConsoleOutputCP(unsigned int wCodePageID);
__declspec(dllimport) int __stdcall SetConsoleCP(unsigned int wCodePageID);
#endif
#include "include/cli.h"

int main(int argc, char *argv[])
{
#ifdef _WIN32
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif
    return krb_cli_run(argc, argv);
}
