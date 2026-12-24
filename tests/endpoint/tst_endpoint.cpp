#include "CubeJClient.h"
#include "DeviceDiscovery.h"
#include "ThemeController.h"

#include <QQmlApplicationEngine>
#include <QNetworkProxy>
#include <QQmlContext>
#include <QQmlExpression>
#include <QQuickStyle>
#include <QTcpServer>
#include <QTcpSocket>
#include <QtTest>

class ConfigEndpointTest : public QObject
{
    Q_OBJECT

private slots:
    void switchingDevices()
    {
        QTcpServer server;
        QVERIFY(server.listen(QHostAddress::LocalHost));
        // Desktop discovery automatically polls cubej1.local when Main.qml loads.
        const auto previousProxy = QNetworkProxy::applicationProxy();
        const auto restoreProxy = qScopeGuard([&] { QNetworkProxy::setApplicationProxy(previousProxy); });
        QNetworkProxy::setApplicationProxy({QNetworkProxy::HttpProxy, "127.0.0.1", server.serverPort()});
        CubeJClient client;
        DeviceDiscovery discovery;
        ThemeController theme;
        QQuickStyle::setStyle("Basic");
        QQmlApplicationEngine engine;
        engine.rootContext()->setContextProperty("cubeClient", &client);
        engine.rootContext()->setContextProperty("deviceDiscovery", &discovery);
        engine.rootContext()->setContextProperty("themeController", &theme);
        engine.load(QUrl::fromLocalFile(QFINDTESTDATA("../../qml/Main.qml")));
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *root = engine.rootObjects().first();
        root->setProperty("autoRefresh", false);
        auto *context = QQmlEngine::contextForObject(root);
        auto *field = context->objectForName("mqttHostField");
        QVERIFY(field);
        auto *save = context->objectForName("saveConfigButton");
        QVERIFY(save);
        QVERIFY(!save->property("enabled").toBool());
        auto *fields = field->parent();
        QVERIFY(save->property("opacity").toReal() < 1);
        QVERIFY(fields->property("opacity").toReal() < 1);
        client.configReceived({{"mqtt_host", "private.example"}});
        QVERIFY(save->property("enabled").toBool());
        QCOMPARE(save->property("opacity").toReal(), 1.0);
        QCOMPARE(fields->property("opacity").toReal(), 1.0);
        QCOMPARE(field->property("text").toString(), "private.example");
        QVERIFY(QMetaObject::invokeMethod(field, "remove", Q_ARG(int, 0), Q_ARG(int, 15)));
        QVERIFY(QMetaObject::invokeMethod(field, "insert", Q_ARG(int, 0), Q_ARG(QString, "edited")));
        QCOMPARE(field->property("text").toString(), "edited");
        const auto shown = [&] {
            return QQmlExpression(context, root, "JSON.stringify([status, values, powerSamples,"
                                  "currentRSamples, currentTSamples, logName, logText])").evaluate().toString();
        };
        const QString nothingShown = "[{},{},[],[],[],\"\",\"\"]";
        client.statusReceived({{"last_values", QVariantMap{{"power_w", 500}, {"current_r_a", 3}, {"current_t_a", 2}}}});
        client.logReceived("serial.log", "old device");
        const QString before = shown();
        QVERIFY2(before.contains("[500],[3],[2],\"serial.log\",\"old device\""), qPrintable(before));
        client.setHost("localhost");
        QCOMPARE(shown(), nothingShown);
        QCOMPARE(field->property("text").toString(), "");
        QCOMPARE(root->property("message").toString(), "");
        QVERIFY(!save->property("enabled").toBool());
        client.configReceived({{"mqtt_host", "second.example"}});
        QCOMPARE(field->property("text").toString(), "second.example");
        QVERIFY(save->property("enabled").toBool());
        client.setPort(client.port() == 8080 ? 8081 : 8080);
        QVERIFY(!save->property("enabled").toBool());
        QCOMPARE(field->property("text").toString(), "");
    }

    void lateReply_data()
    {
        QTest::addColumn<QString>("request");
        for (const char *name : {"load", "save", "status", "bridge log", "serial log"})
            QTest::newRow(name) << QString::fromLatin1(name);
    }

    void lateReply()
    {
        QFETCH(QString, request);
        QTcpServer server;
        QVERIFY(server.listen(QHostAddress::LocalHost));
        CubeJClient client;
        client.setHost("127.0.0.1");
        client.setPort(server.serverPort());
        QSignalSpy configs(&client, &CubeJClient::configReceived);
        QSignalSpy commands(&client, &CubeJClient::commandSucceeded);
        QSignalSpy statuses(&client, &CubeJClient::statusReceived);
        QSignalSpy logs(&client, &CubeJClient::logReceived);
        if (request == "save")
            client.saveConfig({{"mqtt_host", "private.example"}});
        else if (request == "status")
            client.fetchStatus();
        else if (request == "bridge log")
            client.fetchBridgeLog();
        else if (request == "serial log")
            client.fetchSerialLog();
        else
            client.fetchConfig();
        QTRY_VERIFY(server.hasPendingConnections());
        auto *socket = server.nextPendingConnection();
        QTRY_VERIFY(socket->canReadLine());
        client.setPort(server.serverPort() == 8080 ? 8081 : 8080);
        client.setPort(server.serverPort());
        socket->write("HTTP/1.1 200 OK\r\nConnection: close\r\n\r\n{\"mqtt_host\":\"old\"}");
        socket->disconnectFromHost();
        QTRY_VERIFY(!client.busy());
        QCOMPARE(client.lastError(), "");
        QCOMPARE(configs.count(), 0);
        QCOMPARE(commands.count(), 0);
        QCOMPARE(statuses.count(), 0);
        QCOMPARE(logs.count(), 0);
    }
};

QTEST_MAIN(ConfigEndpointTest)
#include "tst_endpoint.moc"
