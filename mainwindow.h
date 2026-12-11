#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "mqttclient.h"
#include "sensordata.h"

#include <QMainWindow>
#include <QThread>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QDateTimeAxis>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

public slots:
    void onConnectClicked();
    void onDisconnectClicked();
    void onClearClicked();
    void onConnectionStateChanged(MqttClient::ConnectionState state, const QString &detail);
    void onTopicSubscribed(const QString &topic);
    void onErrorOccurred(const QString &error);
    void newMessage(const QString &topic, const QString &message);

signals:
    void requestConnect(const QString &host, int port, const QString &topic);
    void requestPublish(const QString &topic, const QString &message);
    void requestDisconnect();

private:
    struct ChartComponents {
        QChart *chart = nullptr;
        QChartView *view = nullptr;
        QLineSeries *series = nullptr;
        QDateTimeAxis *axisX = nullptr;
        QValueAxis *axisY = nullptr;
    };

    void setupCharts();
    ChartComponents createTimeChart(const QString &title,
                                    const QString &yTitle,
                                    const QColor &lineColor,
                                    double defaultMinY,
                                    double defaultMaxY);
    void updateCharts();
    void updateSingleChart(ChartComponents &chartComp,
                           const QVector<TimeSeriesPoint> &points,
                           bool keepZeroToHundredBase);
    void appendLog(const QString &entry);
    void updateSampleIndicators(const SensorSample *lastSample = nullptr);

    Ui::MainWindow *ui;
    QThread *mqttThread = nullptr;
    MqttClient *mqttClient = nullptr;

    SensorDataProcessor dataProcessor;
    ChartComponents tempChart;
    ChartComponents lumChart;
};

#endif // MAINWINDOW_H
