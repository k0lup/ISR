#include "netmanager.h"
#include <QTimer>
#include <QDataStream>
#include <QtEndian>

#include <Logger/logger.h>
#include "logging_categories.h"

const QMap<NetMessageCode, QString> NETManager::MESSAGES_FROM_PRIS_CODES = {
    {PrisCodes::CommandSuccess,                 "Команда успешно выполнена"},
    {PrisCodes::CommandFailed,                  "Нештатное завершение команды"},
    {PrisCodes::Busy,                           "ПРИС занят"},
    {PrisCodes::SessionEnd,                     "Завершение сеанса работы ИСР"},
    {PrisCodes::CreatePartitionSuccess,         "Раздел успешно создан"},
    {PrisCodes::CreatePartitionFailed,          "Ошибка создания раздела"},
    {PrisCodes::StartPartition,                 "Запрос на загрузку раздела (ПУСК_РАЗД)"},
    {PrisCodes::ClosePartitionSuccess,          "Раздел успешно завершён"},
    {PrisCodes::ClosePartitionFailed,           "Ошибка завершения раздела: имеются незавершённые ЦГ"},
    {PrisCodes::InitializeWithoutCheckpoint,    "Инициализация без сохранения и восстановления КТ"},
    {PrisCodes::InitializeWithRestore,          "Инициализация с восстановлением КТ без сохранения"},
    {PrisCodes::InitializeWithSave,             "Инициализация с сохранением КТ без восстановления"},
    {PrisCodes::InitializeWithSaveAndRestore,    "Инициализация с сохранением и восстановлением КТ"},
    {PrisCodes::SaveCheckpoint,                 "Запрос на сохранение контрольной точки"},
    {PrisCodes::OpenDocument,                   "Запрос на открытие документа (ЭД)"},
    {PrisCodes::NavigateToSection,              "Запрос на переход к секции (НА_СР)"},
    {PrisCodes::ProtocolNameSuccess,            "Имя протокола успешно принято"},
    {PrisCodes::ProtocolNameFailed,             "Ошибка при передаче имени протокола"},
    {PrisCodes::CurrentDirectory,               "Получен текущий каталог"}
};

NETManager::NETManager(const SettingsStore& settings, QObject *parent) : QObject(parent), settings_(settings)
{
    qCInfo(logNet) << "Вызван конструктор NETManager";
    pris_socket_ = new QTcpSocket(this);
    prot_socket_ = new QTcpSocket(this);

    pris_connect_info.ip = settings.snapshot().ip_server;
    pris_connect_info.port = settings.snapshot().pris_port;

    prot_connect_info.ip = settings.snapshot().ip_server;
    prot_connect_info.port = settings.snapshot().prot_port;


    setNetworkConnections();

    QObject::connect(this, &NETManager::failed, this, &NETManager::onFailedDetected);
    QObject::connect(pris_socket_, &QTcpSocket::readyRead, this, &NETManager::onPrisAnwer);
    qCInfo(logNet) << "Завершен конструктор NETManager";
}

void NETManager::setNetworkConnections()
{
    qCInfo(logNet) << "Вызван метод setNetworkConnections()";

    if (state_ != State::Initialization) {
        emit failed("Вызван метод подключение к серверу в недопустимом состоянии!");
    }

    if (pris_socket_->state() != QAbstractSocket::ConnectedState || prot_socket_->state() != QAbstractSocket::ConnectedState) {
        QTimer* timer = new QTimer(this);
        timer->setInterval(1000);

        QObject::connect(timer, &QTimer::timeout, this, [this, timer, attempts = 0]() mutable {
            ++attempts;


            if (pris_socket_->state() != QAbstractSocket::ConnectedState) {
                qCInfo(logNet) << QString("Пытаюсь установить соединение с PRIS (%1 : %2)").arg(pris_connect_info.ip).arg(pris_connect_info.port);
                pris_socket_->connectToHost(pris_connect_info.ip, pris_connect_info.port);
            }

            if (prot_socket_->state() != QAbstractSocket::ConnectedState) {
                qCInfo(logNet) << QString("Пытаюсь установить соединение с PROT (%1 : %2)").arg(prot_connect_info.ip).arg(prot_connect_info.port);
                prot_socket_->connectToHost(prot_connect_info.ip, prot_connect_info.port);
            }

            if (pris_socket_->state() == QAbstractSocket::ConnectedState && prot_socket_->state() == QAbstractSocket::ConnectedState) {
                qCInfo(logNet) << QString("Соединение успешно установлено!");
                timer->stop();
                timer->deleteLater();
                onAttemptConnectionFinished();
                return;
            }
            if (attempts >= 5) {
                qCWarning(logNet) << "Не удалось установить соединение";
                timer->stop();
                timer->deleteLater();
                onAttemptConnectionFinished();
                return;
            }
        });
    }

    qCInfo(logNet) << "Завершен метод setNetworkConnections()";
}

void NETManager::onAttemptConnectionFinished()
{
    qCInfo(logNet) << "Вызван метод onAttemptConnectionFinished()";
    if (pris_socket_->state() != QAbstractSocket::ConnectedState || prot_socket_->state() != QAbstractSocket::ConnectedState) {
        if (pris_socket_->state() != QAbstractSocket::ConnectedState) {
            QString error_message = QString("Не удалось подключиться к серверу %1 по порту %2 (ПРИС)").arg(pris_connect_info.ip).arg(pris_connect_info.port);
            qCCritical(logNet) << error_message;
            emit failed(error_message);
        }

        if (prot_socket_->state() != QAbstractSocket::ConnectedState) {
            QString error_message = QString("Не удалось подключиться к серверу %1 по порту %2 (ПРОТ)").arg(prot_connect_info.ip).arg(prot_connect_info.port);
            qCCritical(logNet) << error_message;
            emit failed(error_message);
        }
        return;
    }

    setState(State::Ready);
    qCInfo(logNet) << "Завершен метод onAttemptConnectionFinished()";
}

