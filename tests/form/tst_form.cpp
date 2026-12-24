#include "CubeJClient.h"
#include <QHttpServer>
#include <QSignalSpy>
#include <QTcpServer>
#include <QTest>

class FormTest : public QObject
{
    Q_OBJECT

private slots:
    void saveSpecialCharacters()
    {
        QByteArray body;
        QHttpServer server;
        auto *listener = new QTcpServer(&server);
        QVERIFY(listener->listen(QHostAddress::LocalHost, 0));
        QVERIFY(server.bind(listener));
        server.route("/save", QHttpServerRequest::Method::Post,
                     [&body](const QHttpServerRequest &request) {
                         body = request.body();
                         return QByteArray("OK");
                     });

        CubeJClient client;
        client.setHost("127.0.0.1");
        client.setPort(listener->serverPort());
        QSignalSpy saved(&client, &CubeJClient::commandSucceeded);
        client.saveConfig({{"mqtt_pass", QStringLiteral("a+b%20c &=\u3042")},
                           {"restart_bridge", QString()}});
        QVERIFY2(saved.wait(3000), qPrintable(client.lastError()));
        QCOMPARE(body, QByteArray("mqtt_pass=a%2Bb%2520c%20%26%3D%E3%81%82&restart_bridge="));
    }
};

QTEST_GUILESS_MAIN(FormTest)
#include "tst_form.moc"
