#include "book.h"
#include <fstream>
#include <filesystem>
#include <iomanip>
#include <sstream>
using namespace std;
namespace fs=std::filesystem;
Contacts FileStorage::load() {
    auto file=fs::u8path(path);
    if(!fs::exists(file)) return {};
    if(!fs::is_regular_file(file)) throw runtime_error("Ожидался файл");
    ifstream in(file);
    if(!in) throw runtime_error("Не удалось открыть файл");
    Contacts result;
    string line;
    while(getline(in,line)) {
        istringstream row(line);
        Contact c;
        size_t count;
        if(!(row>>quoted(c.first)>>quoted(c.last)>>quoted(c.middle)>>quoted(c.address)
             >>quoted(c.birth)>>quoted(c.email)>>count) || count>line.size())
            throw runtime_error("Повреждена строка "+to_string(result.size()+1));
        for(size_t i=0;i<count;++i) {
            Phone p;
            if(!(row>>quoted(p.type)>>quoted(p.number))) throw runtime_error("Ошибка чтения номера");
            c.phones.push_back(p);
        }
        row>>ws;
        if(!row.eof()) throw runtime_error("Лишние данные в строке");
        result.push_back(c);
    }
    if(in.bad()) throw runtime_error("Ошибка чтения файла");
    return result;
}
void FileStorage::save(const Contacts& list) {
    auto tmp=fs::u8path(path+".tmp");
    ofstream out(tmp);
    if(!out) throw runtime_error("Нет доступа к файлу для записи");
    for(auto& c:list) {
        for(auto p:{&c.first,&c.last,&c.middle,&c.address,&c.birth,&c.email}) out<<quoted(*p)<<' ';
        out<<c.phones.size();
        for(auto& p:c.phones) out<<' '<<quoted(p.type)<<' '<<quoted(p.number);
        out<<'\n';
    }
    out.close();
    if(!out) throw runtime_error("Не удалось записать файл");
    fs::rename(tmp,fs::u8path(path));
}
