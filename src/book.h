#pragma once
#include <string>
#include <vector>
#include <array>

struct Phone {
    std::string type, number;
};
struct Contact {
    std::string first, last, middle, address, birth, email;
    std::vector<Phone> phones;
    std::array<std::string,7> fields() const;
};
using Contacts = std::vector<Contact>;

class Validator {
public:
    static void check(Contact& c);
};

class Storage {
public:
    virtual Contacts load() = 0;
    virtual void save(const Contacts&) = 0;
    virtual ~Storage() = default;
};

class FileStorage final : public Storage {
    std::string path;
public:
    explicit FileStorage(const std::string& p) : path(p) {}
    Contacts load() override;
    void save(const Contacts&) override;
};

class PhoneBook {
    Storage& storage;
    Contacts data;
    void commit(Contacts next);
public:
    explicit PhoneBook(Storage&);
    const Contact& at(size_t id) const { return data.at(id); }
    void add(Contact);
    void edit(size_t id, Contact);
    void remove(size_t id);
    std::vector<size_t> find(const std::string& query, int field=0, bool desc=false) const;
};
