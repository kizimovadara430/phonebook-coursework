#include "book.h"
#include <iostream>
#include <stdexcept>
#ifdef _WIN32
#include <windows.h>
#endif
using namespace std;
static string ask(string label) {
    cout<<label<<"> ";
    string s;
    if(!getline(cin,s)) throw ios_base::failure("EOF");
    return s;
}
static size_t indexOf(const string& s) {
    if(s.empty() || s.find_first_not_of("0123456789")!=string::npos || stoul(s)==0)
        throw invalid_argument("Введите положительное число");
    return stoul(s)-1;
}
static Contact readContact() {
    Contact c;
    c.first=ask("Имя");
    c.last=ask("Фамилия");
    c.middle=ask("Отчество");
    c.address=ask("Адрес");
    c.birth=ask("Дата рождения ДД.ММ.ГГГГ");
    c.email=ask("Email");
    vector<string> types={"рабочий","домашний","служебный"};
    while(true) {
        auto type=ask("1 рабочий, 2 домашний, 3 служебный, Enter завершить");
        if(type.empty()) break;
        c.phones.push_back({types.at(indexOf(type)),ask("Номер")});
    }
    return c;
}
int main() try {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif
    FileStorage file("contacts.db");
    PhoneBook book(file);
    while(true) try {
        auto cmd=ask("1 Список  2 Добавить  3 Заменить  4 Удалить  5 Поиск и сортировка  0 Выход");
        if(cmd=="0") break;
        if(cmd=="1" || cmd=="5") {
            string query;
            int column=0;
            bool desc=false;
            if(cmd=="5") {
                query=ask("Введите слова через пробел");
                auto n=indexOf(ask("1 Фамилия 2 Имя 3 Отчество 4 Адрес 5 Дата 6 Почта 7 Телефоны"));
                if(n>6) throw invalid_argument("Выберите от 1 до 7");
                column=int(n);
                desc=ask("По убыванию? 1 — да")=="1";
            }
            for(auto id:book.find(query,column,desc)) {
                cout<<id+1;
                for(auto& f:book.at(id).fields()) cout<<" | "<<f;
                cout<<'\n';
            }
            continue;
        }
        if(cmd=="2") book.add(readContact());
        else if(cmd=="3" || cmd=="4") {
            auto id=indexOf(ask("Номер строки из первого столбца"));
            for(auto& f:book.at(id).fields()) cout<<f<<" | ";
            cout<<'\n';
            if(cmd=="3") book.edit(id,readContact());
            else if(ask("Для удаления введите 1")=="1") book.remove(id);
            else continue;
        } else continue;
        cout<<"Сохранено\n";
    } catch(const ios_base::failure&) { break; }
      catch(const exception& e) { cerr<<"Ошибка ввода или записи: "<<e.what()<<'\n'; }
    return 0;
} catch(const exception& e) { cerr<<e.what()<<'\n'; return 1; }
