# Телефонный справочник
Сборка C++17 без Qt из корня проекта
```
cmake -S . -B build
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```
Запустите phone_console. Данные сохраняются в contacts.db в рабочем каталоге. При редактировании введите всю карточку заново.
