// Based on verushash.cc from https://github.com/VerusCoin/verushash-node
// (hellcatz, Michael Toutonghi), reworked to be independent of the Node/V8
// API version and of libsodium. Only the portable (non AES-NI) code path is
// built, so the result is the same on every CPU and on ARM.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mutex>
#include <new>
#include <vector>

#include "crypto/verus_hash.h"
#include "blake2b.h"
#include "verushash_core.h"

// The hashers keep an alignas(32) buffer, so they are placed in aligned memory.
static CVerusHashV2 *create_hasher(int solutionVersion)
{
    void *mem = NULL;
    if (posix_memalign(&mem, alignof(CVerusHashV2), sizeof(CVerusHashV2)) != 0 || mem == NULL)
    {
        fprintf(stderr, "failed to allocate VerusHash hasher\n");
        abort();
    }
    return new (mem) CVerusHashV2(solutionVersion);
}

// VerusHash keeps its key in thread local storage, so every thread needs hashers of its own.
struct Hashers
{
    CVerusHashV2 *vh2 = NULL, *vh2b1 = NULL, *vh2b2 = NULL, *vh2b3 = NULL;

    Hashers()
    {
        static std::once_flag once;
        std::call_once(once, []() {
            CVerusHash::init();
            CVerusHashV2::init();
        });
        vh2 = create_hasher(SOLUTION_VERUSHHASH_V2);
        vh2b1 = create_hasher(SOLUTION_VERUSHHASH_V2_1);
        vh2b2 = create_hasher(SOLUTION_VERUSHHASH_V2_2);
        vh2b3 = create_hasher(SOLUTION_VERUSHHASH_V2_3);
        // the key descriptor is raw aligned storage; a garbage seed could skip the first key generation
        verusclhash_descr *desc = vh2->vclh.gethasherdescription();
        if (desc)
            desc->seed.SetNull();
    }

    ~Hashers()
    {
        for (CVerusHashV2 *vh : {vh2, vh2b1, vh2b2, vh2b3})
        {
            vh->~CVerusHashV2();
            free(vh);
        }
    }
};

static CVerusHashV2 &hasher(int solutionVersion)
{
    static thread_local Hashers h;
    if (solutionVersion >= SOLUTION_VERUSHHASH_V2_3) return *h.vh2b3;
    if (solutionVersion >= SOLUTION_VERUSHHASH_V2_2) return *h.vh2b2;
    if (solutionVersion >= SOLUTION_VERUSHHASH_V2_1) return *h.vh2b1;
    return *h.vh2;
}

static void finalize2b(int solutionVersion, unsigned char *out, const unsigned char *in, size_t len)
{
    CVerusHashV2 &vh = hasher(solutionVersion);
    vh.Reset();
    vh.Write(in, len);
    vh.Finalize2b(out);
}

void verushash_v1(unsigned char *out, const unsigned char *in, size_t len)
{
    hasher(SOLUTION_VERUSHHASH_V2); // makes sure the haraka constants are loaded
    verus_hash(out, in, len);
}

void verushash_v2(unsigned char *out, const unsigned char *in, size_t len)
{
    CVerusHashV2 &vh = hasher(SOLUTION_VERUSHHASH_V2);
    vh.Reset();
    vh.Write(in, len);
    vh.Finalize(out);
}

void verushash_v2b(unsigned char *out, const unsigned char *in, size_t len)
{
    finalize2b(SOLUTION_VERUSHHASH_V2, out, in, len);
}

void verushash_v2b1(unsigned char *out, const unsigned char *in, size_t len)
{
    finalize2b(SOLUTION_VERUSHHASH_V2_1, out, in, len);
}

void verushash_v2b3(unsigned char *out, const unsigned char *in, size_t len)
{
    finalize2b(SOLUTION_VERUSHHASH_V2_3, out, in, len);
}

static const unsigned char BLAKE2Bpersonal[16] = { 'V','e','r','u','s','D','e','f','a','u','l','t','H','a','s','h' };

// block header layout
static const size_t HDR_PREVBLOCK   = 4;
static const size_t HDR_MERKLEROOT  = 4 + 32;
static const size_t HDR_SAPLINGROOT = 4 + 32 + 32;
static const size_t HDR_BITS        = 4 + 32 + 32 + 32 + 4;
static const size_t HDR_NONCE       = 4 + 32 + 32 + 32 + 4 + 4;
static const size_t HDR_SIZE        = 140;
static const size_t SOLN_OFFSET     = HDR_SIZE + 3;               // skip the compact size prefix of the solution
static const size_t SOLN_HEADER_SIZE = 4 + 1 + 1 + 2 + 32 + 32;   // version, descr, numPBaaS, extraSpace, hashPrevMMRRoot, hashBlockMMRRoot
static const size_t SOLN_PBAAS_CID_SIZE = 20;                     // hash160
static const size_t SOLN_PBAAS_PREHASH_SIZE = 32;                 // blake2b of the pre header

