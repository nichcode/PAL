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

#include "backend_thread.h"
#include "pal2/thread/tls.h"

PalTLSId PAL_CALL palCreateTLS(PalTlsDestructorFn destructor)
{
    return backendCreateTLS(destructor);
}

void PAL_CALL palDestroyTLS(PalTLSId tls)
{
    if (!tls) {
        return;
    }

    backendDestroyTLS(tls);
}

void* PAL_CALL palGetTLS(PalTLSId tls)
{
    if (tls == 0) {
        return nullptr;
    }

    return backendGetTLS(tls);
}

void PAL_CALL palSetTLS(
    PalTLSId tls,
    void* data)
{
    if (tls == 0) {
        return;
    }

    backendSetTLS(tls, data);
}