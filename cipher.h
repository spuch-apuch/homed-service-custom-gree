#ifndef CIPHER_H
#define CIPHER_H

#define GENERIC_KEY_V1          "a3K8Bx%2r8Y7#xDh"
#define GENERIC_KEY_V2          "{yxAHAY_Lm6pbC/<"

#include <QByteArray>

class Cipher
{

public:

    enum class Version
    {
        V1,
        V2
    };

    Cipher(void);

    void setKey(const QByteArray &key);
    inline QByteArray key(void) { return m_key; }

    inline Version version(void) { return m_version; }
    void setVersion(Version version);

    QByteArray encrypt(const QByteArray &data, QByteArray &tag);
    QByteArray decrypt(const QByteArray &data, const QByteArray &tag);

private:

    Version m_version;
    QByteArray m_key;

};

#endif
