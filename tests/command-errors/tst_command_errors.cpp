#include "CubeJClient.h"
#include <QTcpServer>
#include <QTcpSocket>
#include <QtTest>

class CommandErrorsTest : public QObject
{
    Q_OBJECT

private slots:
    void failure_data()
    {
        QTest::addColumn<QString>("command");
        for (const char *name : {"save", "reboot", "config load", "mqtt_bridge.log", "serial.log", ""})
            QTest::newRow(*name ? name : "status poll") << QString::fromLatin1(name);
    }

    void failure()
    {
        QFETCH(QString, command);
        QTcpServer server;
        QVERIFY(server.listen(QHostAddress::LocalHost));
        connect(&server, &QTcpServer::newConnection, &server, [&server] {
            auto *socket = server.nextPendingConnection();
            connect(socket, &QTcpSocket::readyRead, socket, [socket] {
                socket->write("HTTP/1.1 500 Broken\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
                socket->disconnectFromHost();
            });
        });
        CubeJClient client;
        client.setHost("127.0.0.1");
        client.setPort(server.serverPort());
        QSignalSpy failures(&client, &CubeJClient::commandFailed);
        if (command == "save")
            client.saveConfig({});
        else if (command == "reboot")
            client.reboot();
        else if (command == "config load")
            client.fetchConfig();
        else if (command == "mqtt_bridge.log")
            client.fetchBridgeLog();
        else if (command == "serial.log")
            client.fetchSerialLog();
        else
            client.fetchStatus();
        QTRY_VERIFY(!client.busy());
        QVERIFY(client.lastError().startsWith("HTTP 500"));
        QCOMPARE(failures.count(), command.isEmpty() ? 0 : 1);
        if (!command.isEmpty())
            QCOMPARE(failures.first().first().toString(), command);
    }
};

QTEST_GUILESS_MAIN(CommandErrorsTest)
#include "tst_command_errors.moc"
