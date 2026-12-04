#pragma once
// crypto/common.h includes <sodium.h> for init_and_check_sodium(), an inline function the hasher
// never calls. Declaring what it names is enough, so the module does not need libsodium.
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
#define crypto_sign_PUBLICKEYBYTES 32U
#define crypto_sign_SECRETKEYBYTES 64U
#define crypto_sign_BYTES 64U
int sodium_init(void);
int crypto_sign_keypair(unsigned char *pk, unsigned char *sk);
int crypto_sign_detached(unsigned char *sig, unsigned long long *siglen_p, const unsigned char *m,
                         unsigned long long mlen, const unsigned char *sk);
int crypto_sign_verify_detached(const unsigned char *sig, const unsigned char *m, unsigned long long mlen,
                                const unsigned char *pk);
#ifdef __cplusplus
}
#endif
