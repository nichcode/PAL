/**
 * Copyright (C) 2025-2026 Nicholas Agbo <agbonicholas04@gmail.com>
 *
 * This software is provided 'as-is', without any express or implied
 * warranty.  In no event will the authors be held liable for any damages
 * arising from the use of this software.
 *
 * Permission is granted to anyone to use this software for any purpose,
 * including commercial applications, and to alter it and redistribute it
 * freely, subject to the following restrictions:
 *
 * 1. The origin of this software must not be misrepresented; you must not
 *    claim that you wrote the original software. If you use this software
 *    in a product, an acknowledgment in the product documentation would be
 *    appreciated but is not required.
 *
 * 2. Altered source versions must be plainly marked as such, and must not be
 *    misrepresented as being the original software.
 *
 * 3. This notice may not be removed or altered from any source distribution.
 */

#include "thread/backend_thread.h"
#include "pal2/thread/tls.h"

#if PLATFORM_POSIX
#include <pthread.h>

PalTLSId backendCreateTLS(PalTlsDestructorFn destructor)
{
    pthread_key_t key;
    if (pthread_key_create(&key, destructor) != 0) {
        return 0;
    }

    // Offset by +1 so key 0 does not collide with invalid PalTLSId (0).
    return (PalTLSId)(key + 1);
}

void backendDestroyTLS(PalTLSId tls)
{
    pthread_key_delete((pthread_key_t)(tls - 1));
}

void* backendGetTLS(PalTLSId tls)
{
    return pthread_getspecific((pthread_key_t)(tls - 1));
}

void backendSetTLS(
    PalTLSId tls,
    void* data)
{
    pthread_setspecific((pthread_key_t)(tls - 1), data);
}

#endif // PLATFORM_POSIX