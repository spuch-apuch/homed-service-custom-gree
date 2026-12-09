#include <string.h>
#include "aes.h"

static const uint8_t sboxTable[256] =
{
    0x63, 0x7C, 0x77, 0x7B, 0xF2, 0x6B, 0x6F, 0xC5, 0x30, 0x01, 0x67, 0x2B, 0xFE, 0xD7, 0xAB, 0x76,
    0xCA, 0x82, 0xC9, 0x7D, 0xFA, 0x59, 0x47, 0xF0, 0xAD, 0xD4, 0xA2, 0xAF, 0x9C, 0xA4, 0x72, 0xC0,
    0xB7, 0xFD, 0x93, 0x26, 0x36, 0x3F, 0xF7, 0xCC, 0x34, 0xA5, 0xE5, 0xF1, 0x71, 0xD8, 0x31, 0x15,
    0x04, 0xC7, 0x23, 0xC3, 0x18, 0x96, 0x05, 0x9A, 0x07, 0x12, 0x80, 0xE2, 0xEB, 0x27, 0xB2, 0x75,
    0x09, 0x83, 0x2C, 0x1A, 0x1B, 0x6E, 0x5A, 0xA0, 0x52, 0x3B, 0xD6, 0xB3, 0x29, 0xE3, 0x2F, 0x84,
    0x53, 0xD1, 0x00, 0xED, 0x20, 0xFC, 0xB1, 0x5B, 0x6A, 0xCB, 0xBE, 0x39, 0x4A, 0x4C, 0x58, 0xCF,
    0xD0, 0xEF, 0xAA, 0xFB, 0x43, 0x4D, 0x33, 0x85, 0x45, 0xF9, 0x02, 0x7F, 0x50, 0x3C, 0x9F, 0xA8,
    0x51, 0xA3, 0x40, 0x8F, 0x92, 0x9D, 0x38, 0xF5, 0xBC, 0xB6, 0xDA, 0x21, 0x10, 0xFF, 0xF3, 0xD2,
    0xCD, 0x0C, 0x13, 0xEC, 0x5F, 0x97, 0x44, 0x17, 0xC4, 0xA7, 0x7E, 0x3D, 0x64, 0x5D, 0x19, 0x73,
    0x60, 0x81, 0x4F, 0xDC, 0x22, 0x2A, 0x90, 0x88, 0x46, 0xEE, 0xB8, 0x14, 0xDE, 0x5E, 0x0B, 0xDB,
    0xE0, 0x32, 0x3A, 0x0A, 0x49, 0x06, 0x24, 0x5C, 0xC2, 0xD3, 0xAC, 0x62, 0x91, 0x95, 0xE4, 0x79,
    0xE7, 0xC8, 0x37, 0x6D, 0x8D, 0xD5, 0x4E, 0xA9, 0x6C, 0x56, 0xF4, 0xEA, 0x65, 0x7A, 0xAE, 0x08,
    0xBA, 0x78, 0x25, 0x2E, 0x1C, 0xA6, 0xB4, 0xC6, 0xE8, 0xDD, 0x74, 0x1F, 0x4B, 0xBD, 0x8B, 0x8A,
    0x70, 0x3E, 0xB5, 0x66, 0x48, 0x03, 0xF6, 0x0E, 0x61, 0x35, 0x57, 0xB9, 0x86, 0xC1, 0x1D, 0x9E,
    0xE1, 0xF8, 0x98, 0x11, 0x69, 0xD9, 0x8E, 0x94, 0x9B, 0x1E, 0x87, 0xE9, 0xCE, 0x55, 0x28, 0xDF,
    0x8C, 0xA1, 0x89, 0x0D, 0xBF, 0xE6, 0x42, 0x68, 0x41, 0x99, 0x2D, 0x0F, 0xB0, 0x54, 0xBB, 0x16
};

