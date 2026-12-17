#include <chrono>
#include "book.h"
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <ctime>
using namespace std;
int checks=0;
void verify(bool ok) {
    ++checks;
    if(!ok) throw runtime_error("Failed check "+to_string(checks));
}
struct Broken:Storage {
    Contacts load() override {return {};}
    void save(const Contacts&) override {throw runtime_error("disk");}
};
int main(){
    Contact a{" Анна ","Яковлева","","ул. \"Мира\"","29.02.2000"," anna1 @ mail.ru ",{{"рабочий","88121234567"}}};
    auto valid=[](Contact c){
        try {Validator::check(c);return true;} catch(const invalid_argument&){return false;}
    };
    for(auto n:{"+78121234567","88121234567","+7(812)1234567","8(812)1234567","+7(812)123-45-67","8(812)123-45-67"}) {
        a.phones[0].number=n; verify(valid(a));
    }
    auto b=a;
    for(auto n:{"","-Оля","Ира-","2Анна","А!","Ан_на"}) {b.first=n;verify(!valid(b));}
    b=a; b.first="Ёж-2 А";verify(valid(b));
    for(auto d:{"29.02.1900","31.04.2000","00.12.1999","20.13.2000","01.01.9999","1.2.2000"}) {
        b.birth=d; verify(!valid(b));
    }
    time_t now=time(nullptr); char buf[16];
    strftime(buf,sizeof buf,"%d.%m.%Y",localtime(&now));
    b.birth=buf;verify(!valid(b));
    b=a; b.phones.clear();verify(!valid(b));
    b=a;b.phones[0].number="89123";verify(!valid(b));
    b=a;for(auto s:{"","я@ru","x@@a","x@y..ru","x y@abc"}) {b.email=s;verify(!valid(b));}
    b=a;b.last="";verify(!valid(b));
    string path="phonebook-test-"+to_string(chrono::steady_clock::now().time_since_epoch().count())+".db";
    FileStorage file(path);
    PhoneBook book(file);
    a.phones.push_back({"рабочий","89999999999"});
    book.add(a);
    verify(book.at(0).email=="anna1@mail.ru" && book.at(0).first=="Анна");
    b=a; b.last="Белова"; b.birth="30.01.1990";
    book.add(b);
    PhoneBook copy(file);
    verify(copy.at(0).phones.size()==2 && copy.at(0).address==a.address);
    verify(copy.find("АНнА яковл 9999")==vector<size_t>{0});
    verify(copy.find("")==vector<size_t>({1,0}));
    verify(copy.find("",4,true).front()==0);
    b.first="Ирина";copy.edit(copy.find("").front(),b);
    verify(copy.at(1).first=="Ирина" && copy.at(0).first=="Анна");
    copy.remove(0);
    verify(PhoneBook(file).at(0).first=="Ирина");
    filesystem::remove(path);
    Broken broken;PhoneBook failed(broken);
    try {failed.add(a);} catch(const runtime_error&) {}
    verify(failed.find("").empty());
    cout<<checks<<" checks passed\n";
}
