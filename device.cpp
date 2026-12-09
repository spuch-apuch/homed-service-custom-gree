#include <QDateTime>
#include <QJsonDocument>
#include "device.h"
#include "logger.h"

DeviceObject::DeviceObject(const QString &address, const QString &key, const QString &id, bool debug) : QObject(nullptr), m_id(id), m_debug(debug), m_socket(new QUdpSocket(this)), m_resetTimer(new QTimer(this)), m_updateTimer(new QTimer(this)), m_address(QHostAddress(address)), m_bound(false), m_ready(false), m_published(false), m_version4(false), m_checkedTemperature(false), m_lastSeen(0), m_lastSent(0), m_availability(Availability::Unknown)
{
    if (!key.isEmpty())
    {
        m_cipher.setKey(key.toUtf8());
        m_bound = true;
    }

    m_cols = {"Pow", "Mod", "SetTem", "TemSen", "TemRec", "TemUn", "WdSpd", "SwUpDn", "SwingLfRig", "Tur", "Quiet", "Lig", "SwhSlp", "SlpMod", "Health", "Blo", "SvSt", "StHt", "Air", "TemsSenOut", "OutEnvTem", "InEvaTem", "OutEvaTem", "CompressorTem", "CompressorFqy", "FaultDisplay", "hid"};

    connect(m_socket, &QUdpSocket::readyRead, this, &DeviceObject::readyRead);
    connect(m_resetTimer, &QTimer::timeout, this, &DeviceObject::reset);
    connect(m_updateTimer, &QTimer::timeout, this, &DeviceObject::update);

    m_resetTimer->setSingleShot(true);
    m_updateTimer->start(1000);

    updateExposes();
}

void DeviceObject::init(void)
{
    if (m_address.isNull())
    {
        logWarning << this << "has invalid address";
        return;
    }

    if (m_socket->state() != QAbstractSocket::BoundState)
        m_socket->bind();

    if (!m_bound)
        setVersion(false);

    m_mac.clear();
    sendScan();

    logDebug(m_debug) << this << "scan request sent";
    m_resetTimer->start(RESET_TIMEOUT);
}

void DeviceObject::action(const QString &name, const QVariant &data)
{
    QList <QString> actions = {"status", "systemMode", "targetTemperature", "fanMode", "swingMode", "turboMode", "quietMode", "backlight", "sleepMode", "anion", "xfan", "powerSave", "steadyHeat", "freshAir"};
    QMap <QString, int> props;

    logDebug(m_debug) << this << "action:" << name << "value:" << data << "type:" << static_cast <int> (data.type());

    if (!m_bound || m_mac.isEmpty())
        return;

    switch (actions.indexOf(name))
    {
        case 0: // status
        {
            QString value = data.toString().toLower();

            if (value == "toggle")
                props.insert("Pow", m_raw.value("Pow").toInt() ? 0 : 1);
            else
                props.insert("Pow", value == "off" || value == "false" || value == "0" ? 0 : 1);

            break;
        }

        case 1: // systemMode
        {
            QList <QString> list = {"off", "auto", "cool", "dry", "fan", "heat"};
            int value = static_cast <int> (list.indexOf(data.toString()));

            if (value < 0)
                return;

            props.insert("Pow", value ? 1 : 0);

            if (value)
                props.insert("Mod", value - 1);

            break;
        }

        case 2: // targetTemperature
        {
            double value = data.toDouble();

            if (value < 16 || value > 30)
                return;

            props.insert("SetTem", static_cast <int> (value));
            props.insert("TemRec", 0);
            props.insert("TemUn", 0);
            break;
        }

        case 3: // fanMode
        {
            QList <QString> list = {"auto", "min", "low", "medium", "high", "max"};
            int value = static_cast <int> (list.indexOf(data.toString()));

            if (value < 0)
                return;

            props.insert("WdSpd", value);
            break;
        }

        case 4: // swingMode
        {
            QList <QString> list = {"off", "vertical", "horizontal", "both"};
            int value = static_cast <int> (list.indexOf(data.toString()));

            if (value < 0)
                return;

            props.insert("SwUpDn", value == 1 || value == 3 ? 1 : 0);
            props.insert("SwingLfRig", value == 2 || value == 3 ? 1 : 0);
            break;
        }

        case 5: // turboMode
            props.insert("Tur", data.toBool() ? 1 : 0);
            break;

        case 6: // quietMode
            props.insert("Quiet", data.toBool() ? 2 : 0);
            break;

        case 7: // backlight
            props.insert("Lig", data.toBool() ? 1 : 0);
            break;

        case 8: // sleepMode
        {
            int value = data.toBool() ? 1 : 0;

            props.insert("SwhSlp", value);
            props.insert("SlpMod", value);
            break;
        }

        case 9: // anion
            props.insert("Health", data.toBool() ? 1 : 0);
            break;

        case 10: // xfan
            props.insert("Blo", data.toBool() ? 1 : 0);
            break;

        case 11: // powerSave
            props.insert("SvSt", data.toBool() ? 1 : 0);
            break;

        case 12: // steadyHeat
            props.insert("StHt", data.toBool() ? 1 : 0);
            break;

        case 13: // freshAir
            props.insert("Air", data.toBool() ? 1 : 0);
            break;

        default:
            return;
    }

    sendCommand(props);
}

