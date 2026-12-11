#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QColor>
#include <QDateTime>
#include <QMessageBox>
#include <QMetaObject>
#include <QPainter>
#include <QPen>
#include <algorithm>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    setupCharts();

    mqttThread = new QThread(this);
    mqttClient = new MqttClient();
    mqttClient->moveToThread(mqttThread);

    // Conecta comandos da interface aos slots MQTT
    connect(this, &MainWindow::requestConnect, mqttClient, &MqttClient::connectToBroker);
    connect(this, &MainWindow::requestPublish, mqttClient, &MqttClient::publish);
    connect(this, &MainWindow::requestDisconnect, mqttClient, &MqttClient::disconnectFromBroker);

    // Recebe eventos do cliente MQTT
    connect(mqttClient, &MqttClient::connectionStateChanged,
            this, &MainWindow::onConnectionStateChanged);
    connect(mqttClient, &MqttClient::topicSubscribed,
            this, &MainWindow::onTopicSubscribed);
    connect(mqttClient, &MqttClient::errorOccurred,
            this, &MainWindow::onErrorOccurred);
    connect(mqttClient, &MqttClient::messageReceived,
            this, &MainWindow::newMessage);

    // Botoes da interface
    connect(ui->pushButtonConnect, &QPushButton::clicked,
            this, &MainWindow::onConnectClicked);
    connect(ui->pushButtonDisconnect, &QPushButton::clicked,
            this, &MainWindow::onDisconnectClicked);
    connect(ui->pushButtonClear, &QPushButton::clicked,
            this, &MainWindow::onClearClicked);

    // Libera o objeto MQTT quando a thread terminar
    connect(mqttThread, &QThread::finished, mqttClient, &QObject::deleteLater);

    mqttThread->start();

    onConnectionStateChanged(MqttClient::ConnectionState::Disconnected, tr("Desconectado"));
    updateSampleIndicators();
}

MainWindow::~MainWindow()
{
    if (mqttThread && mqttThread->isRunning()) {
        QMetaObject::invokeMethod(mqttClient, "disconnectFromBroker",
                                  Qt::BlockingQueuedConnection);
        mqttThread->quit();
        mqttThread->wait();
    }
    delete ui;
}

void MainWindow::setupCharts()
{
    tempChart = createTimeChart(
        tr("Temperatura ao longo do tempo (ultimas 20 amostras)"),
        tr("Temperatura (°C)"),
        QColor(214, 69, 45),
        0.0,
        40.0);
    ui->layoutChartTemperature->addWidget(tempChart.view);

    lumChart = createTimeChart(
        tr("Luminosidade ao longo do tempo (ultimas 20 amostras)"),
        tr("Luminosidade (%)"),
        QColor(30, 118, 210),
        0.0,
        100.0);
    ui->layoutChartLuminosity->addWidget(lumChart.view);
}

MainWindow::ChartComponents MainWindow::createTimeChart(const QString &title,
                                                        const QString &yTitle,
                                                        const QColor &lineColor,
                                                        double defaultMinY,
                                                        double defaultMaxY)
{
    ChartComponents comp;
    comp.chart = new QChart();
    comp.chart->setTitle(title);
    comp.chart->legend()->hide();
    comp.chart->setAnimationOptions(QChart::NoAnimation);

    comp.series = new QLineSeries(comp.chart);
    QPen pen(lineColor);
    pen.setWidth(2);
    comp.series->setPen(pen);
    comp.series->setPointsVisible(true);
    comp.chart->addSeries(comp.series);

    comp.axisX = new QDateTimeAxis(comp.chart);
    comp.axisX->setTitleText(tr("Tempo"));
    comp.axisX->setFormat(QStringLiteral("HH:mm:ss"));
    comp.axisX->setTickCount(5);
    const QDateTime now = QDateTime::currentDateTime();
    comp.axisX->setRange(now.addSecs(-20), now);
    comp.chart->addAxis(comp.axisX, Qt::AlignBottom);
    comp.series->attachAxis(comp.axisX);

    comp.axisY = new QValueAxis(comp.chart);
    comp.axisY->setTitleText(yTitle);
    comp.axisY->setRange(defaultMinY, defaultMaxY);
    comp.axisY->setLabelFormat(QStringLiteral("%.1f"));
    comp.chart->addAxis(comp.axisY, Qt::AlignLeft);
    comp.series->attachAxis(comp.axisY);

    comp.view = new QChartView(comp.chart, this);
    comp.view->setRenderHint(QPainter::Antialiasing);
    return comp;
}

