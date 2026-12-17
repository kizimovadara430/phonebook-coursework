#include "postgres.h"
#include <QCoreApplication>
#include <iostream>
int main(int argc,char** argv) {
    QCoreApplication app(argc,argv);
    if(qEnvironmentVariable("PGDATABASE")!="phonebook_ci") return 2;
    PostgresStorage db;
    PhoneBook book(db);
    if(!book.find("").empty()) return 3;
    Contact a{"Анна","Белова","","Петербург","29.02.2000","anna1@mail.ru",
              {{"рабочий","88121234567"},{"домашний","89000000000"}}};
    book.add(a);
    PhoneBook copy(db);
    if(copy.at(0).phones.size()!=2 || copy.at(0).birth!=a.birth) return 4;
    a.birth.clear(); a.first="Елена"; a.phones.pop_back();
    copy.edit(0,a);
    PhoneBook edited(db);
    if(edited.at(0).first!=a.first || !edited.at(0).birth.empty() || edited.at(0).phones.size()!=1) return 5;
    edited.remove(0);
    if(!db.load().empty()) return 6;
    std::cout<<"PostgreSQL OK\n";
}