static const uint8_t sboxTableInverse[256] =
{
    0x52, 0x09, 0x6A, 0xD5, 0x30, 0x36, 0xA5, 0x38, 0xBF, 0x40, 0xA3, 0x9E, 0x81, 0xF3, 0xD7, 0xFB,
    0x7C, 0xE3, 0x39, 0x82, 0x9B, 0x2F, 0xFF, 0x87, 0x34, 0x8E, 0x43, 0x44, 0xC4, 0xDE, 0xE9, 0xCB,
    0x54, 0x7B, 0x94, 0x32, 0xA6, 0xC2, 0x23, 0x3D, 0xEE, 0x4C, 0x95, 0x0B, 0x42, 0xFA, 0xC3, 0x4E,
    0x08, 0x2E, 0xA1, 0x66, 0x28, 0xD9, 0x24, 0xB2, 0x76, 0x5B, 0xA2, 0x49, 0x6D, 0x8B, 0xD1, 0x25,
    0x72, 0xF8, 0xF6, 0x64, 0x86, 0x68, 0x98, 0x16, 0xD4, 0xA4, 0x5C, 0xCC, 0x5D, 0x65, 0xB6, 0x92,
    0x6C, 0x70, 0x48, 0x50, 0xFD, 0xED, 0xB9, 0xDA, 0x5E, 0x15, 0x46, 0x57, 0xA7, 0x8D, 0x9D, 0x84,
    0x90, 0xD8, 0xAB, 0x00, 0x8C, 0xBC, 0xD3, 0x0A, 0xF7, 0xE4, 0x58, 0x05, 0xB8, 0xB3, 0x45, 0x06,
    0xD0, 0x2C, 0x1E, 0x8F, 0xCA, 0x3F, 0x0F, 0x02, 0xC1, 0xAF, 0xBD, 0x03, 0x01, 0x13, 0x8A, 0x6B,
    0x3A, 0x91, 0x11, 0x41, 0x4F, 0x67, 0xDC, 0xEA, 0x97, 0xF2, 0xCF, 0xCE, 0xF0, 0xB4, 0xE6, 0x73,
    0x96, 0xAC, 0x74, 0x22, 0xE7, 0xAD, 0x35, 0x85, 0xE2, 0xF9, 0x37, 0xE8, 0x1C, 0x75, 0xDF, 0x6E,
    0x47, 0xF1, 0x1A, 0x71, 0x1D, 0x29, 0xC5, 0x89, 0x6F, 0xB7, 0x62, 0x0E, 0xAA, 0x18, 0xBE, 0x1B,
    0xFC, 0x56, 0x3E, 0x4B, 0xC6, 0xD2, 0x79, 0x20, 0x9A, 0xDB, 0xC0, 0xFE, 0x78, 0xCD, 0x5A, 0xF4,
    0x1F, 0xDD, 0xA8, 0x33, 0x88, 0x07, 0xC7, 0x31, 0xB1, 0x12, 0x10, 0x59, 0x27, 0x80, 0xEC, 0x5F,
    0x60, 0x51, 0x7F, 0xA9, 0x19, 0xB5, 0x4A, 0x0D, 0x2D, 0xE5, 0x7A, 0x9F, 0x93, 0xC9, 0x9C, 0xEF,
    0xA0, 0xE0, 0x3B, 0x4D, 0xAE, 0x2A, 0xF5, 0xB0, 0xC8, 0xEB, 0xBB, 0x3C, 0x83, 0x53, 0x99, 0x61,
    0x17, 0x2B, 0x04, 0x7E, 0xBA, 0x77, 0xD6, 0x26, 0xE1, 0x69, 0x14, 0x63, 0x55, 0x21, 0x0C, 0x7D
};

static const uint8_t roundConstants[11] =
{
    0x00, 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80, 0x1B, 0x36
};

static uint8_t multiply(uint8_t x, uint8_t y)
{
    uint8_t result = 0;

    while (y)
    {
        if (y & 0x01)
            result ^= x;

        x = (x << 1) ^ (x & 0x80 ? 0x1B : 0x00);
        y >>= 1;
    }

    return result;
}

Aes::Aes(const uint8_t *key)
{
    uint8_t index = AES_KEY_LENGTH;

    memcpy(m_roundKey, key, AES_KEY_LENGTH);

    while (index < AES_ROUND_KEY_LENGTH)
    {
        uint8_t temp[4];

        memcpy(temp, m_roundKey + index - 4, 4);

        if (index % AES_KEY_LENGTH == 0)
        {
            uint8_t first = temp[0];

            temp[0] = static_cast <uint8_t> (sboxTable[temp[1]] ^ roundConstants[index / AES_KEY_LENGTH]);
            temp[1] = sboxTable[temp[2]];
            temp[2] = sboxTable[temp[3]];
            temp[3] = sboxTable[first];
        }

        for (uint8_t i = 0; i < 4; i++)
            m_roundKey[index + i] = static_cast <uint8_t> (m_roundKey[index + i - AES_KEY_LENGTH] ^ temp[i]);

        index += 4;
    }
}

