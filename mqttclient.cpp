#include "mqttclient.h"

#include <QDebug>
#include <QThread>
#include <QUuid>

MqttClient::MqttClient(QObject *parent)
    : QObject{parent}
{
}

MqttClient::~MqttClient()
{
    disconnectFromBroker();
}

void MqttClient::connectToBroker(const QString &host, int port, const QString &topic)
{
    const QString cleanHost = host.trimmed();
    const QString cleanTopic = topic.trimmed();

    if (cleanHost.isEmpty()) {
        const QString msg = tr("Endereco do broker vazio.");
        emit connectionStateChanged(ConnectionState::Error, msg);
        emit errorOccurred(msg);
        return;
    }

    if (port <= 0 || port > 65535) {
        const QString msg = tr("Porta MQTT invalida (%1).").arg(port);
        emit connectionStateChanged(ConnectionState::Error, msg);
        emit errorOccurred(msg);
        return;
    }

    if (cleanTopic.isEmpty()) {
        const QString msg = tr("Topico MQTT vazio.");
        emit connectionStateChanged(ConnectionState::Error, msg);
        emit errorOccurred(msg);
        return;
    }

    // Encerra qualquer sessao anterior antes de abrir uma nova
    if (client) {
        disconnectFromBroker();
    }

    intentionalDisconnect.store(false);
    currentTopic = cleanTopic;

    const QString uri = QString("tcp://%1:%2").arg(cleanHost).arg(port);
    const QString clientId =
        QString("Qt-Paho-Client-%1").arg(QUuid::createUuid().toString(QUuid::WithoutBraces).left(8));

    try {
        emit connectionStateChanged(
            ConnectionState::Connecting,
            tr("Conectando a %1:%2...").arg(cleanHost).arg(port));

        client = std::make_unique<mqtt::async_client>(uri.toStdString(), clientId.toStdString());
        client->set_callback(*this);

        mqtt::connect_options connOpts;
        connOpts.set_clean_session(true);
        connOpts.set_connect_timeout(10);
        connOpts.set_automatic_reconnect(false);

        qDebug() << "Iniciando conexao MQTT na thread:" << QThread::currentThread()
                 << "URI:" << uri << "ClientID:" << clientId;

        client->connect(connOpts, nullptr, *this);
    } catch (const mqtt::exception &e) {
        const QString err = QString::fromStdString(e.what());
        emit connectionStateChanged(ConnectionState::Error, err);
        emit errorOccurred(err);
    }
}

void MqttClient::connected(const std::string &cause)
{
    Q_UNUSED(cause);

    qDebug() << "MqttClient: MQTT conectado";
    emit mqttConnected();
    emit connectionStateChanged(ConnectionState::Connected, tr("Conectado"));

    if (!client || currentTopic.isEmpty()) {
        return;
    }

    try {
        client->subscribe(currentTopic.toStdString(), 1, nullptr, *this);
    } catch (const mqtt::exception &e) {
        emit errorOccurred(tr("Erro ao assinar topico: %1").arg(QString::fromStdString(e.what())));
    }
}

void MqttClient::connection_lost(const std::string &cause)
{
    const QString causeStr = QString::fromStdString(cause).trimmed();
    qDebug() << "MQTT desconectado:" << causeStr;

    emit mqttDisconnected();

    if (!intentionalDisconnect.load()) {
        const QString detail = causeStr.isEmpty()
            ? tr("Conexao perdida com o broker.")
            : tr("Conexao perdida: %1").arg(causeStr);
        emit connectionStateChanged(ConnectionState::Disconnected, detail);
        emit errorOccurred(detail);
    }
}

void MqttClient::message_arrived(mqtt::const_message_ptr msg)
{
    if (!msg) {
        return;
    }

    const QString topic = QString::fromStdString(msg->get_topic());
    const QString payload = QString::fromStdString(msg->to_string());
    emit messageReceived(topic, payload);
}

void MqttClient::on_success(const mqtt::token &asyncActionToken)
{
    if (asyncActionToken.get_type() == mqtt::token::SUBSCRIBE) {
        emit topicSubscribed(currentTopic);
    }
}

void MqttClient::on_failure(const mqtt::token &asyncActionToken)
{
    QString reason = QString::fromStdString(asyncActionToken.get_error_message()).trimmed();
    if (reason.isEmpty()) {
        reason = tr("codigo %1").arg(asyncActionToken.get_return_code());
    }

    if (asyncActionToken.get_type() == mqtt::token::CONNECT) {
        const QString msg = tr("Falha ao conectar ao broker (%1).").arg(reason);
        emit connectionStateChanged(ConnectionState::Error, msg);
        emit errorOccurred(msg);
    } else if (asyncActionToken.get_type() == mqtt::token::SUBSCRIBE) {
        emit errorOccurred(tr("Falha ao assinar topico '%1' (%2).").arg(currentTopic, reason));
    } else {
        emit errorOccurred(tr("Operacao MQTT falhou (%1).").arg(reason));
    }
}

void MqttClient::publish(const QString &topic, const QString &message)
{
    if (!client || !client->is_connected()) {
        return;
    }

    try {
        auto msg = mqtt::make_message(topic.toStdString(), message.toStdString());
        msg->set_qos(1);
        client->publish(msg);
    } catch (const mqtt::exception &e) {
        emit errorOccurred(QString::fromStdString(e.what()));
    }
}

void MqttClient::disconnectFromBroker()
{
    if (!client) {
        return;
    }

    intentionalDisconnect.store(true);

    try {
        if (client->is_connected()) {
            client->disconnect()->wait();
        }
    } catch (const mqtt::exception &e) {
        qDebug() << "Erro ao desconectar:" << QString::fromStdString(e.what());
    }

    client.reset();
    emit mqttDisconnected();
    emit connectionStateChanged(ConnectionState::Disconnected, tr("Desconectado"));
}
