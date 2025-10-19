#include <QCoreApplication>
#include <QProcessEnvironment>

#include "telegrambot.h"

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);

    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    QString botToken = env.value("BOT_TOKEN");

    if (botToken.isEmpty()) {
        qCritical() << "Ошибка: Переменная окружения BOT_TOKEN не задана!";
        return 1;
    }

    TelegramBot bot(botToken);
    bot.start();

    return app.exec();
}
