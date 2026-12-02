#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#endif

#define SIZE 10      // сколько элементов помещается в дек
#define KEY_SIZE 128 // размер ключа вместе с нулевым символом

// статусы начинаются с 1, поэтому нулевую ячейку оставляем пустой
static const char *status_names[] = {"", "Новая", "В работе", "Готова"};

typedef struct {
    char key[KEY_SIZE];
    int status;
} Item;

typedef struct {
    Item items[SIZE];
    int count; // сколько ячеек занято с начала массива
} Deque;

typedef enum { FRONT, BACK } End;

static void push(Deque *deque, End end, Item item) {
    if (deque->count == SIZE) return;

    int position = end == FRONT ? 0 : deque->count;
    // при добавлении в начало идём справа налево, чтобы не затереть элементы
    for (int i = deque->count; i > position; --i) {
        deque->items[i] = deque->items[i - 1];
    }
    deque->items[position] = item;
    ++deque->count;
}

static int pop(Deque *deque, End end, Item *item) {
    if (deque->count == 0) return 0;

    int position = end == FRONT ? 0 : deque->count - 1;
    if (item != NULL) *item = deque->items[position];
    // при удалении из начала сдвигаем оставшиеся элементы влево
    for (int i = position; i < deque->count - 1; ++i) {
        deque->items[i] = deque->items[i + 1];
    }
    --deque->count;
    return 1;
}

static void clear_deque(Deque *deque) {
    while (deque->count > 0) {
        pop(deque, BACK, NULL); // удалённый элемент здесь не нужен
    }
}

static void print_item(const Item *item) {
    printf("\"%s\" — %s\n", item->key, status_names[item->status]);
}

static void print_deque(const Deque *deque, int show_array) {
    if (!show_array && deque->count == 0) puts("Дек пуст.");

    // для пункта 8 показываем все ячейки, даже свободные
    int length = show_array ? SIZE : deque->count;
    for (int i = 0; i < length; ++i) {
        if (show_array) printf("[%d] ", i);
        if (i < deque->count) print_item(&deque->items[i]);
        else puts("свободно");
    }
}

// 1 - строка прочитана, 0 - конец ввода, -1 - строка слишком длинная
int read_line(char text[], int size) {
    fflush(stdout);
    if (fgets(text, size, stdin) == NULL) return 0;

    char *newline = strchr(text, '\n');
    if (newline != NULL) {
        *newline = '\0';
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

static int read_key(char key[], const char *prompt) {
    printf("%s", prompt);
    int result = read_line(key, KEY_SIZE);
    if (result == -1) {
        printf("Ключ должен быть не длиннее %d байт.\n", KEY_SIZE - 1);
    }
    return result;
}

// -2 означает конец ввода, -1 означает неверный ответ
int read_choice(int max) {
    char text[16];
    int result = read_line(text, sizeof text);
    if (result == 0) return -2;
    if (result == -1) return -1;

    char *end;
    long number = strtol(text, &end, 10); // через end узнаём, где закончилось число
    if (end == text || *end != '\0' || number < 0 || number > max) {
        return -1;
    }
    return (int)number;
}

// достаточно одной пары соседей в обратном порядке, чтобы нарушить сортировку
static int is_sorted(const Deque *deque) {
    for (int i = 1; i < deque->count; ++i) {
        if (strcmp(deque->items[i - 1].key, deque->items[i].key) > 0) return 0;
    }
    return 1;
}

static void sort_deque(Deque *deque) {
    Item items[SIZE];
    int count = deque->count;
    // заполняем массив с конца, чтобы сохранить порядок элементов
    for (int i = count - 1; i >= 0; --i) {
        pop(deque, BACK, &items[i]);
    }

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

    // возвращаем отсортированные элементы в дек
    for (int i = 0; i < count; ++i) {
        push(deque, BACK, items[i]);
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

        // сначала работаем с копией дека
        Deque copy = deque;

        switch (command) {
            case 1:
                clear_deque(&copy);
                puts("Создан пустой дек.");
                break;

            case 2:
            case 3:
            case 11: {
                if (copy.count == SIZE) {
                    puts("Дек заполнен.");
                    continue;
                }
                if (command == 11 && !is_sorted(&copy)) {
                    puts("Сначала отсортируйте дек (пункт 10).");
                    continue;
                }

                Item item = {0};
                int result = read_key(item.key, "Введите ключ: ");
                if (result == 0) return 0;
                if (result == -1) continue;
                if (item.key[0] == '\0') {
                    puts("Введите непустой ключ.");
                    continue;
                }

                printf("Значение (1 — Новая, 2 — В работе, 3 — Готова): ");
                item.status = read_choice(3);
                if (item.status == -2) return 0;
                if (item.status < 1) {
                    puts("Выберите число от 1 до 3.");
                    continue;
                }

                push(&copy, command == 2 ? FRONT : BACK, item);
                if (command == 11) {
                    // сортируем, чтобы новая запись встала на своё место
                    sort_deque(&copy);
                }
                puts("Элемент добавлен.");
                break;
            }

            case 4:
            case 5: {
                Item item;
                if (!pop(&copy, command == 4 ? FRONT : BACK, &item)) {
                    puts("Дек пуст.");
                    continue;
                }
                printf("Удалён элемент ");
                print_item(&item);
                break;
            }

            case 6:
                if (copy.count == 0) puts("Дек пуст.");
                else puts("В деке есть элементы.");
                continue;

            case 7:
                printf("Количество элементов — %d\n", copy.count);
                continue;

            case 8:
            case 9:
                print_deque(&copy, command == 8);
                continue;

            case 10:
                sort_deque(&copy);
                puts("Элементы упорядочены по ключу.");
                print_deque(&copy, 0);
                break;

            case 12: {
                char key[KEY_SIZE];
                int result = read_key(key, "Введите ключ для поиска: ");
                if (result == 0) return 0;
                if (result == -1) continue;

                // ищем с начала дека до первого совпадения
                int i = 0;
                while (i < copy.count && strcmp(copy.items[i].key, key) != 0) {
                    ++i;
                }
                if (i == copy.count) puts("Ключ не найден.");
                else printf("Найдено значение — %s\n", status_names[copy.items[i].status]);
                continue;
            }

            default:
                puts("В меню нет такого пункта.");
                continue;
        }

        // очищаем основной дек через pop и заполняем из копии через push
        clear_deque(&deque);
        for (int i = 0; i < copy.count; ++i) {
            push(&deque, BACK, copy.items[i]);
        }
    }

    return 0;
}
