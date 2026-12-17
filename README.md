# Телефонный справочник

Курсовая работа по объектно-ориентированному программированию. Справочник написан на C++17. Контактами можно управлять в консоли или в графическом приложении на Qt 6. Для хранения данных доступны локальный файл и PostgreSQL.

**[Открыть полную версию в ветке task2](https://github.com/kizimovadara430/phonebook-coursework/tree/task2)** · [Архитектура](https://github.com/kizimovadara430/phonebook-coursework/blob/task2/DESIGN.md) · [Сборка и тесты](https://github.com/kizimovadara430/phonebook-coursework/actions)

## Этапы разработки

Ветка `main` содержит описание проекта. Каждый этап вынесен в отдельную ветку, чтобы в Pull Request были видны только изменения этого этапа.

| Этап | Что реализовано | Ветка | Pull Request |
| --- | --- | --- | --- |
| 0. Проектирование | Классы, их обязанности и взаимодействие | [task0](https://github.com/kizimovadara430/phonebook-coursework/tree/task0) | [№ 1](https://github.com/kizimovadara430/phonebook-coursework/pull/1) |
| 1. Консоль | Работа с контактами, проверка полей и сохранение в файл без Qt | [task1](https://github.com/kizimovadara430/phonebook-coursework/tree/task1) | [№ 2](https://github.com/kizimovadara430/phonebook-coursework/pull/2) |
| 2. Графический интерфейс | Qt Widgets, подключение PostgreSQL и выбор хранилища | [task2](https://github.com/kizimovadara430/phonebook-coursework/tree/task2) | [№ 3](https://github.com/kizimovadara430/phonebook-coursework/pull/3) |

## Возможности

- Добавление, редактирование и удаление контактов. Обязательны имя, фамилия, электронная почта и хотя бы один номер телефона.
- Несколько рабочих, домашних и служебных номеров у одного человека.
- Поиск по нескольким полям без учёта регистра. Например, запрос `анна петер` найдёт Анну с адресом в Санкт-Петербурге.
- Сортировка по щелчку на заголовке столбца. Повторный щелчок меняет направление сортировки.
- Проверка ФИО, адреса, почты, телефонов и даты рождения. Для даты учитываются длина месяца и високосные годы.

## Запуск в Ubuntu 24.04

Для первого запуска достаточно файлового режима. Сервер PostgreSQL можно подключить позже.

```bash
sudo apt update
sudo apt install build-essential git cmake qt6-base-dev
git clone --branch task2 https://github.com/kizimovadara430/phonebook-coursework.git
cd phonebook-coursework
cmake -S . -B build
cmake --build build -j 4
./build/phone_gui
```

Для запуска консольной версии выполните `./build/phone_console`. Чтобы собрать только её и тесты без Qt, используйте отдельный каталог сборки.

```bash
cmake -S . -B build-console -DWITH_QT=OFF
cmake --build build-console
./build-console/phone_console
```

## Как устроено хранение

Оба интерфейса используют класс `PhoneBook`. Он проверяет изменения через `Validator` и обращается к хранилищу через абстрактный класс `Storage`. Выбор реализации не меняет алгоритмы поиска и сортировки.

| Реализация | Где хранятся данные |
| --- | --- |
| `FileStorage` | Текстовый файл `contacts.db` в рабочем каталоге. Создаётся при первом сохранении. |
| `PostgresStorage` | Таблицы `pb_contact` и `pb_phone`. Поле `owner_id` связывает номер с владельцем. |

### Подключение PostgreSQL в графической версии

Потребуются драйвер `libqt6sql6-psql`, отдельная база данных и пользователь с правом создавать в ней таблицы. Пример для локальной базы `phonebook` и пользователя `phonebook_user` в Bash запускается из корня проекта.

```bash
sudo apt install libqt6sql6-psql
printf '[General]\nstorage=postgres\n' > build/config.ini
export PGHOST=localhost PGPORT=5432 PGDATABASE=phonebook PGUSER=phonebook_user
read -rs -p 'Пароль PostgreSQL: ' PGPASSWORD && echo && PGPASSWORD="$PGPASSWORD" ./build/phone_gui
unset PGPASSWORD
```

Активное хранилище указано внизу окна. Для возврата к файлу установите `storage=file` в `build/config.ini` и перезапустите приложение. Записи между хранилищами автоматически не переносятся.

Программа рассчитана на одного пользователя. При изменении карточки сохраняется весь список, поэтому не следует одновременно редактировать одно хранилище из нескольких окон.

## Проверка

```bash
ctest --test-dir build --output-on-failure
```

Тесты ядра проверяют ввод данных, поиск, сортировку, чтение из файла и обработку ошибки записи. [GitHub Actions](https://github.com/kizimovadara430/phonebook-coursework/blob/task2/.github/workflows/check.yml) дополнительно проверяет запуск окна Qt без дисплея и операции с контактами в отдельной тестовой базе PostgreSQL.

