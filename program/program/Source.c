#define _CRT_SECURE_NO_WARNINGS
#include <locale.h>
#include <stdio.h>
#include <string.h>

#define N 50

typedef struct {
    int hour;
    int minute;
    int queue;
    int messages;
    int lag;
} Event;

int readEvent(char* line, Event* e);
int addEvent(Event a[], int* n, Event e);
int isFull(int n);

int main(void)
{
    setlocale(LC_ALL, "ru_RU.UTF-8");

    FILE* in;
    Event buffer[N], e;
    int n = 0, periods = 0;
    char line[256];
    int received = 0, invalid = 0;

    in = fopen("input.txt", "r");
    if (in == NULL) {
        printf("Не удалось открыть input.txt\n");
        return 1;
    }

    while (fgets(line, sizeof(line), in) != NULL) {
        // Пропускаем слишком длинные строки.
        if (strchr(line, '\n') == NULL && !feof(in)) {
            int c = fgetc(in);
            if (c != EOF && c != '\n') {
                while (c != '\n' && c != EOF)
                    c = fgetc(in);
                invalid++;
                continue;
            }
        }
        if (readEvent(line, &e)) {
            addEvent(buffer, &n, e);
            received++;

            // Проверяем заполнение буфера.
            if (isFull(n)) {
                periods++;
                printf("Период %d: накоплено %d записей\n", periods, n);
                n = 0;
            }
        }
        else {
            invalid++;
        }
    }

    if (ferror(in)) {
        printf("Ошибка чтения файла\n");
        fclose(in);
        return 1;
    }
    // Проверяем остаток записей в конце файла.
    if (n > 0) {
        periods++;
        printf("Период %d: накоплено %d записей\n", periods, n);
    }

    fclose(in);
    printf("\nКорректных сообщений: %d\n", received);
    printf("Некорректных строк: %d\n", invalid);
    printf("Всего периодов: %d\n", periods);
    return 0;
}

// Чтение и проверка одной записи.
int readEvent(char* line, Event* e)
{
    char extra;
    if (sscanf(line, "%d:%d %d %d %d %c", &e->hour, &e->minute, &e->queue, &e->messages, &e->lag, &extra) != 5)
        return 0;
    if (e->hour < 0 || e->hour > 23 || e->minute < 0 || e->minute > 59)
        return 0;
    if (e->queue < 0 || e->messages < 0 || e->lag < 0)
        return 0;
    return 1;
}

// Добавление записи в буфер.
int addEvent(Event a[], int* n, Event e)
{
    if (*n >= N)
        return 0;
    a[*n] = e;
    (*n)++;
    return 1;
}

// Проверка регламента архивации.
int isFull(int n)
{
    return n >= N;
}