static void addRoundKey(uint8_t *state, const uint8_t *roundKey)
{
    for (uint8_t i = 0; i < AES_BLOCK_LENGTH; i++)
        state[i] ^= roundKey[i];
}

static void subBytes(uint8_t *state, const uint8_t *table)
{
    for (uint8_t i = 0; i < AES_BLOCK_LENGTH; i++)
        state[i] = table[state[i]];
}

static void shiftRows(uint8_t *state)
{
    uint8_t temp;

    temp = state[1];
    state[1] = state[5];
    state[5] = state[9];
    state[9] = state[13];
    state[13] = temp;

    temp = state[2];
    state[2] = state[10];
    state[10] = temp;
    temp = state[6];
    state[6] = state[14];
    state[14] = temp;

    temp = state[15];
    state[15] = state[11];
    state[11] = state[7];
    state[7] = state[3];
    state[3] = temp;
}

static void shiftRowsInverse(uint8_t *state)
{
    uint8_t temp;

    temp = state[13];
    state[13] = state[9];
    state[9] = state[5];
    state[5] = state[1];
    state[1] = temp;

    temp = state[2];
    state[2] = state[10];
    state[10] = temp;
    temp = state[6];
    state[6] = state[14];
    state[14] = temp;

    temp = state[3];
    state[3] = state[7];
    state[7] = state[11];
    state[11] = state[15];
    state[15] = temp;
}

static void mixColumns(uint8_t *state)
{
    for (uint8_t i = 0; i < 4; i++)
    {
        uint8_t *column = state + i * 4;
        uint8_t a = column[0], b = column[1], c = column[2], d = column[3];

        column[0] = static_cast <uint8_t> (multiply(a, 2) ^ multiply(b, 3) ^ c ^ d);
        column[1] = static_cast <uint8_t> (a ^ multiply(b, 2) ^ multiply(c, 3) ^ d);
        column[2] = static_cast <uint8_t> (a ^ b ^ multiply(c, 2) ^ multiply(d, 3));
        column[3] = static_cast <uint8_t> (multiply(a, 3) ^ b ^ c ^ multiply(d, 2));
    }
}

static void mixColumnsInverse(uint8_t *state)
{
    for (uint8_t i = 0; i < 4; i++)
    {
        uint8_t *column = state + i * 4;
        uint8_t a = column[0], b = column[1], c = column[2], d = column[3];

        column[0] = static_cast <uint8_t> (multiply(a, 14) ^ multiply(b, 11) ^ multiply(c, 13) ^ multiply(d, 9));
        column[1] = static_cast <uint8_t> (multiply(a, 9) ^ multiply(b, 14) ^ multiply(c, 11) ^ multiply(d, 13));
        column[2] = static_cast <uint8_t> (multiply(a, 13) ^ multiply(b, 9) ^ multiply(c, 14) ^ multiply(d, 11));
        column[3] = static_cast <uint8_t> (multiply(a, 11) ^ multiply(b, 13) ^ multiply(c, 9) ^ multiply(d, 14));
    }
}

void Aes::encryptBlock(uint8_t *block)
{
    addRoundKey(block, m_roundKey);

    for (uint8_t round = 1; round <= 9; round++)
    {
        subBytes(block, sboxTable);
        shiftRows(block);
        mixColumns(block);
        addRoundKey(block, m_roundKey + round * AES_BLOCK_LENGTH);
    }

    subBytes(block, sboxTable);
    shiftRows(block);
    addRoundKey(block, m_roundKey + 10 * AES_BLOCK_LENGTH);
}

void Aes::decryptBlock(uint8_t *block)
{
    addRoundKey(block, m_roundKey + 10 * AES_BLOCK_LENGTH);

    for (uint8_t round = 9; round >= 1; round--)
    {
        shiftRowsInverse(block);
        subBytes(block, sboxTableInverse);
        addRoundKey(block, m_roundKey + round * AES_BLOCK_LENGTH);
        mixColumnsInverse(block);
    }

    shiftRowsInverse(block);
    subBytes(block, sboxTableInverse);
    addRoundKey(block, m_roundKey);
}