void verushash_v2b2(unsigned char *out, const unsigned char *in, size_t len)
{
    // work on a copy, non-canonical data may have to be cleared before hashing
    std::vector<unsigned char> copy(in, in + len);
    unsigned char *buff = copy.data();
    int solutionVersion = SOLUTION_VERUSHHASH_V2_2;

    if (len >= SOLN_OFFSET + 4)
    {
        unsigned char *solution = buff + SOLN_OFFSET;
        uint32_t sol_ver = (uint32_t)solution[0] | ((uint32_t)solution[1] << 8) |
                           ((uint32_t)solution[2] << 16) | ((uint32_t)solution[3] << 24);

        // version 9 and above is VerusHash 2.3
        if (sol_ver >= SOLUTION_VERUSHHASH_V2_3)
            solutionVersion = SOLUTION_VERUSHHASH_V2_3;

        // detect pbaas, validate and clear non-canonical data if needed
        if (sol_ver > 6 && len >= SOLN_OFFSET + SOLN_HEADER_SIZE + SOLN_PBAAS_CID_SIZE + SOLN_PBAAS_PREHASH_SIZE &&
            solution[5] > 0)
        {
            unsigned char preHeader[32 + 32 + 32 + 32 + 4 + 32 + 32] = { 0, };

            // copy non-canonical items from block header
            memcpy(&preHeader[0], buff + HDR_PREVBLOCK, 32);     // hashPrevBlock
            memcpy(&preHeader[32], buff + HDR_MERKLEROOT, 32);   // hashMerkleRoot
            memcpy(&preHeader[64], buff + HDR_SAPLINGROOT, 32);  // hashFinalSaplingRoot
            memcpy(&preHeader[96], buff + HDR_NONCE, 32);        // nNonce (if nonce changes must update preHeaderHash in solution)
            memcpy(&preHeader[128], buff + HDR_BITS, 4);         // nBits
            memcpy(&preHeader[132], solution + 8, 32 + 32);      // hashPrevMMRRoot, hashBlockMMRRoot

            // if the data has already been cleared of non-canonical data, just continue along
            bool cleared = true;
            for (size_t i = 0; i < sizeof(preHeader); i++)
            {
                if (preHeader[i] != 0) { cleared = false; break; }
            }

            if (!cleared)
            {
                // detect merged mining by looking for preHeaderHash (blake2b) in first pbaas chain definition
                unsigned char preHeaderHash[32];
                bool matched = false;
                if (verus_blake2b(preHeaderHash, sizeof(preHeaderHash), preHeader, sizeof(preHeader), BLAKE2Bpersonal) == 0)
                {
                    matched = memcmp(preHeaderHash,
                                     solution + SOLN_HEADER_SIZE + SOLN_PBAAS_CID_SIZE,
                                     SOLN_PBAAS_PREHASH_SIZE) == 0;
                }

                if (matched)
                {
                    // clear non-canonical data for pbaas merge mining
                    memset(buff + HDR_PREVBLOCK, 0, 32 + 32 + 32);  // hashPrevBlock, hashMerkleRoot, hashFinalSaplingRoot
                    memset(buff + HDR_BITS, 0, 4);                  // nBits
                    memset(buff + HDR_NONCE, 0, 32);                // nNonce
                    memset(solution + 8, 0, 32 + 32);               // hashPrevMMRRoot, hashBlockMMRRoot
                }
                else
                {
                    // invalid share, pbaas activated must be pbaas mining capatible
                    memset(out, 0xff, 32);
                    return;
                }
            }
        }
    }

    finalize2b(solutionVersion, out, buff, len);
}

// sizes from the daemon's primitives/solutiondata.h
static const size_t SOLN_DESCRIPTOR_SIZE = 4 + 1 + 1 + 2 + 32 + 32;           // CPBaaSSolutionDescriptor
static const size_t SOLN_PBAAS_HEADER_SIZE = SOLN_PBAAS_CID_SIZE + SOLN_PBAAS_PREHASH_SIZE; // CPBaaSBlockHeader
static const uint32_t ACTIVATE_PBAAS_HEADER = 5;                              // CActivationHeight::SOLUTION_VERUSV5_1

