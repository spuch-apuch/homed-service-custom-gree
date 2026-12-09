#ifndef AES_H
#define AES_H

#define AES_BLOCK_LENGTH      16
#define AES_KEY_LENGTH        16
#define AES_ROUND_KEY_LENGTH  176

#include <stdint.h>

class Aes
{

public:

    Aes(const uint8_t *key);

    void encryptBlock(uint8_t *block);
    void decryptBlock(uint8_t *block);

    void encryptGcm(uint8_t *data, int length, const uint8_t *aad, int aadLength, uint8_t *tag);
    bool decryptGcm(uint8_t *data, int length, const uint8_t *aad, int aadLength, const uint8_t *tag);

private:

    uint8_t m_roundKey[AES_ROUND_KEY_LENGTH];

    void gcmTag(const uint8_t *H, const uint8_t *aad, int aadLength, const uint8_t *data, int length, uint8_t *tag);
    void encryptCtr(uint8_t *data, int length);

};

#endif