void NETManager::setState(const State new_state)
{
    qCInfo(logNet) << QString("Переходим из состояния %1 в состояние %2").arg(getStateName(state_)).arg(getStateName(new_state));

    state_ = new_state;
}

QString NETManager::getStateName(const State state) const
{
    switch (state) {
    case State::Initialization  : return "Initialization";
    case State::Ready           : return "Ready";
    case State::Error           : return "Error";
    }
}

void NETManager::onFailedDetected(const QString& message)
{
    qCCritical(logNet) << "Критическая ошибка: " + message;
    setState(State::Error);
}

void NETManager::sendMessageToPris(const NETPrisMessage& message)
{

}

void NETManager::sendMessageToProt(const NETProtMessage& message)
{

}

void NETManager::onPrisAnwer()
{   
    QByteArray bytes = pris_socket_->readAll();
    qCInfo(logNet) << "Получены следующией байты:\n" + bytesToString(bytes);
    if (state_ != State::Ready) {
        QString error_message = QString("Получено сообщение в недопустимом состоянии {%1}").arg(getStateName(state_));
        qCCritical(logNet) << error_message;
        emit failed(error_message);
        return;
    }
    pris_buffer_.append(bytes);
    while (pris_buffer_.size() >= 2) {
        const quint16 len_por =
                    qFromLittleEndian<quint16>(pris_buffer_.constData());

        if (len_por < POR_SIZE) {
            QString error_message = QString("Недопустимая длина порции: %1. Ожидается не меньше %2.").arg(len_por).arg(POR_SIZE);
            qCCritical(logNet) << error_message;
            emit failed(error_message);
            return;
        }

        if (pris_buffer_.size() < len_por) {
            return;
        }

        QByteArray message = pris_buffer_.mid(0, len_por);
        qCInfo(logNet) << "Ведем разбор следующего сообщения:\n" + bytesToString(bytes);
        pris_buffer_.remove(0, len_por);
        QStringList error_messages;
        POR por = parseBytes(bytes, error_messages);
        if (!error_messages.isEmpty()) {
            QString error_message = "При разборе полученного сообщения от ПРИС были обнаружены ошибки:\n" + error_messages.join("\n");
            qCCritical(logNet) << error_messages;
            emit failed(error_message);
            return;
        }
        qCInfo(logNet) << QString("Получено сообщение: %1").arg(MESSAGES_FROM_PRIS_CODES.value(por.getCode()));
        NETPrisMessage pris_answer = por.getPrisMessage();
        qCInfo(logNet) << QString("Отправляем сигнал sendMessageFromPris(%1)").arg(pris_answer.toString());
        emit sendMessageFromPris(pris_answer);
    }
    //получение ответа от ПРИС

}

NETManager::POR NETManager::parseBytes(const QByteArray& bytes, QStringList& error_messages) {
    POR result;
    error_messages.clear();
    if (bytes.size() < POR_SIZE) {
        QString error_message = QString("В сообщении\n%1\nполучено %2 байт при ожидаемом количестве - не менее %3").arg(bytesToString(bytes)).arg(bytes.size()).arg(POR_SIZE);
        error_messages.append(error_message);
        return result;
    }

    QDataStream stream(bytes);
    stream.setByteOrder(QDataStream::LittleEndian);

    stream  >> result.len_por
            >> result.adr_to
            >> result.adr_from
            >> result.num_por
        #ifdef Q_OS_WIN
            >> result.dop1
            >> result.dop2
        #endif
            >> result.len_art
            >> result.kind_of_work
            >> result.sort_of_work
            >> result.len_cort
            >> result.atom_type
            >> result.atom_quant;

    if (stream.status() != QDataStream::Ok) {
        QString error_message = QString("Ошибка преобразования данных в структуру POR");
        error_messages.append(error_message);
        result.clear();
        return result;
    }

    if (result.len_por != bytes.size()) {
        QString error_message = QString("Неверное значение lenPor: %1. Ожидаемое значение: %2").arg(result.len_por).arg(bytes.size());
        error_messages.append(error_message);
        result.clear();
        return result;
    }

    if (result.atom_quant != 1) {
        QString error_message = QString("Неверное значение atomQuant: %1. Ожидаемое значение: %2").arg(result.atom_quant).arg(1);
        error_messages.append(error_message);
        result.clear();
        return result;
    }

    if (result.len_por != POR_SIZE + result.len_cort) {
        QString error_message = QString("Неверное значение lenPor: %1. Ожидаемое значение: %2").arg(result.len_por).arg(POR_SIZE + result.len_cort);
        error_messages.append(error_message);
        result.clear();
        return result;
    }

    if (!MESSAGES_FROM_PRIS_CODES.contains(result.getCode())) {
        QString error_message = QString("Недопустимая комбинация род-сорт-тип: %1").arg(result.getCode().toString());
        error_messages.append(error_message);
        result.clear();
        return result;
    }

    result.body = bytes.mid(POR_SIZE, result.len_cort);

    return result;
}