void DeviceObject::updateAvailability(Availability availability)
{
    if (m_availability == availability)
        return;

    m_availability = availability;
    emit availabilityUpdated();
}

void DeviceObject::setVersion(bool v2)
{
    m_cipher.setVersion(v2 ? Cipher::Version::V2 : Cipher::Version::V1);
}

void DeviceObject::updateExposes(void)
{
    m_exposes = {"thermostat", "outdoorTemperature", "indoorCoilTemperature", "outdoorCoilTemperature", "compressorTemperature", "compressorFrequency", "fault", "turboMode", "quietMode", "backlight", "sleepMode", "anion", "xfan", "powerSave", "steadyHeat", "freshAir"};

    m_options.insert("systemMode",        QJsonObject {{"enum", QJsonArray {"off", "auto", "cool", "dry", "fan", "heat"}}});
    m_options.insert("targetTemperature", QJsonObject {{"min", 16}, {"max", 30}, {"step", 1}});
    m_options.insert("fanMode",           QJsonObject {{"enum", QJsonArray {"auto", "min", "low", "medium", "high", "max"}}});
    m_options.insert("swingMode",         QJsonObject {{"enum", QJsonArray {"off", "vertical", "horizontal", "both"}}});
    m_options.insert("outdoorTemperature", QJsonObject {{"type", "sensor"}, {"unit", "°C"}, {"icon", "mdi:home-thermometer-outline"}});
    m_options.insert("indoorCoilTemperature",  QJsonObject {{"type", "sensor"}, {"unit", "°C"}, {"icon", "mdi:thermometer-lines"}});
    m_options.insert("outdoorCoilTemperature", QJsonObject {{"type", "sensor"}, {"unit", "°C"}, {"icon", "mdi:thermometer-lines"}});
    m_options.insert("compressorTemperature",  QJsonObject {{"type", "sensor"}, {"unit", "°C"}, {"icon", "mdi:engine-outline"}});
    m_options.insert("compressorFrequency",    QJsonObject {{"type", "sensor"}, {"unit", "Hz"}, {"icon", "mdi:sine-wave"}});
    m_options.insert("fault",             QJsonObject {{"type", "binary"}, {"icon", "mdi:alert-circle-outline"}});

    m_options.insert("turboMode",         QJsonObject {{"type", "toggle"}, {"icon", "mdi:rocket-launch-outline"}});
    m_options.insert("quietMode",         QJsonObject {{"type", "toggle"}, {"icon", "mdi:volume-off"}});
    m_options.insert("backlight",         QJsonObject {{"type", "toggle"}, {"icon", "mdi:lightbulb-outline"}});
    m_options.insert("sleepMode",         QJsonObject {{"type", "toggle"}, {"icon", "mdi:weather-night"}});
    m_options.insert("anion",             QJsonObject {{"type", "toggle"}, {"icon", "mdi:air-purifier"}});
    m_options.insert("xfan",              QJsonObject {{"type", "toggle"}, {"icon", "mdi:fan"}});
    m_options.insert("powerSave",         QJsonObject {{"type", "toggle"}, {"icon", "mdi:leaf"}});
    m_options.insert("steadyHeat",        QJsonObject {{"type", "toggle"}, {"icon", "mdi:home-thermometer-outline"}});
    m_options.insert("freshAir",          QJsonObject {{"type", "toggle"}, {"icon", "mdi:air-filter"}});
}

void DeviceObject::sendScan(void)
{
    QByteArray data = "{\"t\":\"scan\"}";
    m_socket->writeDatagram(data, m_address, GREE_PORT);
    m_lastSent = QDateTime::currentMSecsSinceEpoch();
}

void DeviceObject::sendBind(void)
{
    logDebug(m_debug) << this << "bind request sent";
    sendPack(QJsonObject {{"t", "bind"}, {"mac", m_mac}, {"uid", 0}}, true);
}

