#pragma once
/* ECDSA P-256 (SECP256R1) Public Key for OTA Firmware Signature Verification.
 * The matching private key lives ONLY in GitHub Actions Secret OTA_SIGNING_KEY_PEM.
 */
static const char OTA_ECDSA_PUBKEY_PEM[] =
    "-----BEGIN PUBLIC KEY-----\n"
    "MFkwEwYHKoZIzj0CAQYIKoZIzj0DAQcDQgAE0jPK7E0OzgxwfiCAENekdxpZXTtL\n"
    "BPYMdFYCal+oW0oUT+WrJJBd5HexvDiIOMaPZAwNvLFZrJIjpof2pTuRNA==\n"
    "-----END PUBLIC KEY-----\n";
