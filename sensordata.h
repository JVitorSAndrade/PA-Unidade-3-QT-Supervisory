#ifndef SENSORDATA_H
#define SENSORDATA_H

#include <QByteArray>
#include <QDateTime>
#include <QString>
#include <QVector>

struct SensorSample {
    QString device;
    double temperature = 0.0;
    int luminosityRaw = 0;
    bool hasLuminosityRaw = false;
    double luminosityPercent = 0.0;
    QDateTime timestamp;
    bool usedFallbackTimestamp = false;
};

struct TimeSeriesPoint {
    QDateTime timestamp;
    double value = 0.0;
};

class SensorDataProcessor
{
public:
    static constexpr int MaxSamples = 20;

    static bool parseJson(const QByteArray &payload,
                          SensorSample &outSample,
                          QString &outError,
                          const QDateTime &fallbackTime = QDateTime::currentDateTime());

    void addSample(const SensorSample &sample);
    void clear();

    const QVector<TimeSeriesPoint> &temperatureSeries() const { return m_temperatureSeries; }
    const QVector<TimeSeriesPoint> &luminositySeries() const { return m_luminositySeries; }
    int totalReceived() const { return m_totalReceived; }

private:
    static QDateTime parseTimestampValue(const class QJsonValue &val, bool &usedFallback, const QDateTime &fallbackTime);

    QVector<TimeSeriesPoint> m_temperatureSeries;
    QVector<TimeSeriesPoint> m_luminositySeries;
    int m_totalReceived = 0;
};

#endif // SENSORDATA_H
