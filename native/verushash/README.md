# verushash module

The VerusHash code in `crypto/` is copied unchanged from
[VerusCoin/verushash-node](https://github.com/VerusCoin/verushash-node) at commit
`93d6775bd28b` (VerusHash 2.3 for solution version 9), whose files match the Verus daemon v1.3.0
(`src/crypto`), except that `verus_clhash_portable.cpp` leaves out the daemon's block miner.
`crypto/sse2neon.h` is the one from the Verus daemon v1.3.0 and only used on ARM.

Only the portable code path is built (no `ENABLE_VERUS_ISA`), so hashes are the same on every
x86 and ARM CPU. The code needs `-fno-strict-aliasing`: without it the compiler produces wrong hashes.

`verushash_core.cpp` holds the entry points, `addon.cc` the Node-API binding, `blake2b.c` the
BLAKE2b used for PBaaS merge mining headers, and `shims/` stands in for headers of the daemon's
build that the hasher does not need (boost, libsodium).
