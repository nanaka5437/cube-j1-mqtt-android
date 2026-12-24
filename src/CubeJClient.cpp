#include "CubeJClient.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QUrl>

CubeJClient::CubeJClient(QObject *parent)
    : QObject(parent)
{
}

QString CubeJClient::host() const { return m_host; }

void CubeJClient::setHost(const QString &host)
{
    const QString normalized = host.trimmed();
    if (m_host == normalized) {
        return;
    }
    m_host = normalized;
    ++m_endpointRevision;
    emit endpointChanged();
}

int CubeJClient::port() const { return m_port; }

void CubeJClient::setPort(int port)
{
    if (m_port == port) {
        return;
    }
    m_port = port;
    ++m_endpointRevision;
    emit endpointChanged();
}

QString CubeJClient::user() const { return m_user; }

void CubeJClient::setUser(const QString &user)
{
    if (m_user == user) {
        return;
    }
    m_user = user;
    emit credentialsChanged();
}

QString CubeJClient::password() const { return m_password; }

void CubeJClient::setPassword(const QString &password)
{
    if (m_password == password) {
        return;
    }
    m_password = password;
    emit credentialsChanged();
}

QString CubeJClient::lastError() const { return m_lastError; }

bool CubeJClient::busy() const { return m_activeRequests > 0; }

void CubeJClient::fetchStatus()
{
    setBusy(true);
    QNetworkReply *reply = m_network.get(makeRequest(QStringLiteral("/status.json")));
    connect(reply, &QNetworkReply::finished, this, [this, reply, revision = m_endpointRevision]() {
        if (discardStaleReply(reply, revision)) {
            return;
        }
        handleJsonReply(reply, SIGNAL(statusReceived(QVariantMap)));
    });
}

void CubeJClient::fetchConfig()
{
    setBusy(true);
    QNetworkReply *reply = m_network.get(makeRequest(QStringLiteral("/config.json")));
    connect(reply, &QNetworkReply::finished, this, [this, reply, revision = m_endpointRevision]() {
        if (discardStaleReply(reply, revision)) {
            return;
        }
        handleJsonReply(reply, SIGNAL(configReceived(QVariantMap)));
    });
}

void CubeJClient::fetchBridgeLog()
{
    setBusy(true);
    QNetworkReply *reply = m_network.get(makeRequest(QStringLiteral("/mqtt_bridge.log")));
    connect(reply, &QNetworkReply::finished, this, [this, reply, revision = m_endpointRevision]() {
        if (discardStaleReply(reply, revision)) {
            return;
        }
        handleTextReply(reply, QStringLiteral("mqtt_bridge.log"));
    });
}

void CubeJClient::fetchSerialLog()
{
    setBusy(true);
    QNetworkReply *reply = m_network.get(makeRequest(QStringLiteral("/serial.log")));
    connect(reply, &QNetworkReply::finished, this, [this, reply, revision = m_endpointRevision]() {
        if (discardStaleReply(reply, revision)) {
            return;
        }
        handleTextReply(reply, QStringLiteral("serial.log"));
    });
}

void CubeJClient::reboot()
{
    setBusy(true);
    QNetworkRequest request = makeRequest(QStringLiteral("/reboot"));
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/x-www-form-urlencoded"));
    QNetworkReply *reply = m_network.post(request, QByteArray());
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const bool ok = reply->error() == QNetworkReply::NoError && status >= 200 && status < 300;
        if (ok) {
            emit commandSucceeded(QStringLiteral("reboot"));
        } else {
            const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            failCommand(QStringLiteral("reboot"), QStringLiteral("HTTP %1: %2").arg(status).arg(reply->errorString()));
        }
        reply->deleteLater();
        setBusy(false);
    });
}

