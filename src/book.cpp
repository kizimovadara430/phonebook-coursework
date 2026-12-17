#include "book.h"
#include <algorithm>
#include <codecvt>
#include <locale>
#include <regex>
#include <sstream>
#include <ctime>
#include <stdexcept>
using namespace std;

static wstring wide(const string& s) {
    return wstring_convert<codecvt_utf8_utf16<wchar_t>>{}.from_bytes(s);
}
static wstring lower(const string& s) {
    auto t=wide(s);
    for(auto& c:t) {
        if((c>=L'А' && c<=L'Я') || (c>=L'A' && c<=L'Z')) c+=32;
        else if(c==L'Ё') c=L'ё';
    }
    return t;
}
static void trim(string& s) {
    s.erase(0,s.find_first_not_of(" \t\r\n"));
    s.erase(s.find_last_not_of(" \t\r\n")+1);
}
static void checkDate(const string& date) {
    if(date.empty()) return;
    if(!regex_match(date,regex(R"([0-9]{2}\.[0-9]{2}\.[0-9]{4})")))
        throw invalid_argument("Укажите дату в формате ДД.ММ.ГГГГ");
    int d=stoi(date), m=stoi(date.substr(3)), y=stoi(date.substr(6));
    int days[]={0,31,28,31,30,31,30,31,31,30,31,30,31};
    if(y%400==0 || (y%4==0 && y%100!=0)) ++days[2];
    if(!y || !m || m>12 || !d || d>days[m])
        throw invalid_argument("Такой даты нет в календаре");
    time_t now=time(nullptr);
    auto t=*localtime(&now);
    if(y*10000+m*100+d >= (t.tm_year+1900)*10000+(t.tm_mon+1)*100+t.tm_mday)
        throw invalid_argument("Дата рождения должна быть раньше сегодняшней");
}
void Validator::check(Contact& c) {
    for(auto p:{&c.first,&c.last,&c.middle,&c.address,&c.birth,&c.email}) trim(*p);
    static const wregex name(L"[A-Za-zА-Яа-яЁё][A-Za-zА-Яа-яЁё0-9 -]*");
    for(auto p:{&c.first,&c.last,&c.middle}) {
        if(p==&c.middle && p->empty()) continue;
        if(!regex_match(wide(*p),name) || p->back()=='-')
            throw invalid_argument("Проверьте ФИО. Имя и фамилия обязательны, в начале нужна буква, дефис в конце запрещён");
    }
    if(!regex_match(c.address,regex("[^[:cntrl:]]*"))) throw invalid_argument("Проверьте адрес");
    checkDate(c.birth);
    c.email=regex_replace(c.email,regex(R"([ \t]*@[ \t]*)"),"@");
    static const regex mail(R"([a-zA-Z0-9]+@[a-zA-Z0-9]+(\.[a-zA-Z0-9]+)*)");
    if(!regex_match(c.email,mail)) throw invalid_argument("Проверьте почту. Пример anna1@mail.ru");
    if(c.phones.empty()) throw invalid_argument("Добавьте хотя бы один номер");
    static const regex tel(R"((\+7|8)([0-9]{10}|\([0-9]{3}\)([0-9]{7}|[0-9]{3}-[0-9]{2}-[0-9]{2})))");
    for(auto& p:c.phones) {
        trim(p.type); trim(p.number);
        if(!regex_match(p.type,regex("рабочий|домашний|служебный")))
            throw invalid_argument("Неизвестный тип номера");
        if(!regex_match(p.number,tel)) throw invalid_argument("Проверьте телефон. Пример +7(812)123-45-67");
    }
}
array<string,7> Contact::fields() const {
    string numbers;
    for(auto& p:phones) numbers+=(numbers.empty()?"":", ")+p.type+" "+p.number;
    return {last,first,middle,address,birth,email,numbers};
}
PhoneBook::PhoneBook(Storage& s):storage(s),data(s.load()) {
    for(auto& c:data) Validator::check(c);
}
void PhoneBook::commit(Contacts next) {
    storage.save(next);
    data.swap(next);
}
void PhoneBook::add(Contact c) {
    Validator::check(c);
    auto next=data;
    next.push_back(c);
    commit(move(next));
}
void PhoneBook::edit(size_t id,Contact c) {
    Validator::check(c);
    auto next=data;
    next.at(id)=c;
    commit(move(next));
}
void PhoneBook::remove(size_t id) {
    (void)data.at(id);
    auto next=data;
    next.erase(next.begin()+id);
    commit(move(next));
}
vector<size_t> PhoneBook::find(const string& query,int field,bool desc) const {
    istringstream input(query);
    vector<wstring> words;
    for(string w;input>>w;) words.push_back(lower(w));
    vector<size_t> ids;
    vector<wstring> keys(data.size());
    for(size_t i=0;i<data.size();++i) {
        auto fields=data[i].fields();
        wstring all;
        for(auto& f:fields) all+=lower(f)+L" ";
        if(!all_of(words.begin(),words.end(),[&](auto& w){return all.find(w)!=wstring::npos;})) continue;
        auto k=fields.at(field);
        if(field==4 && !k.empty()) k=k.substr(6)+k.substr(3,2)+k.substr(0,2);
        keys[i]=lower(k);
        ids.push_back(i);
    }
    stable_sort(ids.begin(),ids.end(),[&](size_t a,size_t b){
        return desc ? keys[a]>keys[b] : keys[a]<keys[b];
    });
    return ids;
}
