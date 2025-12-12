#ifndef DECLERATIONS_H
#define DECLERATIONS_H

/*
 * Copyright (c) 2025 Hakan Durgel
 * Licensed under AGPL-3.0 (non-commercial use only)
 * https://www.gnu.org/licenses/agpl-3.0.html
 */

enum NMErrorCode
{
    NM_SUCCESS,             // Everything went well!
    NM_UNINITIALIZED,       // Network-Manager was not previously initialized!
    NM_INVALID,             // Using the Method/Resource isn't valid!
    NM_INVALIDARGS,         // Invalid use of arguments
    NM_ALLOC,               // Couldn't allocate resource
    NM_COMMERR,             // Couldn't establish low-level communication channel with kernel
    NM_CONFIG,              // An error occured while setting up the communication channel
    NM_POLL_ERR,            // System-Error occured while polling for new messages
    NM_PARSE_ERR,           // Error occured while parsing kernel message
    NM_KERNEL_ERR,          // Last operation returned a standard error from kernel
};

#endif // DECLERATIONS_H
