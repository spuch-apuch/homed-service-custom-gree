#include "aes.h"
#include "cipher.h"

static const QByteArray gcmAad = "qualcomm-test";

Cipher::Cipher(void) : m_version(Version::V1), m_key(GENERIC_KEY_V1)
{

}

void Cipher::setKey(const QByteArray &key)
{
    m_key = key;
}

void Cipher::setVersion(Version version)
{
    m_version = version;
    m_key = version == Version::V1 ? QByteArray(GENERIC_KEY_V1) : QByteArray(GENERIC_KEY_V2);
}

QByteArray Cipher::encrypt(const QByteArray &data, QByteArray &tag)
{
    Aes aes(reinterpret_cast <const uint8_t*> (m_key.constData()));
    QByteArray buffer = data;

    tag.clear();

    if (m_version == Version::V1)
    {
        quint8 padding = static_cast <quint8> (AES_BLOCK_LENGTH - buffer.length() % AES_BLOCK_LENGTH);

        buffer.append(padding, static_cast <char> (padding));

        for (int i = 0; i < buffer.length(); i += AES_BLOCK_LENGTH)
            aes.encryptBlock(reinterpret_cast <uint8_t*> (buffer.data()) + i);

        return buffer.toBase64();
    }

    uint8_t gcmTag[16];

    aes.encryptGcm(reinterpret_cast <uint8_t*> (buffer.data()), buffer.length(), reinterpret_cast <const uint8_t*> (gcmAad.constData()), gcmAad.length(), gcmTag);
    tag = QByteArray(reinterpret_cast <char*> (gcmTag), sizeof(gcmTag)).toBase64();

    return buffer.toBase64();
}

QByteArray Cipher::decrypt(const QByteArray &data, const QByteArray &tag)
{
    Aes aes(reinterpret_cast <const uint8_t*> (m_key.constData()));
    QByteArray buffer = QByteArray::fromBase64(data);
    int index;

    if (m_version == Version::V1)
    {
        if (buffer.isEmpty() || buffer.length() % AES_BLOCK_LENGTH)
            return QByteArray();

        for (int i = 0; i < buffer.length(); i += AES_BLOCK_LENGTH)
            aes.decryptBlock(reinterpret_cast <uint8_t*> (buffer.data()) + i);
    }
    else
    {
        QByteArray gcmTag = QByteArray::fromBase64(tag);

        if (buffer.isEmpty() || gcmTag.length() != 16 || !aes.decryptGcm(reinterpret_cast <uint8_t*> (buffer.data()), buffer.length(), reinterpret_cast <const uint8_t*> (gcmAad.constData()), gcmAad.length(), reinterpret_cast <const uint8_t*> (gcmTag.constData())))
            return QByteArray();
    }

    index = buffer.lastIndexOf('}');
    return index >= 0 ? buffer.left(index + 1) : buffer;
}
