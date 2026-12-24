#include "CubeJClient.h"
#include <QTcpServer>
#include <QTcpSocket>
#include <QtTest>

class RequestBusy : public QObject
{
    Q_OBJECT

private slots:
    void saveThenReload()
    {
        QTcpServer server;
        QVERIFY(server.listen(QHostAddress::LocalHost));
        CubeJClient client;
        client.setHost("127.0.0.1");
        client.setPort(server.serverPort());
        connect(&client, &CubeJClient::commandSucceeded, &client, &CubeJClient::fetchConfig);
        QSignalSpy changes(&client, &CubeJClient::busyChanged);
        QSignalSpy loaded(&client, &CubeJClient::configReceived);

        client.saveConfig({});
        QTRY_VERIFY(server.hasPendingConnections());
        auto *save = server.nextPendingConnection();
        QTRY_VERIFY(save->canReadLine());
        QVERIFY(save->readLine().startsWith("POST /save "));
        save->write("HTTP/1.1 200 OK\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
        save->disconnectFromHost();

        QTRY_VERIFY(server.hasPendingConnections());
        auto *reload = server.nextPendingConnection();
        QTRY_VERIFY(reload->canReadLine());
        QVERIFY(reload->readLine().startsWith("GET /config.json "));
        QVERIFY(client.busy());
        QCOMPARE(changes.count(), 1);
        reload->write("HTTP/1.1 200 OK\r\nContent-Length: 2\r\n\r\n{}");
        QTRY_COMPARE(loaded.count(), 1);
        QVERIFY(!client.busy());
        QCOMPARE(changes.count(), 2);
    }
};

QTEST_GUILESS_MAIN(RequestBusy)
#include "tst_busy.moc"
