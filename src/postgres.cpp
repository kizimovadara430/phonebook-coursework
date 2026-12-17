#include "postgres.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <stdexcept>

static void execute(QSqlQuery& q,const QString& sql) {
    if(!q.exec(sql)) throw std::runtime_error(q.lastError().text().toStdString());
}
PostgresStorage::PostgresStorage():db(QSqlDatabase::addDatabase("QPSQL")) {
    if(!db.isValid()) throw std::runtime_error("Драйвер QPSQL не найден");
    db.setHostName(qEnvironmentVariable("PGHOST","localhost"));
    db.setPort(qEnvironmentVariable("PGPORT","5432").toInt());
    db.setDatabaseName(qEnvironmentVariable("PGDATABASE","phonebook"));
    db.setUserName(qEnvironmentVariable("PGUSER","postgres"));
    db.setPassword(qEnvironmentVariable("PGPASSWORD"));
    if(!db.open()) throw std::runtime_error(db.lastError().text().toStdString());
    QSqlQuery q(db);
    execute(q,"CREATE TABLE IF NOT EXISTS pb_contact (id INTEGER PRIMARY KEY, first_name TEXT NOT NULL,"
              "last_name TEXT NOT NULL, middle_name TEXT, address TEXT, birth DATE, email TEXT NOT NULL)");
    execute(q,"CREATE TABLE IF NOT EXISTS pb_phone (owner_id INTEGER REFERENCES pb_contact(id) ON DELETE CASCADE,"
              "pos INTEGER, kind TEXT NOT NULL, number TEXT NOT NULL, PRIMARY KEY(owner_id,pos))");
}
Contacts PostgresStorage::load() {
    QSqlQuery q(db);
    execute(q,"SELECT c.id,first_name,last_name,middle_name,address,to_char(birth,'DD.MM.YYYY'),email,kind,number "
              "FROM pb_contact c LEFT JOIN pb_phone p ON c.id=p.owner_id ORDER BY c.id,p.pos");
    Contacts result;
    int prev=0;
    auto str=[&](int i){return q.value(i).toString().toStdString();};
    while(q.next()) {
        int id=q.value(0).toInt();
        if(result.empty() || id!=prev) result.push_back({str(1),str(2),str(3),str(4),str(5),str(6),{}});
        if(!q.value(7).isNull()) result.back().phones.push_back({str(7),str(8)});
        prev=id;
    }
    if(q.lastError().isValid()) throw std::runtime_error(q.lastError().text().toStdString());
    return result;
}
void PostgresStorage::save(const Contacts& list) {
    if(!db.transaction()) throw std::runtime_error(db.lastError().text().toStdString());
    try {
        QSqlQuery q(db);
        // Only the two application tables are used. The application is single-user.
        execute(q,"DELETE FROM pb_contact");
        int id=0;
        for(auto& c:list) {
            if(!q.prepare("INSERT INTO pb_contact(id,first_name,last_name,middle_name,address,birth,email) "
                          "VALUES(?,?,?,?,?,to_date(NULLIF(?,''),'DD.MM.YYYY'),?)"))
                throw std::runtime_error(q.lastError().text().toStdString());
            q.addBindValue(++id);
            for(auto p:{&c.first,&c.last,&c.middle,&c.address,&c.birth,&c.email})
                q.addBindValue(QString::fromStdString(*p));
            if(!q.exec()) throw std::runtime_error(q.lastError().text().toStdString());
            int pos=0;
            for(auto& p:c.phones) {
                if(!q.prepare("INSERT INTO pb_phone(owner_id,pos,kind,number) VALUES(?,?,?,?)"))
                    throw std::runtime_error(q.lastError().text().toStdString());
                q.addBindValue(id);
                q.addBindValue(++pos);
                q.addBindValue(QString::fromStdString(p.type));
                q.addBindValue(QString::fromStdString(p.number));
                if(!q.exec()) throw std::runtime_error(q.lastError().text().toStdString());
            }
        }
        if(!db.commit()) throw std::runtime_error(db.lastError().text().toStdString());
    } catch(...) { db.rollback(); throw; }
}