static const uint8_t gcmNonce[12] = {0x54, 0x40, 0x78, 0x44, 0x49, 0x67, 0x5A, 0x51, 0x6C, 0x5E, 0x63, 0x13};

static void incrementCounter(uint8_t *counter)
{
    for (int i = 15; i >= 12; i--)
    {
        if (++counter[i])
            break;
    }
}

static void ghashMultiply(uint8_t *x, const uint8_t *y)
{
    uint8_t z[16] = {0}, v[16];

    memcpy(v, y, sizeof(v));

    for (int i = 0; i < 128; i++)
    {
        bool lsb;

        if (x[i / 8] & (0x80 >> (i % 8)))
        {
            for (int j = 0; j < 16; j++)
                z[j] ^= v[j];
        }

        lsb = v[15] & 0x01;

        for (int j = 15; j >= 0; j--)
            v[j] = static_cast <uint8_t> ((v[j] >> 1) | (j ? v[j - 1] << 7 : 0));

        if (lsb)
            v[0] ^= 0xE1;
    }

    memcpy(x, z, sizeof(z));
}

static void ghashSegment(const uint8_t *H, const uint8_t *data, int length, uint8_t *y)
{
    for (int offset = 0; offset < length; offset += 16)
    {
        uint8_t block[16] = {0};

        memcpy(block, data + offset, static_cast <size_t> (length - offset < 16 ? length - offset : 16));

        for (int i = 0; i < 16; i++)
            y[i] ^= block[i];

        ghashMultiply(y, H);
    }
}

void Aes::gcmTag(const uint8_t *H, const uint8_t *aad, int aadLength, const uint8_t *data, int length, uint8_t *tag)
{
    uint8_t y[16] = {0}, block[16], lengths[16] = {0};
    uint64_t aadBits = static_cast <uint64_t> (aadLength) * 8, bits = static_cast <uint64_t> (length) * 8;

    ghashSegment(H, aad, aadLength, y);
    ghashSegment(H, data, length, y);

    for (int i = 0; i < 8; i++)
    {
        lengths[i] = static_cast <uint8_t> (aadBits >> (56 - i * 8));
        lengths[8 + i] = static_cast <uint8_t> (bits >> (56 - i * 8));
    }

    for (int i = 0; i < 16; i++)
        y[i] ^= lengths[i];

    ghashMultiply(y, H);
    memcpy(tag, y, sizeof(y));

    memcpy(block, gcmNonce, sizeof(gcmNonce));
    memset(block + sizeof(gcmNonce), 0, 3);
    block[15] = 0x01;

    encryptBlock(block);

    for (int i = 0; i < 16; i++)
        tag[i] ^= block[i];
}

void Aes::encryptCtr(uint8_t *data, int length)
{
    uint8_t counter[16];

    memcpy(counter, gcmNonce, sizeof(gcmNonce));
    memset(counter + sizeof(gcmNonce), 0, 3);
    counter[15] = 0x01;

    for (int offset = 0; offset < length; offset += 16)
    {
        uint8_t stream[16];
        int size = length - offset < 16 ? length - offset : 16;

        incrementCounter(counter);
        memcpy(stream, counter, sizeof(stream));
        encryptBlock(stream);

        for (int i = 0; i < size; i++)
            data[offset + i] ^= stream[i];
    }
}

void Aes::encryptGcm(uint8_t *data, int length, const uint8_t *aad, int aadLength, uint8_t *tag)
{
    uint8_t H[16] = {0};

    encryptBlock(H);
    encryptCtr(data, length);
    gcmTag(H, aad, aadLength, data, length, tag);
}

bool Aes::decryptGcm(uint8_t *data, int length, const uint8_t *aad, int aadLength, const uint8_t *tag)
{
    uint8_t H[16] = {0}, check[16];

    encryptBlock(H);
    gcmTag(H, aad, aadLength, data, length, check);

    if (memcmp(check, tag, sizeof(check)))
        return false;

    encryptCtr(data, length);
    return true;
}