void DeviceObject::sendPack(const QJsonObject &pack, bool bind)
{
    QJsonObject message = {{"cid", "app"}, {"i", bind ? 1 : 0}, {"t", "pack"}, {"uid", 0}, {"tcid", m_mac}};
    QByteArray data, tag;

    message.insert("pack", QString(m_cipher.encrypt(QJsonDocument(pack).toJson(QJsonDocument::Compact), tag)));

    if (!tag.isEmpty())
        message.insert("tag", QString(tag));

    data = QJsonDocument(message).toJson(QJsonDocument::Compact);

    logDebug(m_debug) << this << "packet sent:" << data.constData();
    m_socket->writeDatagram(data, m_address, GREE_PORT);

    m_lastSent = QDateTime::currentMSecsSinceEpoch();
}

void DeviceObject::sendCommand(const QMap <QString, int> &props)
{
    QJsonArray opt, p;

    for (auto it = props.begin(); it != props.end(); it++)
    {
        opt.append(it.key());
        p.append(it.value());
    }

    logDebug(m_debug) << this << "command:" << opt << p;
    sendPack(QJsonObject {{"t", "cmd"}, {"opt", opt}, {"p", p}, {"mac", m_mac}});
}

void DeviceObject::requestStatus(void)
{
    logDebug(m_debug) << this << "status request sent";
    sendPack(QJsonObject {{"t", "status"}, {"cols", QJsonArray::fromStringList(m_cols)}, {"mac", m_mac}});
}

void DeviceObject::parseProperties(const QMap <QString, QVariant> &data)
{
    QList <QString> systemMode = {"auto", "cool", "dry", "fan", "heat"}, fanMode = {"auto", "min", "low", "medium", "high", "max"};
    QMap <QString, QVariant> properties = m_properties;

    for (auto it = data.begin(); it != data.end(); it++)
        m_raw.insert(it.key(), it.value());

    if (data.contains("hid") && !m_checkedTemperature)
    {
        QString hid = data.value("hid").toString();
        int index = hid.lastIndexOf('V');

        if (hid.endsWith(".bin") && index >= 0)
        {
            QString version = hid.mid(index + 1).section('.', 0, 0);

            if (version.toInt() == 4)
                m_version4 = true;
        }
    }

    if (data.contains("Pow") || data.contains("Mod"))
    {
        properties.insert("status", m_raw.value("Pow").toInt() ? "on" : "off");
        properties.insert("systemMode", !m_raw.value("Pow").toInt() ? "off" : systemMode.value(qBound(0, m_raw.value("Mod").toInt(), 4)));
    }

    if (data.contains("SetTem"))
        properties.insert("targetTemperature", m_raw.value("SetTem").toDouble());

    if (data.contains("TemSen"))
    {
        double value = m_raw.value("TemSen").toDouble();

        if (!m_checkedTemperature)
        {
            m_checkedTemperature = true;

            if (value < TEMPERATURE_OFFSET)
                m_version4 = true;
        }

        properties.insert("temperature", m_version4 ? value : value - TEMPERATURE_OFFSET);
    }

    if (data.contains("TemsSenOut") || data.contains("OutEnvTem"))
    {
        double value = (m_raw.contains("TemsSenOut") ? m_raw.value("TemsSenOut") : m_raw.value("OutEnvTem")).toDouble();
        properties.insert("outdoorTemperature", sensorTemperature(value));
    }

    if (data.contains("InEvaTem"))
        properties.insert("indoorCoilTemperature", sensorTemperature(m_raw.value("InEvaTem").toDouble()));

    if (data.contains("OutEvaTem"))
        properties.insert("outdoorCoilTemperature", sensorTemperature(m_raw.value("OutEvaTem").toDouble()));

    if (data.contains("CompressorTem"))
        properties.insert("compressorTemperature", sensorTemperature(m_raw.value("CompressorTem").toDouble()));

    if (data.contains("CompressorFqy"))
        properties.insert("compressorFrequency", m_raw.value("CompressorFqy").toInt());

    if (data.contains("FaultDisplay"))
        properties.insert("fault", m_raw.value("FaultDisplay").toInt() != 0);

    if (data.contains("WdSpd"))
        properties.insert("fanMode", fanMode.value(qBound(0, m_raw.value("WdSpd").toInt(), 5)));

    if (data.contains("SwUpDn") || data.contains("SwingLfRig"))
    {
        bool vertical = m_raw.value("SwUpDn").toInt() != 0, horizontal = m_raw.value("SwingLfRig").toInt() != 0;

        properties.insert("swingMode", vertical && horizontal ? "both" : vertical ? "vertical" : horizontal ? "horizontal" : "off");
    }

    if (data.contains("Tur"))
        properties.insert("turboMode", m_raw.value("Tur").toInt() != 0);

    if (data.contains("Quiet"))
        properties.insert("quietMode", m_raw.value("Quiet").toInt() != 0);

    if (data.contains("Lig"))
        properties.insert("backlight", m_raw.value("Lig").toInt() != 0);

    if (data.contains("SwhSlp"))
        properties.insert("sleepMode", m_raw.value("SwhSlp").toInt() != 0);

    if (data.contains("Health"))
        properties.insert("anion", m_raw.value("Health").toInt() != 0);

    if (data.contains("Blo"))
        properties.insert("xfan", m_raw.value("Blo").toInt() != 0);

    if (data.contains("SvSt"))
        properties.insert("powerSave", m_raw.value("SvSt").toInt() != 0);

    if (data.contains("StHt"))
        properties.insert("steadyHeat", m_raw.value("StHt").toInt() != 0);

    if (data.contains("Air"))
        properties.insert("freshAir", m_raw.value("Air").toInt() != 0);

    if (m_properties == properties)
        return;

    m_properties = properties;
    emit propertiesUpdated();
}

