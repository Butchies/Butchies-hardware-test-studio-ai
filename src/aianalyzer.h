#pragma once
#include <QJsonArray>
#include <QNetworkAccessManager>
#include <QObject>
#include <QVariantMap>

class Database;

// "KI" des Programms:
//  1. Eingebaute deutsche Wissensbasis für Windows-Ereignisse und Regeln für Messwerte (läuft immer, offline)
//  2. Optional: lokale KI (OpenAI-kompatibler Server, z. B. Ollama/llama.cpp) für freie Analysen
class AiAnalyzer : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString aiUrl READ aiUrl WRITE setAiUrl NOTIFY settingsChanged)
    Q_PROPERTY(QString aiModel READ aiModel WRITE setAiModel NOTIFY settingsChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
public:
    explicit AiAnalyzer(Database *db, QObject *parent = nullptr);

    QString aiUrl() const;
    void setAiUrl(const QString &u);
    QString aiModel() const;
    void setAiModel(const QString &m);
    bool busy() const { return m_busy; }

    Q_INVOKABLE QVariantMap explain(const QString &provider, int id, const QString &level,
                                    const QString &message) const;
    // Fasst einen Testlauf zusammen (Ergebnisse, Vergleich mit früheren Läufen, Ereignisse)
    QString summarize(qint64 runId, QString *verdict);
    Q_INVOKABLE QString runPrompt(qint64 runId);
    Q_INVOKABLE void askLocal(const QString &prompt);

signals:
    void answered(const QString &text);
    void failed(const QString &message);
    void busyChanged();
    void settingsChanged();

private:
    Database *m_db;
    QJsonArray m_kb;
    QNetworkAccessManager m_net;
    bool m_busy = false;
};