void CubeJClient::saveConfig(const QVariantMap &config)
{
    setBusy(true);
    QNetworkRequest request = makeRequest(QStringLiteral("/save"));
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/x-www-form-urlencoded"));
    QNetworkReply *reply = m_network.post(request, formEncode(config));
    connect(reply, &QNetworkReply::finished, this, [this, reply, revision = m_endpointRevision]() {
        if (discardStaleReply(reply, revision)) {
            return;
        }
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const bool ok = reply->error() == QNetworkReply::NoError && status >= 200 && status < 300;
        if (ok) {
            emit commandSucceeded(QStringLiteral("save"));
        } else {
            const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            failCommand(QStringLiteral("save"), QStringLiteral("HTTP %1: %2").arg(status).arg(reply->errorString()));
        }
        reply->deleteLater();
        setBusy(false);
    });
}

QNetworkRequest CubeJClient::makeRequest(const QString &path) const
{
    QUrl url;
    url.setScheme(QStringLiteral("http"));
    url.setHost(m_host);
    url.setPort(m_port);
    url.setPath(path);

    QNetworkRequest request(url);
    request.setTransferTimeout(8000);
    const QByteArray token = QStringLiteral("%1:%2").arg(m_user, m_password).toUtf8().toBase64();
    request.setRawHeader("Authorization", "Basic " + token);
    request.setRawHeader("Accept", "application/json, text/plain, */*");
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("CubeJ1QtAndroid/0.1"));
    return request;
}

void CubeJClient::setBusy(bool starting)
{
    // A completion handler may start another request before this one ends.
    Q_ASSERT(starting || m_activeRequests > 0);
    const bool wasBusy = busy();
    m_activeRequests += starting ? 1 : -1;
    if (wasBusy != busy()) {
        emit busyChanged();
    }
}

void CubeJClient::setLastError(const QString &message)
{
    if (m_lastError == message) {
        return;
    }
    m_lastError = message;
    emit lastErrorChanged();
}

bool CubeJClient::discardStaleReply(QNetworkReply *reply, quint64 revision)
{
    if (revision == m_endpointRevision) {
        return false;
    }
    reply->deleteLater();
    setBusy(false);
    return true;
}

void CubeJClient::handleJsonReply(QNetworkReply *reply, const char *signalName)
{
    // Status is polled in the background, so only a config load counts as a command.
    const bool isStatus = qstrcmp(signalName, SIGNAL(statusReceived(QVariantMap))) == 0;
    const QString command = isStatus ? QString() : QStringLiteral("config load");
    const QByteArray body = reply->readAll();
    if (reply->error() != QNetworkReply::NoError) {
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        failCommand(command, QStringLiteral("HTTP %1: %2").arg(status).arg(reply->errorString()));
        reply->deleteLater();
        setBusy(false);
        return;
    }

    const QJsonDocument doc = QJsonDocument::fromJson(body);
    if (!doc.isObject()) {
        failCommand(command, QStringLiteral("Invalid JSON response"));
        reply->deleteLater();
        setBusy(false);
        return;
    }

    setLastError(QString());
    const QVariantMap map = doc.object().toVariantMap();
    if (isStatus) {
        emit statusReceived(map);
    } else {
        emit configReceived(map);
    }
    reply->deleteLater();
    setBusy(false);
}

void CubeJClient::failCommand(const QString &command, const QString &error)
{
    setLastError(error);
    if (!command.isEmpty()) {
        emit commandFailed(command, error);
    }
}

void CubeJClient::handleTextReply(QNetworkReply *reply, const QString &name)
{
    const QByteArray body = reply->readAll();
    if (reply->error() != QNetworkReply::NoError) {
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        failCommand(name, QStringLiteral("HTTP %1: %2").arg(status).arg(reply->errorString()));
    } else {
        setLastError(QString());
        emit logReceived(name, QString::fromUtf8(body));
    }
    reply->deleteLater();
    setBusy(false);
}

QByteArray CubeJClient::formEncode(const QVariantMap &values)
{
    QByteArray body;
    for (auto it = values.cbegin(); it != values.cend(); ++it) {
        if (!body.isEmpty()) {
            body += '&';
        }
        body += QUrl::toPercentEncoding(it.key());
        body += '=';
        body += QUrl::toPercentEncoding(it.value().toString());
    }
    return body;
}
