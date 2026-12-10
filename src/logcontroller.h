#pragma once
#include <QObject>
#include <QVariantList>
#include <thread>

class Database;
class AiAnalyzer;

// Liest die Windows-Fehlerprotokolle, erklärt jeden Eintrag auf Deutsch und speichert alles in der Datenbank.
class LogController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList events READ events NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(QString summary READ summary NOTIFY changed)
    Q_PROPERTY(bool supported READ supported CONSTANT)
public:
    LogController(Database *db, AiAnalyzer *ai, QObject *parent = nullptr);
    ~LogController() override;

    QVariantList events() const { return m_events; }
    bool busy() const { return m_busy; }
    QString summary() const { return m_summary; }
    bool supported() const;

    Q_INVOKABLE void refresh(int days);
    Q_INVOKABLE QString promptFor(int index) const;
    Q_INVOKABLE QString promptOverall() const;

signals:
    void changed();

private:
    Database *m_db;
    AiAnalyzer *m_ai;
    QVariantList m_events;
    QString m_summary;
    bool m_busy = false;
    std::thread *m_thread = nullptr;
};
