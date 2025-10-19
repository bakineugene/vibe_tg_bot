#ifndef TELEGRAMBOT_H
#define TELEGRAMBOT_H

#include <QObject>
#include <QNetworkAccessManager>
#include <QMap>
#include <QTimer>
#include <QJsonDocument>
#include <QJsonObject>

class TelegramBot : public QObject
{
    Q_OBJECT

public:
    explicit TelegramBot(const QString &token, QObject *parent = nullptr);

    void start();

private slots:
    void onRequestFinished(QNetworkReply *reply);
    void onTimerExpired(qint64 userId);

private:
    QString m_token;
    QNetworkAccessManager m_networkManager;
    QMap<qint64, QTimer*> m_timers;

    void sendMessage(qint64 chatId, const QString &text);
    void processUpdate(const QJsonObject &update);
    bool startTimer(qint64 userId, qint64 chatId, int seconds, const QString &durationStr);
    void cancelTimer(qint64 userId, qint64 chatId);
    int parseTimeString(const QString &timeStr);
};

#endif // TELEGRAMBOT_H
