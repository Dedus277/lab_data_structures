#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#endif

#define SIZE 10      // сколько элементов помещается в дек
#define KEY_SIZE 128 // размер ключа вместе с нулевым символом

typedef enum { NEW = 1, IN_PROGRESS = 2, DONE = 3 } Status;

typedef struct {
    char key[KEY_SIZE];
    Status value;
} Item;

const char *status_name(Status value) {
    if (value == NEW) return "Новая";
    if (value == IN_PROGRESS) return "В работе";
    return "Готова";
}

void print_item(const Item *item) {
    printf("\"%s\" — %s\n", item->key, status_name(item->value));
}

// 1 - строка прочитана, 0 - конец ввода, -1 - строка слишком длинная.
int read_line(char text[], int size) {
    fflush(stdout);
    if (fgets(text, size, stdin) == NULL) return 0;

    size_t end = strcspn(text, "\n");
    if (text[end] == '\n') {
        text[end] = '\0';
        return 1;
    }

    int ch = getchar();
    if (ch == '\n' || ch == EOF) return 1;
    // дочитываем остаток длинной строки, чтобы он не попал в следующий ввод
    while (ch != '\n' && ch != EOF) {
        ch = getchar();
    }
    return -1;
}

// -2 означает конец ввода, -1 означает неверный ответ
int read_choice(int max) {
    char text[16];
    int result = read_line(text, sizeof text);
    if (result == 0)
        return -2;
    if (result == -1) 
        return -1;

    char *end;
    long number = strtol(text, &end, 10); // читаем число из text в системе 10, через &end узнаём, где оно закончилось
    if (end == text || *end != '\0' || number < 0 || number > max) {
        return -1;
    }
    return (int)number;
}

// достаточно одной пары соседей в обратном порядке, чтобы нарушить сортировку
int is_sorted(const Item items[], int count) {
    for (int i = 1; i < count; ++i) {
        if (strcmp(items[i - 1].key, items[i].key) > 0) return 0;
    }
    return 1;
}

void sort_items(Item items[], int count) {
    // после каждого прохода самый большой из оставшихся ключей встаёт в конец
    for (int end = count - 1; end > 0; --end) {
        for (int i = 0; i < end; ++i) {
            if (strcmp(items[i].key, items[i + 1].key) > 0) {
                Item temp = items[i];
                items[i] = items[i + 1];
                items[i + 1] = temp;
            }
        }
    }
}

int main(void) {
#ifdef _WIN32
    // включаем UTF-8 для русского текста в консоли Windows
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif

    Item items[SIZE];
    int count = 0; // элементы лежат подряд, начиная с нулевой ячейки

    while (1) {
        printf("\n1. Создать пустой дек\n"
               "2. Добавить в начало\n"
               "3. Добавить в конец\n"
               "4. Удалить из начала\n"
               "5. Удалить из конца\n"
               "6. Проверить, пуст ли дек\n"
               "7. Показать число элементов\n"
               "8. Напечатать массив\n"
               "9. Напечатать элементы дека\n"
               "10. Отсортировать по ключу\n"
               "11. Вставить с сохранением порядка\n"
               "12. Найти значение по ключу\n"
               "0. Выйти\n"
               "Выберите пункт: ");

        int command = read_choice(12);
        if (command == 0 || command == -2) break;

        switch (command) {
            case 1:
                // после сброса счётчика все ячейки считаются свободными
                count = 0;
                puts("Создан пустой дек.");
                break;

            case 2:
            case 3:
            case 11: {
                if (count == SIZE) {
                    puts("Дек заполнен.");
                    break;
                }
                if (command == 11 && !is_sorted(items, count)) {
                    puts("Сначала отсортируйте дек (пункт 10).");
                    break;
                }

                Item item = {0};
                printf("Введите ключ: ");
                int result = read_line(item.key, sizeof item.key);
                if (result == 0) return 0;
                if (result == -1) {
                    printf("Ключ должен быть не длиннее %d байт.\n", KEY_SIZE - 1);
                    break;
                }
                if (item.key[0] == '\0') {
                    puts("Введите непустой ключ.");
                    break;
                }

                printf("Значение (1 — Новая, 2 — В работе, 3 — Готова): ");
                int value = read_choice(3);
                if (value == -2) return 0;
                if (value < 1) {
                    puts("Выберите число от 1 до 3.");
                    break;
                }
                item.value = (Status)value;

                int position = 0;
                if (command == 3) position = count;
                if (command == 11) {
                    // пропускаем ключи меньше нового и такие же, как он
                    while (position < count && strcmp(items[position].key, item.key) <= 0) {
                        ++position;
                    }
                }

                // идём с конца, чтобы не затереть элемент до копирования
                for (int i = count; i > position; --i) {
                    items[i] = items[i - 1];
                }
                items[position] = item;
                ++count;
                puts("Элемент добавлен.");
                break;
            }

            case 4:
            case 5: {
                if (count == 0) {
                    puts("Дек пуст.");
                    break;
                }

                int position = 0;
                if (command == 5) position = count - 1;
                printf("Удалён элемент ");
                print_item(&items[position]);

                // сдвигаем влево всё, что стояло после удалённого элемента
                for (int i = position; i < count - 1; ++i) {
                    items[i] = items[i + 1];
                }
                --count;
                break;
            }

            case 6:
                if (count == 0) puts("Дек пуст.");
                else puts("В деке есть элементы.");
                break;

            case 7:
                printf("Количество элементов — %d\n", count);
                break;

            case 8:
                // показываем все ячейки массива, даже свободные
                for (int i = 0; i < SIZE; ++i) {
                    printf("[%d] ", i);
                    if (i < count) print_item(&items[i]);
                    else puts("свободно");
                }
                break;

            case 9:
            case 10:
                if (command == 10) {
                    sort_items(items, count);
                    puts("Элементы упорядочены по ключу.");
                }
                if (count == 0) puts("Дек пуст.");
                for (int i = 0; i < count; ++i) {
                    print_item(&items[i]);
                }
                break;

            case 12: {
                char key[KEY_SIZE];
                printf("Введите ключ для поиска: ");
                int result = read_line(key, sizeof key);
                if (result == 0) return 0;
                if (result == -1) {
                    printf("Ключ должен быть не длиннее %d байт.\n", KEY_SIZE - 1);
                    break;
                }

                // ищем с начала дека до первого совпадения
                int i = 0;
                while (i < count && strcmp(items[i].key, key) != 0) {
                    ++i;
                }
                if (i == count) puts("Ключ не найден.");
                else printf("Найдено значение — %s\n", status_name(items[i].value));
                break;
            }

            default:
                puts("В меню нет такого пункта.");
        }
    }

    return 0;
}
