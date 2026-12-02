#include "pal2/core/library.h"
#include "pal2/core/log.h"

#ifdef _WIN32
#define LIBRARY_NAME "ucrtbase.dll"
#define SYMBOL_NAME "puts"
#define GLOBAL_NAME "_environ"
#else
#define LIBRARY_NAME "libc.so.6"
#define SYMBOL_NAME "puts"
#define GLOBAL_NAME "environ"
#endif // _WIN32

typedef int (*PutsFn)(const char* str);

static PalBool testLoadInvalidLibrary(void)
{
    PalLibrary* library = palLoadLibrary("non-existent_library.bin");
    if (library != nullptr) {
        palLog(nullptr, "Expected nullptr when loading non-existent library");
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static PalBool testLoadAndFreeLibrary(void)
{
    PalLibrary* library = palLoadLibrary(LIBRARY_NAME);
    if (!library) {
        palLog(nullptr, "Failed to load library");
        return PAL_FALSE;
    }

    palFreeLibrary(library);
    return PAL_TRUE;
}

static PalBool testGetMissingSymbol(void)
{
    PalLibrary* library = palLoadLibrary(LIBRARY_NAME);
    if (!library) {
        palLog(nullptr, "Failed to load library");
        return PAL_FALSE;
    }

    if (palGetSymbol(library, "non-existent_symbol") != nullptr) {
        palLog(nullptr, "Expected nullptr for non-existent symbol");
        palFreeLibrary(library);
        return PAL_FALSE;
    }

    palFreeLibrary(library);
    return PAL_TRUE;
}

static PalBool testGetSymbol(void)
{
    PalLibrary* library = palLoadLibrary(LIBRARY_NAME);
    if (!library) {
        palLog(nullptr, "Failed to load library");
        return PAL_FALSE;
    }

    PutsFn putStr = (PutsFn)palGetSymbol(library, SYMBOL_NAME);
    if (!putStr) {
        palLog(nullptr, "Failed to get function symbol");
        palFreeLibrary(library);
        return PAL_FALSE;
    }

    palFreeLibrary(library);
    return PAL_TRUE;
}

static PalBool testGetMissingGlobal(void)
{
    PalLibrary* library = palLoadLibrary(LIBRARY_NAME);
    if (!library) {
        palLog(nullptr, "Failed to load library");
        return PAL_FALSE;
    }

    if (palGetGlobal(library, "non-existent_global") != nullptr) {
        palLog(nullptr, "Expected nullptr for non-existent global");
        palFreeLibrary(library);
        return PAL_FALSE;
    }

    palFreeLibrary(library);
    return PAL_TRUE;
}

static PalBool testGetGlobal(void)
{
    PalLibrary* library = palLoadLibrary(LIBRARY_NAME);
    if (!library) {
        palLog(nullptr, "Failed to load library");
        return PAL_FALSE;
    }

    char*** env = (char***)palGetGlobal(library, GLOBAL_NAME);
    if (!env || !(*env)) {
        palLog(nullptr, "Failed to get global symbol");
        palFreeLibrary(library);
        return PAL_FALSE;
    }

    palFreeLibrary(library);
    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running library test...");
    
    if (!testLoadInvalidLibrary()) {
        return -1;
    }

    if (!testLoadAndFreeLibrary()) {
        return -1;
    }

    if (!testGetMissingSymbol()) {
        return -1;
    }

    if (!testGetSymbol()) {
        return -1;
    }

    if (!testGetMissingGlobal()) {
        return -1;
    }

    if (!testGetGlobal()) {
        return -1;
    }

    return 0;
}