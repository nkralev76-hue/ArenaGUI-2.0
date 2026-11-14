// Persistent engine registry (JSON in the app config directory).
#pragma once

#include "engineworker.h"

#include <QObject>
#include <QVector>
#include <QString>

namespace arena {

class EngineRegistry : public QObject {
    Q_OBJECT
public:
    explicit EngineRegistry(QObject* parent = nullptr);

    const QVector<EngineProfile>& engines() const { return engines_; }
    EngineProfile* find(const QString& id);
    QString add(const EngineProfile& profile);
    void update(const EngineProfile& profile);
    void remove(const QString& id);
    void load();
    void save() const;
    void ensureDefaults();
    QString bundledEnginePath() const;

signals:
    void changed();

private:
    QVector<EngineProfile> engines_;
    QString storagePath() const;
};

} // namespace arena
