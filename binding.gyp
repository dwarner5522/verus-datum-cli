{
    "targets": [
        {
            "target_name": "verushash",
            "sources": [
                "native/verushash/addon.cc",
                "native/verushash/verushash_core.cpp",
                "native/verushash/crypto/verus_hash.cpp",
                "native/verushash/crypto/verus_clhash_portable.cpp",
                "native/verushash/crypto/haraka_portable.c",
                "native/verushash/crypto/uint256.cpp",
                "native/verushash/crypto/utilstrencodings.cpp",
                "native/verushash/blake2b.c"
            ],
            "include_dirs": [
                "native/verushash",
                "native/verushash/crypto",
                "native/verushash/shims"
            ],
            "defines": [
                "NAPI_VERSION=3"
            ],
            "cflags": [
                "-O2",
                "-fno-strict-aliasing",
                "-fexceptions",
                "-w"
            ],
            "cflags_cc": [
                "-std=c++17",
                "-O2",
                "-fno-strict-aliasing",
                "-fexceptions",
                "-w"
            ],
            "cflags!": ["-fno-exceptions"],
            "cflags_cc!": ["-fno-exceptions"],
            "xcode_settings": {
                "GCC_ENABLE_CPP_EXCEPTIONS": "YES",
                "OTHER_CFLAGS": ["-O2", "-fno-strict-aliasing"],
                "OTHER_CPLUSPLUSFLAGS": ["-std=c++17", "-O2", "-fno-strict-aliasing"]
            }
        }
    ]
}
