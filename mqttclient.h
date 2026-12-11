#ifndef MQTTCLIENT_H
#define MQTTCLIENT_H

#include <mqtt/async_client.h>

#include <QObject>
#include <QString>
#include <atomic>
#include <memory>

class MqttClient : public QObject,
                   public virtual mqtt::callback,
                   public virtual mqtt::iaction_listener
{
    Q_OBJECT

public:
    enum class ConnectionState {
        Disconnected,
        Connecting,
        Connected,
        Error
    };
    Q_ENUM(ConnectionState)

    explicit MqttClient(QObject *parent = nullptr);
    ~MqttClient() override;

public slots:
    void connectToBroker(const QString &host, int port, const QString &topic);
    void publish(const QString &topic, const QString &message);
    void disconnectFromBroker();

signals:
    void connectionStateChanged(MqttClient::ConnectionState state, const QString &detail);
    void mqttConnected();
    void mqttDisconnected();
    void topicSubscribed(const QString &topic);
    void messageReceived(const QString &topic, const QString &message);
    void errorOccurred(const QString &error);

public:
    // Callbacks da biblioteca Paho
    void connected(const std::string &cause) override;
    void connection_lost(const std::string &cause) override;
    void message_arrived(mqtt::const_message_ptr msg) override;

    // Listener assincrono da biblioteca Paho
    void on_success(const mqtt::token &asyncActionToken) override;
    void on_failure(const mqtt::token &asyncActionToken) override;

private:
    std::unique_ptr<mqtt::async_client> client;
    QString currentTopic;
    std::atomic_bool intentionalDisconnect{false};
};

#endif // MQTTCLIENT_H