// CConstVerusSolutionVector::IsDescriptorValid
static bool descriptor_valid(const unsigned char *solution, size_t solutionSize)
{
    if (solutionSize < SOLN_DESCRIPTOR_SIZE || solutionSize > 0xffff)
        return false;
    // the trailing partial 32 byte chunk is reserved for the VerusHash scratch pad
    const size_t reservedTail = ((HDR_SIZE) + (solutionSize < 253 ? 1 : 3) + solutionSize) % 32;
    if (reservedTail < 1 || reservedTail > 16)
        return false;
    const size_t headerBytes = (size_t)solution[5] * SOLN_PBAAS_HEADER_SIZE;
    if (SOLN_DESCRIPTOR_SIZE + headerBytes + reservedTail > solutionSize)
        return false;
    const size_t extraDataSize = (size_t)solution[6] | ((size_t)solution[7] << 8);
    return extraDataSize <= solutionSize - (reservedTail + headerBytes + SOLN_DESCRIPTOR_SIZE);
}

void verushash_block(unsigned char *out, const unsigned char *in, size_t len)
{
    // a VERUS_V2 header is the 140 byte header, a compact size and the solution
    size_t prefix = 0, solutionSize = 0;
    if (len > HDR_SIZE)
    {
        const unsigned char c = in[HDR_SIZE];
        if (c < 253) { prefix = 1; solutionSize = c; }
        else if (c == 253 && len >= HDR_SIZE + 3) { prefix = 3; solutionSize = in[HDR_SIZE + 1] | ((size_t)in[HDR_SIZE + 2] << 8); }
    }
    if (!prefix || HDR_SIZE + prefix + solutionSize > len || solutionSize < 4)
    {
        finalize2b(SOLUTION_VERUSHHASH_V2, out, in, len);
        return;
    }

    std::vector<unsigned char> copy(in, in + len);
    unsigned char *buff = copy.data();
    unsigned char *solution = buff + HDR_SIZE + prefix;
    const uint32_t sol_ver = (uint32_t)solution[0] | ((uint32_t)solution[1] << 8) |
                             ((uint32_t)solution[2] << 16) | ((uint32_t)solution[3] << 24);

    // CheckNonCanonicalData: some PBaaS header of the solution must carry the hash of this
    // header's pre-header. GetPBaaSHeader finds the first header of a chain, so only the first
    // header of each chain counts.
    bool matched = false;
    if (sol_ver >= ACTIVATE_PBAAS_HEADER && descriptor_valid(solution, solutionSize))
    {
        unsigned char preHeader[32 + 32 + 32 + 32 + 4 + 32 + 32];
        memcpy(&preHeader[0], buff + HDR_PREVBLOCK, 32);     // hashPrevBlock
        memcpy(&preHeader[32], buff + HDR_MERKLEROOT, 32);   // hashMerkleRoot
        memcpy(&preHeader[64], buff + HDR_SAPLINGROOT, 32);  // hashFinalSaplingRoot
        memcpy(&preHeader[96], buff + HDR_NONCE, 32);        // nNonce
        memcpy(&preHeader[128], buff + HDR_BITS, 4);         // nBits
        memcpy(&preHeader[132], solution + 8, 32 + 32);      // hashPrevMMRRoot, hashBlockMMRRoot

        unsigned char preHeaderHash[32];
        if (verus_blake2b(preHeaderHash, sizeof(preHeaderHash), preHeader, sizeof(preHeader), BLAKE2Bpersonal) == 0)
        {
            const unsigned char *headers = solution + SOLN_DESCRIPTOR_SIZE;
            const int numHeaders = solution[5];
            for (int i = 0; i < numHeaders && !matched; i++)
            {
                const unsigned char *header = headers + i * SOLN_PBAAS_HEADER_SIZE;
                bool first = true;
                for (int j = 0; j < i && first; j++)
                    first = memcmp(headers + j * SOLN_PBAAS_HEADER_SIZE, header, SOLN_PBAAS_CID_SIZE) != 0;
                matched = first && memcmp(header + SOLN_PBAAS_CID_SIZE, preHeaderHash, SOLN_PBAAS_PREHASH_SIZE) == 0;
            }
        }
    }

    if (matched)
    {
        // ClearNonCanonicalData
        memset(buff + HDR_PREVBLOCK, 0, 32 + 32 + 32);  // hashPrevBlock, hashMerkleRoot, hashFinalSaplingRoot
        memset(buff + HDR_BITS, 0, 4);                  // nBits
        memset(buff + HDR_NONCE, 0, 32);                // nNonce
        memset(solution + 8, 0, 32 + 32);               // hashPrevMMRRoot, hashBlockMMRRoot
    }

    finalize2b((int)(sol_ver > 0x7fffffff ? 0x7fffffff : sol_ver), out, buff, len);
}