void MainWindow::onConnectClicked()
{
    const QString host = ui->lineEditBroker->text().trimmed();
    const int port = ui->spinBoxPort->value();
    const QString topic = ui->lineEditTopic->text().trimmed();

    if (host.isEmpty() || topic.isEmpty()) {
        QMessageBox::warning(this,
                             tr("Campos obrigatorios"),
                             tr("Informe o endereco do broker e o topico MQTT antes de conectar."));
        return;
    }

    appendLog(tr("Conectando em %1:%2 (topico: %3)...").arg(host).arg(port).arg(topic));
    emit requestConnect(host, port, topic);
}

void MainWindow::onDisconnectClicked()
{
    appendLog(tr("Solicitando desconexao..."));
    emit requestDisconnect();
}

void MainWindow::onClearClicked()
{
    dataProcessor.clear();
    updateCharts();
    updateSampleIndicators();
    appendLog(tr("Graficos e historico de amostras limpos."));
}

void MainWindow::onConnectionStateChanged(MqttClient::ConnectionState state, const QString &detail)
{
    QString style;
    bool canConnect = false;
    bool canDisconnect = false;

    switch (state) {
    case MqttClient::ConnectionState::Disconnected:
        style = QStringLiteral("color: #666666; font-weight: bold;");
        canConnect = true;
        canDisconnect = false;
        break;
    case MqttClient::ConnectionState::Connecting:
        style = QStringLiteral("color: #b26a00; font-weight: bold;");
        canConnect = false;
        canDisconnect = true;
        break;
    case MqttClient::ConnectionState::Connected:
        style = QStringLiteral("color: #1b7f3b; font-weight: bold;");
        canConnect = false;
        canDisconnect = true;
        break;
    case MqttClient::ConnectionState::Error:
        style = QStringLiteral("color: #c62828; font-weight: bold;");
        canConnect = true;
        canDisconnect = false;
        break;
    }

    ui->labelConnectionStatus->setText(detail);
    ui->labelConnectionStatus->setStyleSheet(style);
    ui->pushButtonConnect->setEnabled(canConnect);
    ui->pushButtonDisconnect->setEnabled(canDisconnect);
    ui->lineEditBroker->setEnabled(canConnect);
    ui->spinBoxPort->setEnabled(canConnect);
    ui->lineEditTopic->setEnabled(canConnect);
    statusBar()->showMessage(detail);
}

void MainWindow::onTopicSubscribed(const QString &topic)
{
    appendLog(tr("Assinado no topico: %1").arg(topic));
}

void MainWindow::onErrorOccurred(const QString &error)
{
    appendLog(tr("Erro MQTT: %1").arg(error));
}

void MainWindow::newMessage(const QString &topic, const QString &message)
{
    Q_UNUSED(topic);

    SensorSample sample;
    QString parseError;
    if (!SensorDataProcessor::parseJson(message.toUtf8(), sample, parseError)) {
        appendLog(tr("Mensagem ignorada (%1): %2").arg(parseError, message));
        return;
    }

    dataProcessor.addSample(sample);
    updateCharts();
    updateSampleIndicators(&sample);

    const QString rawInfo = sample.hasLuminosityRaw
        ? QString(" | Lum. bruta: %1").arg(sample.luminosityRaw)
        : QString();
    const QString tsTag = sample.usedFallbackTimestamp
        ? tr("%1 (recepcao)").arg(sample.timestamp.toString("HH:mm:ss"))
        : sample.timestamp.toString("yyyy-MM-dd HH:mm:ss");

    appendLog(QString("[%1] %2 | Temp: %3 °C | Lum: %4%")
                  .arg(tsTag, sample.device)
                  .arg(sample.temperature, 0, 'f', 2)
                  .arg(sample.luminosityPercent, 0, 'f', 1)
              + rawInfo);
}

