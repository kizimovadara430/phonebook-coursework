#pragma once
#include "book.h"
#include <QSqlDatabase>

class PostgresStorage final : public Storage {
    QSqlDatabase db;
public:
    PostgresStorage();
    Contacts load() override;
    void save(const Contacts&) override;
};