void DeviceObject::parseDatagram(const QByteArray &datagram, const QHostAddress &address)
{
    QJsonObject json = QJsonDocument::fromJson(datagram).object();
    QString type = json.value("t").toString();

    if (address.toIPv4Address() != m_address.toIPv4Address())
    {
        logDebug(m_debug) << this << "datagram from unexpected address" << address.toString() << "ignored";
        return;
    }

    logDebug(m_debug) << this << "datagram received:" << datagram.constData();

    if (type == "dev")
    {
        QString mac = json.value("cid").toString();
        discovered(mac.isEmpty() ? json.value("mac").toString() : mac);
        return;
    }

    if (!json.contains("pack"))
        return;

    QJsonObject pack = QJsonDocument::fromJson(m_cipher.decrypt(json.value("pack").toString().toUtf8(), json.value("tag").toString().toUtf8())).object();

    if (pack.isEmpty())
    {
        logWarning << this << "pack decryption failed";
        return;
    }

    updateAvailability(Availability::Online);
    m_lastSeen = QDateTime::currentMSecsSinceEpoch();

    type = pack.value("t").toString();

    if (type == "dev")
    {
        QString mac = pack.value("mac").toString();
        discovered(mac.isEmpty() ? pack.value("cid").toString() : mac);
        return;
    }

    if (type == "bindok")
    {
        QString key = pack.value("key").toString();

        if (key.isEmpty())
            return;

        logInfo << this << "bind successful";
        m_cipher.setKey(key.toUtf8());
        m_bound = true;

        requestStatus();
        return;
    }

    if (type == "dat" || type == "res")
    {
        QJsonArray cols = pack.value(type == "dat" ? "cols" : "opt").toArray(), values;
        QMap <QString, QVariant> data;

        if (type == "dat")
            values = pack.value("dat").toArray();
        else
            values = pack.value("val").toArray().isEmpty() ? pack.value("p").toArray() : pack.value("val").toArray();

        for (int i = 0; i < cols.count() && i < values.count(); i++)
            data.insert(cols.at(i).toString(), values.at(i).toVariant());

        if (m_mac.isEmpty())
            m_mac = pack.value("mac").toString();

        if (!m_ready)
        {
            m_ready = true;
            m_resetTimer->stop();

            logInfo << this << "ready";
            emit deviceUpdated();
        }

        parseProperties(data);
        return;
    }

    logWarning << this << "unrecognized packet type:" << type;
}

void DeviceObject::discovered(const QString &mac)
{
    if (mac.isEmpty() || mac == m_mac)
        return;

    logInfo << this << "discovered, mac:" << mac;
    m_mac = mac;

    updateAvailability(Availability::Online);
    m_lastSeen = QDateTime::currentMSecsSinceEpoch();

    if (m_bound)
        requestStatus();
    else
        sendBind();
}

void DeviceObject::readyRead(void)
{
    while (m_socket->hasPendingDatagrams())
    {
        QHostAddress address;
        QByteArray datagram;

        datagram.resize(m_socket->pendingDatagramSize());
        m_socket->readDatagram(datagram.data(), datagram.size(), &address, nullptr);

        logDebug(m_debug) << this << "datagram from" << address.toString() << datagram.length() << "bytes";
        parseDatagram(datagram, address);
    }
}

void DeviceObject::reset(void)
{
    if (!m_mac.isEmpty() && !m_bound)
    {
        bool v2 = m_cipher.version() == Cipher::Version::V1;

        logInfo << this << "bind failed, retrying with" << (v2 ? "V2 (GCM)" : "V1 (ECB)") << "encryption";
        setVersion(v2);
        sendBind();

        m_resetTimer->start(RESET_TIMEOUT);
        return;
    }

    init();
}

void DeviceObject::update(void)
{
    qint64 now = QDateTime::currentMSecsSinceEpoch();

    if (!m_ready)
        return;

    if (now > m_lastSeen + UNAVAILABLE_TIMEOUT)
        updateAvailability(Availability::Offline);

    if (now > m_lastSent + STATUS_INTERVAL)
        requestStatus();
}