void MainWindow::updateCharts()
{
    updateSingleChart(tempChart, dataProcessor.temperatureSeries(), false);
    updateSingleChart(lumChart, dataProcessor.luminositySeries(), true);
}

void MainWindow::updateSingleChart(ChartComponents &chartComp,
                                   const QVector<TimeSeriesPoint> &points,
                                   bool keepZeroToHundredBase)
{
    QList<QPointF> chartPoints;
    chartPoints.reserve(points.size());

    if (points.isEmpty()) {
        chartComp.series->replace(chartPoints);
        const QDateTime now = QDateTime::currentDateTime();
        chartComp.axisX->setRange(now.addSecs(-20), now);
        chartComp.axisY->setRange(keepZeroToHundredBase ? 0.0 : 0.0,
                                  keepZeroToHundredBase ? 100.0 : 40.0);
        return;
    }

    QDateTime minTime = points.first().timestamp;
    QDateTime maxTime = points.first().timestamp;
    double minVal = points.first().value;
    double maxVal = points.first().value;

    for (const TimeSeriesPoint &pt : points) {
        chartPoints.append(QPointF(static_cast<qreal>(pt.timestamp.toMSecsSinceEpoch()), pt.value));
        if (pt.timestamp < minTime) {
            minTime = pt.timestamp;
        }
        if (pt.timestamp > maxTime) {
            maxTime = pt.timestamp;
        }
        minVal = std::min(minVal, pt.value);
        maxVal = std::max(maxVal, pt.value);
    }

    chartComp.series->replace(chartPoints);

    // Evita faixa degenerada no eixo X quando ha 1 amostra ou timestamps iguais
    if (minTime.msecsTo(maxTime) < 1000) {
        minTime = minTime.addSecs(-5);
        maxTime = maxTime.addSecs(5);
    }
    chartComp.axisX->setRange(minTime, maxTime);

    if (keepZeroToHundredBase) {
        const double yMin = std::min(0.0, minVal);
        const double yMax = std::max(100.0, maxVal);
        chartComp.axisY->setRange(yMin, yMax);
    } else {
        const double span = maxVal - minVal;
        const double pad = (span > 0.01) ? span * 0.15 : 2.0;
        chartComp.axisY->setRange(minVal - pad, maxVal + pad);
    }
}

void MainWindow::updateSampleIndicators(const SensorSample *lastSample)
{
    const int displayed = dataProcessor.temperatureSeries().size();
    const int total = dataProcessor.totalReceived();

    ui->labelSamplesCount->setText(
        tr("Amostras recebidas: %1 (exibindo %2/%3)")
            .arg(total)
            .arg(displayed)
            .arg(SensorDataProcessor::MaxSamples));

    if (!lastSample) {
        ui->labelLastReading->setText(tr("Ultima amostra: nenhuma mensagem recebida."));
        return;
    }

    const QString rawInfo = lastSample->hasLuminosityRaw
        ? tr(" (bruto: %1)").arg(lastSample->luminosityRaw)
        : QString();

    ui->labelLastReading->setText(
        tr("Ultima amostra [%1] Dispositivo: %2 | Temperatura: %3 °C | Luminosidade: %4%")
            .arg(lastSample->timestamp.toString("HH:mm:ss"),
                 lastSample->device)
            .arg(lastSample->temperature, 0, 'f', 2)
            .arg(lastSample->luminosityPercent, 0, 'f', 1)
        + rawInfo);
}

void MainWindow::appendLog(const QString &entry)
{
    const QString stamp = QDateTime::currentDateTime().toString("HH:mm:ss");
    ui->plainTextEditLog->appendPlainText(QString("[%1] %2").arg(stamp, entry));
}
