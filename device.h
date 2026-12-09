#ifndef DEVICE_H
#define DEVICE_H

#define RESET_TIMEOUT               10000
#define STATUS_INTERVAL             30000
#define UNAVAILABLE_TIMEOUT         90000

#define GREE_PORT                   7000
#define TEMPERATURE_OFFSET          40

#include "cipher.h"
#include <QHostAddress>
#include <QJsonArray>
#include <QJsonObject>
#include <QTimer>
#include <QUdpSocket>

enum class Availability
{
    Unknown,
    Online,
    Offline
};

class DeviceObject;
typedef QSharedPointer <DeviceObject> Device;

class DeviceObject : public QObject
{
    Q_OBJECT

public:

    DeviceObject(const QString &address, const QString &key, const QString &id, bool debug);

    inline QString id(void) { return m_id; }
    inline QString name(void) { return m_data.value("name").toString(m_id); }
    inline bool ready(void) { return m_ready; }

    inline bool published(void) { return m_published; }
    inline void setPublished(bool value) { m_published = value; }

    inline Availability availability(void) { return m_availability; }
    inline QJsonArray exposes(void) { return m_exposes; }
    inline QJsonObject options(void) { return m_options; }

    inline QJsonObject data(void) { return m_data; }
    inline void setData(const QJsonObject &value) { m_data = value; }

    inline QMap <QString, QVariant> properties(void) { return m_properties; }

    void init(void);
    void action(const QString &name, const QVariant &data);

private:

    QString m_id;
    bool m_debug;

    QUdpSocket *m_socket;
    QTimer *m_resetTimer, *m_updateTimer;

    QHostAddress m_address;
    QString m_mac;
    Cipher m_cipher;

    bool m_bound, m_ready, m_published;
    bool m_version4, m_checkedTemperature;
    qint64 m_lastSeen, m_lastSent;

    Availability m_availability;

    QJsonArray m_exposes;
    QJsonObject m_options, m_data;

    QList <QString> m_cols;
    QMap <QString, QVariant> m_raw, m_properties;

    void updateAvailability(Availability availability);
    void updateExposes(void);
    void setVersion(bool v2);

    inline double sensorTemperature(double value) { return m_version4 ? value : value - TEMPERATURE_OFFSET; }

    void sendScan(void);
    void sendBind(void);
    void sendPack(const QJsonObject &pack, bool bind = false);
    void sendCommand(const QMap <QString, int> &props);
    void requestStatus(void);

    void parseProperties(const QMap <QString, QVariant> &data);
    void parseDatagram(const QByteArray &datagram, const QHostAddress &address);
    void discovered(const QString &mac);

private slots:

    void readyRead(void);
    void reset(void);
    void update(void);

signals:

    void deviceUpdated(void);
    void availabilityUpdated(void);
    void propertiesUpdated(void);

};

inline QDebug operator << (QDebug debug, DeviceObject *device) { return debug << "device" << device->id(); }

#endif
