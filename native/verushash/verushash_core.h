// Plain C++ entry points for the VerusHash variants used by the pool.
// Every function writes a 32 byte hash to `out`.
#ifndef VERUSHASH_CORE_H
#define VERUSHASH_CORE_H

#include <stddef.h>

void verushash_v1(unsigned char *out, const unsigned char *in, size_t len);    // VerusHash 1.0
void verushash_v2(unsigned char *out, const unsigned char *in, size_t len);    // VerusHash 2.0
void verushash_v2b(unsigned char *out, const unsigned char *in, size_t len);   // VerusHash 2.0b
void verushash_v2b1(unsigned char *out, const unsigned char *in, size_t len);  // VerusHash 2.1
// The block hash of a serialized block header (140 byte header + solution), as the Verus
// daemon computes it: VerusHash 2.2, or 2.3 when the solution version is 9 or higher.
// Handles PBaaS merge mined headers the same way the daemon does.
void verushash_v2b2(unsigned char *out, const unsigned char *in, size_t len);
// The block hash exactly as the Verus daemon v1.3.0 computes it (CBlockHeader::GetVerusV2Hash) for a
// serialized VERUS_V2 header: merge mining data is only cleared when a PBaaS header in a valid
// solution descriptor matches it, and a header that does not match is hashed as it is.
void verushash_block(unsigned char *out, const unsigned char *in, size_t len);
void verushash_v2b3(unsigned char *out, const unsigned char *in, size_t len);  // VerusHash 2.3

#endif
