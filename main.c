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

typedef struct {
    Item items[SIZE];
    int count;
} Deque;

typedef enum { FRONT, BACK } End;

static int push(Deque *deque, End end, Item item) {
    if (deque->count == SIZE) return 0;

    int position = end == FRONT ? 0 : deque->count;
    for (int i = deque->count; i > position; --i) {
        deque->items[i] = deque->items[i - 1];
    }
    deque->items[position] = item;
    ++deque->count;
    return 1;
}

static int pop(Deque *deque, End end, Item *item) {
    if (deque->count == 0) return 0;

    int position = end == FRONT ? 0 : deque->count - 1;
    if (item != NULL) *item = deque->items[position];
    for (int i = position; i < deque->count - 1; ++i) {
        deque->items[i] = deque->items[i + 1];
    }
    --deque->count;
    return 1;
}

static void replace_items(Deque *deque, const Item items[], int count) {
    while (deque->count > 0) {
        pop(deque, BACK, NULL);
    }
    for (int i = 0; i < count; ++i) {
        push(deque, BACK, items[i]);
    }
}

static void insert_sorted(Deque *deque, Item item) {
    Deque tail = {0};
    Item moved;

    // Временно снимаем с конца записи с ключами больше нового.
    while (deque->count > 0 &&
           strcmp(deque->items[deque->count - 1].key, item.key) > 0) {
        pop(deque, BACK, &moved);
        push(&tail, BACK, moved);
    }

    push(deque, BACK, item);
    while (pop(&tail, BACK, &moved)) {
        push(deque, BACK, moved);
    }
}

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

    Deque deque = {0};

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

        // Сначала выполняем команду на копии дека.
        Deque working = deque;
        int changed = 0;

        switch (command) {
            case 1:
                replace_items(&working, NULL, 0);
                changed = 1;
                puts("Создан пустой дек.");
                break;

            case 2:
            case 3:
            case 11: {
                if (working.count == SIZE) {
                    puts("Дек заполнен.");
                    break;
                }
                if (command == 11 && !is_sorted(working.items, working.count)) {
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

                if (command == 11) {
                    insert_sorted(&working, item);
                } else {
                    push(&working, command == 2 ? FRONT : BACK, item);
                }
                changed = 1;
                puts("Элемент добавлен.");
                break;
            }

            case 4:
            case 5: {
                Item item;
                if (!pop(&working, command == 4 ? FRONT : BACK, &item)) {
                    puts("Дек пуст.");
                    break;
                }
                printf("Удалён элемент ");
                print_item(&item);
                changed = 1;
                break;
            }

            case 6:
                if (working.count == 0) puts("Дек пуст.");
                else puts("В деке есть элементы.");
                break;

            case 7:
                printf("Количество элементов — %d\n", working.count);
                break;

            case 8:
                // показываем все ячейки массива, даже свободные
                for (int i = 0; i < SIZE; ++i) {
                    printf("[%d] ", i);
                    if (i < working.count) print_item(&working.items[i]);
                    else puts("свободно");
                }
                break;

            case 9:
            case 10:
                if (command == 10) {
                    Item ordered[SIZE];
                    int count = working.count;
                    for (int i = 0; i < count; ++i) {
                        ordered[i] = working.items[i];
                    }
                    sort_items(ordered, count);
                    replace_items(&working, ordered, count);
                    changed = 1;
                    puts("Элементы упорядочены по ключу.");
                }
                if (working.count == 0) puts("Дек пуст.");
                for (int i = 0; i < working.count; ++i) {
                    print_item(&working.items[i]);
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
                while (i < working.count && strcmp(working.items[i].key, key) != 0) {
                    ++i;
                }
                if (i == working.count) puts("Ключ не найден.");
                else printf("Найдено значение — %s\n", status_name(working.items[i].value));
                break;
            }

            default:
                puts("В меню нет такого пункта.");
        }

        if (changed) {
            replace_items(&deque, working.items, working.count);
        }
    }

    return 0;
}
