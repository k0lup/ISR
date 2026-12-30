#ifndef NETMANAGER_H
#define NETMANAGER_H

#include <QObject>
#include <QTcpSocket>
#include <QTextCodec>

#include "Services/NETManager/netStruct.h"
#include "Services/Settings/settingsstore.h"

class NETManager : public QObject
{
    Q_OBJECT
public:
    explicit NETManager(const SettingsStore& settings, QObject *parent = nullptr);
public slots:
    void sendMessageToPris(const NETPrisMessage& message);
    void sendMessageToProt(const NETProtMessage& message);

    void onPrisAnwer();
signals:
    void sendMessageFromPris(const NETPrisMessage& message);
    void failed(const QString& error_message);
private:
    struct ConnectInfo
    {
        QString ip;
        int port;
    };

    enum class State
    {
        Initialization,
        Ready,
        Error
    };

    struct POR {
        quint16 len_por;
        quint8  adr_to;
        quint8  adr_from;
        qint16  num_por;
        quint8  dop1;
        quint8  dop2;
        quint16 len_art;
        quint8  kind_of_work;
        quint8  sort_of_work;
        quint16 len_cort;
        quint8  atom_type;
        quint8  atom_quant;
        QByteArray body;

        void clear() {
            len_por = adr_to = adr_from = num_por = dop1 = dop2 = len_art = kind_of_work = sort_of_work = len_cort = atom_type = atom_quant = 0;
            body.clear();
        }

        NetMessageCode getCode() const {
            NetMessageCode code;
            code.kind_of_work = kind_of_work;
            code.sort_of_work = sort_of_work;
            code.atom_type = atom_type;
            return code;
        }

        NETPrisMessage getPrisMessage() const {
            NETPrisMessage message;
            message.message_type = getCode();

            #if defined(Q_OS_LINUX)
            message.message = QTextCodec::codecForName("UTF-8")->toUnicode(body);
            #elif defined(Q_OS_WIN)
            message.message = QTextCodec::codecForName("Windows-1251")->toUnicode(body);
            #endif

            return message;
        }
    };

private:
    void setNetworkConnections();
    void onAttemptConnectionFinished();
    void setState(const State new_state);
    QString getStateName(const State state) const;
    QString bytesToString(const QByteArray& bytes) const;
    POR parseBytes(const QByteArray& bytes, QStringList& error_messages);
private slots:
    void onFailedDetected(const QString& message);
private:
    QTcpSocket* pris_socket_ = nullptr;
    QTcpSocket* prot_socket_ = nullptr;

    ConnectInfo pris_connect_info;
    ConnectInfo prot_connect_info;

    State state_ = State::Initialization;

    const SettingsStore& settings_;
    QByteArray pris_buffer_;
#if defined(Q_OS_LINUX)
    const static int POR_SIZE = 14;
#elif defined(Q_OS_WIN)
    const static int POR_SIZE = 16;
#endif
    const static QMap<NetMessageCode, QString> MESSAGES_FROM_PRIS_CODES;
};

#endif // NETMANAGER_H
