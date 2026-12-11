#include "sensordata.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>
#include <cmath>

namespace {

bool extractFiniteDouble(const QJsonObject &obj, const QString &key, double &outValue)
{
    if (!obj.contains(key)) {
        return false;
    }

    const QJsonValue val = obj.value(key);
    if (!val.isDouble()) {
        return false;
    }

    const double num = val.toDouble();
    if (!std::isfinite(num)) {
        return false;
    }

    outValue = num;
    return true;
}

QDateTime parseEpochNumber(double epoch)
{
    if (!std::isfinite(epoch) || epoch <= 0.0) {
        return {};
    }

    // Valores >= 1e12 sao tratados como milissegundos; caso contrario, segundos
    if (epoch >= 1e12) {
        return QDateTime::fromMSecsSinceEpoch(static_cast<qint64>(epoch)).toLocalTime();
    }
    return QDateTime::fromSecsSinceEpoch(static_cast<qint64>(epoch)).toLocalTime();
}

} // namespace

QDateTime SensorDataProcessor::parseTimestampValue(const QJsonValue &val,
                                                   bool &usedFallback,
                                                   const QDateTime &fallbackTime)
{
    usedFallback = false;

    if (val.isDouble()) {
        const QDateTime dt = parseEpochNumber(val.toDouble());
        if (dt.isValid()) {
            return dt;
        }
    } else if (val.isString()) {
        const QString ts = val.toString().trimmed();
        if (!ts.isEmpty()) {
            QDateTime dt = QDateTime::fromString(ts, Qt::ISODateWithMs);
            if (!dt.isValid()) {
                dt = QDateTime::fromString(ts, Qt::ISODate);
            }
            if (!dt.isValid()) {
                dt = QDateTime::fromString(ts, "yyyy-MM-dd HH:mm:ss.zzz");
            }
            if (!dt.isValid()) {
                dt = QDateTime::fromString(ts, "yyyy-MM-dd HH:mm:ss");
            }
            if (!dt.isValid()) {
                dt = QDateTime::fromString(ts, "dd/MM/yyyy HH:mm:ss");
            }
            if (!dt.isValid()) {
                bool ok = false;
                const double numericEpoch = ts.toDouble(&ok);
                if (ok) {
                    dt = parseEpochNumber(numericEpoch);
                }
            }
            if (dt.isValid()) {
                return dt.toLocalTime();
            }
        }
    }

    usedFallback = true;
    return fallbackTime;
}

bool SensorDataProcessor::parseJson(const QByteArray &payload,
                                    SensorSample &outSample,
                                    QString &outError,
                                    const QDateTime &fallbackTime)
{
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(payload, &parseError);

    if (parseError.error != QJsonParseError::NoError) {
        outError = QString("JSON invalido: %1").arg(parseError.errorString());
        return false;
    }

    if (!doc.isObject()) {
        outError = QStringLiteral("Mensagem JSON invalida: objeto esperado.");
        return false;
    }

    const QJsonObject obj = doc.object();

    double temperature = 0.0;
    if (!extractFiniteDouble(obj, QStringLiteral("temperature"), temperature)) {
        outError = QStringLiteral("Campo 'temperature' ausente ou invalido.");
        return false;
    }

    double luminosityPercent = 0.0;
    if (!extractFiniteDouble(obj, QStringLiteral("luminosity_percent"), luminosityPercent)) {
        outError = QStringLiteral("Campo 'luminosity_percent' ausente ou invalido.");
        return false;
    }

    SensorSample sample;
    sample.temperature = temperature;
    sample.luminosityPercent = luminosityPercent;

    const QString device = obj.value(QStringLiteral("device")).toString().trimmed();
    sample.device = device.isEmpty() ? QStringLiteral("desconhecido") : device;

    double lumRaw = 0.0;
    if (extractFiniteDouble(obj, QStringLiteral("luminosity_raw"), lumRaw)) {
        sample.luminosityRaw = static_cast<int>(std::llround(lumRaw));
        sample.hasLuminosityRaw = true;
    }

    sample.timestamp = parseTimestampValue(
        obj.value(QStringLiteral("timestamp")),
        sample.usedFallbackTimestamp,
        fallbackTime);

    outSample = sample;
    outError.clear();
    return true;
}

void SensorDataProcessor::addSample(const SensorSample &sample)
{
    m_temperatureSeries.append({sample.timestamp, sample.temperature});
    if (m_temperatureSeries.size() > MaxSamples) {
        m_temperatureSeries.removeFirst();
    }

    m_luminositySeries.append({sample.timestamp, sample.luminosityPercent});
    if (m_luminositySeries.size() > MaxSamples) {
        m_luminositySeries.removeFirst();
    }

    ++m_totalReceived;
}

void SensorDataProcessor::clear()
{
    m_temperatureSeries.clear();
    m_luminositySeries.clear();
    m_totalReceived = 0;
}
