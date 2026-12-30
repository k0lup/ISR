#ifndef NETSTRUCT_H
#define NETSTRUCT_H
#include <QString>


struct NetMessageCode {
    quint8  kind_of_work;
    quint8  sort_of_work;
    quint8  atom_type;

    bool operator==(const NetMessageCode& other) const
    {
        return kind_of_work == other.kind_of_work &&
                sort_of_work == other.sort_of_work &&
                atom_type == other.atom_type;
    }

    QString toString() const {
        return QString("%1-%2-%3").arg(kind_of_work).arg(sort_of_work).arg(atom_type);
    }
};

namespace PrisCodes {

    // ==================================================
    // Исходящие запросы ИСР
    // ==================================================

    constexpr NetMessageCode SendCommand             {1, 1, 1};
    constexpr NetMessageCode SendDirectoryList       {1, 1, 2};
    constexpr NetMessageCode SendProtocolName        {1, 1, 3};
    constexpr NetMessageCode CreatePartition         {1, 1, 4};
    constexpr NetMessageCode ClosePartition          {1, 1, 5};
    constexpr NetMessageCode RequestCurrentDirectory {1, 1, 6};
    constexpr NetMessageCode CallInAuto               {1, 1, 9};


    // ==================================================
    // Результаты выполнения команды
    // ==================================================

    constexpr NetMessageCode CommandSuccess {1, 2, 0};
    constexpr NetMessageCode CommandFailed  {1, 2, 1};
    constexpr NetMessageCode Busy           {1, 2, 2};


    // ==================================================
    // Завершение сеанса ИСР
    // ==================================================

    constexpr NetMessageCode SessionEnd {1, 3, 0};


    // ==================================================
    // Результаты создания раздела
    // ==================================================

    constexpr NetMessageCode CreatePartitionSuccess {1, 4, 0};
    constexpr NetMessageCode CreatePartitionFailed  {1, 4, 1};


    // ==================================================
    // Инициативная команда ПУСК_РАЗД
    // ==================================================

    constexpr NetMessageCode StartPartition        {1, 5, 0};
    constexpr NetMessageCode StartPartitionFailed  {1, 5, 0};
    constexpr NetMessageCode StartPartitionSuccess {1, 5, 1};


    // ==================================================
    // Результаты закрытия раздела
    // ==================================================

    constexpr NetMessageCode ClosePartitionSuccess {1, 6, 0};
    constexpr NetMessageCode ClosePartitionFailed  {1, 6, 1};


    // ==================================================
    // Инициализация и контрольные точки
    // ==================================================

    constexpr NetMessageCode InitializeWithoutCheckpoint {1, 7, 0};
    constexpr NetMessageCode InitializeWithRestore       {1, 7, 1};
    constexpr NetMessageCode InitializeWithSave          {1, 7, 2};
    constexpr NetMessageCode InitializeWithSaveAndRestore{1, 7, 3};

    constexpr NetMessageCode SaveCheckpoint              {1, 7, 4};

    constexpr NetMessageCode RestoreCheckpointFailed     {1, 7, 1};
    constexpr NetMessageCode SaveCheckpointFailed        {1, 7, 2};


    // ==================================================
    // Инициативная команда ЭД
    // ==================================================

    constexpr NetMessageCode OpenDocument        {1, 8, 0};
    constexpr NetMessageCode OpenDocumentFailed  {2, 8, 0};
    constexpr NetMessageCode OpenDocumentSuccess {2, 8, 1};


    // ==================================================
    // Инициативная команда НА_СР
    // ==================================================

    constexpr NetMessageCode NavigateToSection        {1, 9, 0};
    constexpr NetMessageCode NavigateToSectionFailed  {2, 9, 0};
    constexpr NetMessageCode NavigateToSectionSuccess {2, 9, 1};


    // ==================================================
    // Результаты передачи имени протокола
    // ==================================================

    constexpr NetMessageCode ProtocolNameSuccess {1, 10, 0};
    constexpr NetMessageCode ProtocolNameFailed  {1, 10, 1};


    // ==================================================
    // Ответ на запрос текущего каталога
    // ==================================================

    constexpr NetMessageCode CurrentDirectory {2, 1, 6};

}

struct NETPrisMessage
{
    NetMessageCode message_type;

    QString message;

    QString toString() const {
        return message_type.toString() + " : '" + message + "'";
    }
};

struct NETPrisAnswer
{
    QString message;
};

struct NETProtMessage
{
    QString message;
};

#endif // NETSTRUCT_H
