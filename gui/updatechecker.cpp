#include "updatechecker.h"

#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>
#include <QVector>

namespace arena {

namespace {

// "v2.0.15-beta" -> {2, 0, 15}. Only the leading dotted number is used.
QVector<int> versionParts(const QString& text) {
    QString value = text.trimmed();
    if (value.startsWith(QLatin1Char('v'), Qt::CaseInsensitive)) value.remove(0, 1);
    int end = 0;
    while (end < value.size()
           && (value.at(end).isDigit() || value.at(end) == QLatin1Char('.'))) {
        ++end;
    }
    value.truncate(end);

    QVector<int> parts;
    const auto chunks = value.split(QLatin1Char('.'), Qt::SkipEmptyParts);
    for (const QString& chunk : chunks) {
        bool ok = false;
        const int number = chunk.toInt(&ok);
        if (!ok) break;
        parts.append(number);
    }
    return parts;
}

} // namespace

UpdateChecker::UpdateChecker(QObject* parent) : QObject(parent) {
    network_ = new QNetworkAccessManager(this);
}

bool UpdateChecker::isNewer(const QString& candidate, const QString& current) {
    const QVector<int> newer = versionParts(candidate);
    const QVector<int> older = versionParts(current);
    const int count = qMax(newer.size(), older.size());
    for (int i = 0; i < count; ++i) {
        const int a = i < newer.size() ? newer.at(i) : 0;
        const int b = i < older.size() ? older.at(i) : 0;
        if (a != b) return a > b;
    }
    return false;
}

void UpdateChecker::check(bool manual) {
    QNetworkRequest request(QUrl(QStringLiteral(
        "https://api.github.com/repos/nkralev76-hue/ArenaGUI-2.0/releases/latest")));
    request.setHeader(QNetworkRequest::UserAgentHeader,
                      QStringLiteral("ArenaGUI/%1").arg(QCoreApplication::applicationVersion()));
    request.setRawHeader("Accept", "application/vnd.github+json");
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::NoLessSafeRedirectPolicy);
    request.setTransferTimeout(12000);

    QNetworkReply* reply = network_->get(request);
    connect(reply, &QNetworkReply::finished, this,
            [this, reply, manual]() { handleReply(reply, manual); });
}

void UpdateChecker::handleReply(QNetworkReply* reply, bool manual) {
    reply->deleteLater();

    if (reply->error() != QNetworkReply::NoError) {
        QString message = reply->errorString();
        const QVariant status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute);
        if (status.isValid()) message = tr("HTTP %1: %2").arg(status.toInt()).arg(message);
        emit checkFailed(message, manual);
        return;
    }

    QJsonParseError parseError{};
    const QJsonDocument document = QJsonDocument::fromJson(reply->readAll(), &parseError);
    if (!document.isObject()) {
        emit checkFailed(tr("Unexpected response from GitHub."), manual);
        return;
    }

    const QJsonObject release = document.object();
    const QString tag = release.value(QStringLiteral("tag_name")).toString().trimmed();
    const QString releaseUrl = release.value(QStringLiteral("html_url")).toString();
    if (tag.isEmpty()) {
        emit checkFailed(tr("The latest release has no version tag."), manual);
        return;
    }

    QString downloadUrl;
    const QJsonArray assets = release.value(QStringLiteral("assets")).toArray();
    for (const QJsonValue& value : assets) {
        const QJsonObject asset = value.toObject();
        const QString name = asset.value(QStringLiteral("name")).toString();
        if (name.endsWith(QStringLiteral("-win64.zip"), Qt::CaseInsensitive)) {
            downloadUrl = asset.value(QStringLiteral("browser_download_url")).toString();
            break;
        }
    }
    if (downloadUrl.isEmpty()) downloadUrl = releaseUrl;

    const QString current = QCoreApplication::applicationVersion();
    if (!isNewer(tag, current)) {
        emit upToDate(current, manual);
        return;
    }

    emit updateAvailable(tag, releaseUrl, downloadUrl,
                         release.value(QStringLiteral("body")).toString(), manual);
}

} // namespace arena
