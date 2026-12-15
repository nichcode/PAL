#include "pal2/core/library.h"
#include "pal2/core/log.h"

#ifdef _WIN32
#define LIBRARY_NAME "msvcrt.dll"
#define SYMBOL_NAME "abs"
#define GLOBAL_NAME "_environ"
#else
#define LIBRARY_NAME "libc.so.6"
#define SYMBOL_NAME "abs"
#define GLOBAL_NAME "environ"
#endif // _WIN32

typedef int (*AbsFn)(int x);

static PalBool testNullAndEmptyInputs(void)
{
    PalLibrary* libNull = palLoadLibrary(nullptr);
    if (libNull != nullptr) {
        palFreeLibrary(libNull);
    }

    PalLibrary* libEmpty = palLoadLibrary("");
    if (libEmpty != nullptr) {
        palFreeLibrary(libEmpty);
    }

    if (palGetSymbol(nullptr, SYMBOL_NAME) != nullptr) {
        palLog(nullptr, "Expected nullptr when library is nullptr in palGetSymbol");
        return PAL_FALSE;
    }

    if (palGetGlobal(nullptr, GLOBAL_NAME) != nullptr) {
        palLog(nullptr, "Expected nullptr when library is nullptr in palGetGlobal");
        return PAL_FALSE;
    }

    palFreeLibrary(nullptr);

    PalLibrary* library = palLoadLibrary(LIBRARY_NAME);
    if (!library) {
        palLog(nullptr, "Failed to load library for null-name tests");
        return PAL_FALSE;
    }

    if (palGetSymbol(library, nullptr) != nullptr || palGetSymbol(library, "") != nullptr) {
        palLog(nullptr, "Expected nullptr for null/empty symbol name");
        palFreeLibrary(library);
        return PAL_FALSE;
    }

    if (palGetGlobal(library, nullptr) != nullptr || palGetGlobal(library, "") != nullptr) {
        palLog(nullptr, "Expected nullptr for null/empty global name");
        palFreeLibrary(library);
        return PAL_FALSE;
    }

    palFreeLibrary(library);
    return PAL_TRUE;
}

static PalBool testLoadInvalidLibrary(void)
{
    PalLibrary* library = palLoadLibrary("non-existent_library.bin");
    if (library != nullptr) {
        palLog(nullptr, "Expected nullptr when loading non-existent library");
        palFreeLibrary(library);
        return PAL_FALSE;
    }

    return PAL_TRUE;
}

static PalBool testLoadMultipleHandles(void)
{
    /* Loading the same library twice should succeed and free cleanly */
    PalLibrary* lib1 = palLoadLibrary(LIBRARY_NAME);
    PalLibrary* lib2 = palLoadLibrary(LIBRARY_NAME);

    if (!lib1 || !lib2) {
        palLog(nullptr, "Failed to load library multiple times");
        if (lib1) {
            palFreeLibrary(lib1);
        }

        if (lib2) {
            palFreeLibrary(lib2);
        }
        return PAL_FALSE;
    }

    palFreeLibrary(lib1);
    palFreeLibrary(lib2);
    return PAL_TRUE;
}

static PalBool testGetAndCallSymbol(void)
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

    AbsFn absFn = (AbsFn)palGetSymbol(library, SYMBOL_NAME);
    if (!absFn) {
        palLog(nullptr, "Failed to get function symbol");
        palFreeLibrary(library);
        return PAL_FALSE;
    }

    /* actually invoke the resolved function to verify the pointer is valid */
    if (absFn(-42) != 42) {
        palLog(nullptr, "Resolved symbol returned unexpected result");
        palFreeLibrary(library);
        return PAL_FALSE;
    }

    palFreeLibrary(library);
    return PAL_TRUE;
}

static PalBool testGetAndReadGlobal(void)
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

    /* On POSIX/Windows, environ is char**; dlsym/GetProcAddress returns &environ (char***) */
    char*** envPtr = (char***)palGetGlobal(library, GLOBAL_NAME);
    if (!envPtr) {
        palLog(nullptr, "Failed to get global symbol");
        palFreeLibrary(library);
        return PAL_FALSE;
    }

    if (*envPtr == nullptr) {
        palLog(nullptr, "Global symbol dereferenced to nullptr");
        palFreeLibrary(library);
        return PAL_FALSE;
    }

    palFreeLibrary(library);
    return PAL_TRUE;
}

int main(void)
{
    palLog(nullptr, "Running core library test...");

    if (!testNullAndEmptyInputs()) {
        return -1;
    }

    if (!testLoadInvalidLibrary()) {
        return -1;
    }

    if (!testLoadMultipleHandles()) {
        return -1;
    }

    if (!testGetAndCallSymbol()) {
        return -1;
    }

    if (!testGetAndReadGlobal()) {
        return -1;
    }

    return 0;
}