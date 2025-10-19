#include "telegrambot.h"
#include <QDebug>
#include <QUrlQuery>
#include <QEventLoop>
#include <QNetworkReply>
#include <QJsonArray>

TelegramBot::TelegramBot(const QString &token, QObject *parent)
    : QObject(parent), m_token(token)
{
    connect(&m_networkManager, &QNetworkAccessManager::finished,
            this, &TelegramBot::onRequestFinished);
}

void TelegramBot::start()
{
    while (true) {
        QNetworkRequest request(QString("https://api.telegram.org/bot%1/getUpdates").arg(m_token));
        QNetworkReply *reply = m_networkManager.get(request);

        // Ожидание ответа (синхронный режим для простоты)
        QEventLoop loop;
        connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
        loop.exec();

        if (reply->error() == QNetworkReply::NoError) {
            QByteArray data = reply->readAll();
            QJsonDocument doc = QJsonDocument::fromJson(data);
            if (doc.isObject()) {
                QJsonObject obj = doc.object();
                if (obj["ok"].toBool() && obj["result"].isArray()) {
                    QJsonArray updates = obj["result"].toArray();
                    for (const QJsonValue &updateVal : updates) {
                        processUpdate(updateVal.toObject());
                    }
                }
            }
        }
        reply->deleteLater();
    }
}

void TelegramBot::onRequestFinished(QNetworkReply *reply)
{
    if (reply->error() != QNetworkReply::NoError) {
        qDebug() << "Network error:" << reply->errorString();
    }
    reply->deleteLater();
}

void TelegramBot::sendMessage(qint64 chatId, const QString &text)
{
    QUrlQuery query;
    query.addQueryItem("chat_id", QString::number(chatId));
    query.addQueryItem("text", text);

    QNetworkRequest request(QString("https://api.telegram.org/bot%1/sendMessage").arg(m_token));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");

    m_networkManager.post(request, query.toString(QUrl::FullyEncoded).toUtf8());
}

void TelegramBot::processUpdate(const QJsonObject &update)
{
    if (!update["message"].isObject())
        return;

    QJsonObject message = update["message"].toObject();
    qint64 userId = message["from"].toObject()["id"].toDouble();
    qint64 chatId = message["chat"].toObject()["id"].toDouble();

    if (!message["text"].isString())
        return;

    QString text = message["text"].toString();

    if (text.startsWith("/timer ")) {
        QString timeStr = text.mid(7);
        int seconds = parseTimeString(timeStr);
        if (seconds > 0) {
            QString durationStr = QString("%1 %2")
                    .arg(seconds)
                    .arg(seconds == 1 ? "секунда!" : (seconds < 5 ? "секунды!" : "секунд"));
            startTimer(userId, chatId, seconds, durationStr);
        } else {
            sendMessage(chatId, "Некорректный формат времени. Используйте /timer 10s, /timer 5m или /timer 1h");
        }
    } else if (text == "/cancel") {
        cancelTimer(userId, chatId);
    }
}

void TelegramBot::onTimerExpired(qint64 userId)
{
    // При истечении таймера отправляем сообщение пользователю
    // (предполагается, что у нас есть chatId для userId)
    // В реальной реализации нужно хранить chatId вместе с таймером
    qint64 chatId = userId; // Временное решение (лучше хранить chatId отдельно)
    sendMessage(chatId, "Время вышло!");

    // Удаляем таймер из хранилища
    if (m_timers.contains(userId)) {
        m_timers[userId]->deleteLater();
        m_timers.remove(userId);
    }
}

bool TelegramBot::startTimer(qint64 userId, qint64 chatId, int seconds, const QString &durationStr)
{
    // Отмена предыдущего таймера, если есть
    if (m_timers.contains(userId)) {
        m_timers[userId]->deleteLater();
        m_timers.remove(userId);
    }

    QTimer *timer = new QTimer(this);
    timer->setSingleShot(true);
    timer->setInterval(seconds * 1000);

    connect(timer, &QTimer::timeout, [=]() {
        sendMessage(chatId, "Время вышло!");
        m_timers.remove(userId);
        timer->deleteLater();
    });

    m_timers[userId] = timer;
    timer->start();

    sendMessage(chatId, QString("Таймер на %1 установлен").arg(durationStr));
    return true;
}

void TelegramBot::cancelTimer(qint64 userId, qint64 chatId)
{
    if (m_timers.contains(userId)) {
        m_timers[userId]->stop();
        m_timers[userId]->deleteLater();
        m_timers.remove(userId);
        sendMessage(chatId, "Таймер отменён");
    } else {
        sendMessage(chatId, "Нет активного таймера");
    }
}

int TelegramBot::parseTimeString(const QString &timeStr)
{
    if (timeStr.isEmpty())
        return -1;

    int value = timeStr.left(timeStr.length() - 1).toInt();
    QString unit = timeStr.right(1);

    if (value <= 0)
        return -1;

    if (unit == "s")
        return value;
    else if (unit == "m")
        return value * 60;
    else if (unit == "h")
        return value * 3600;

    return -1; // Неизвестная единица
}
