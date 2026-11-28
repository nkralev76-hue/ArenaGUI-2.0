// Checks the project's GitHub releases for a newer ArenaGUI version.
#pragma once

#include <QObject>
#include <QString>

class QNetworkAccessManager;
class QNetworkReply;

namespace arena {

class UpdateChecker : public QObject {
    Q_OBJECT
public:
    explicit UpdateChecker(QObject* parent = nullptr);

    // Starts an asynchronous check. `manual` is echoed back in every signal so
    // callers can keep automatic checks silent.
    void check(bool manual);

    // True when `candidate` (e.g. "v2.0.15") is newer than `current`.
    static bool isNewer(const QString& candidate, const QString& current);

signals:
    void updateAvailable(const QString& version, const QString& releaseUrl,
                         const QString& downloadUrl, const QString& notes, bool manual);
    void upToDate(const QString& version, bool manual);
    void checkFailed(const QString& error, bool manual);

private:
    void handleReply(QNetworkReply* reply, bool manual);

    QNetworkAccessManager* network_ = nullptr;
};

} // namespace arena
