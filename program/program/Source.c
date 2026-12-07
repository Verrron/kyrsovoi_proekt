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

int main(void)
{
    setlocale(LC_ALL, "ru_RU.UTF-8");

    FILE* in;
    Event e;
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
            printf("%02d:%02d %d %d %d\n", e.hour, e.minute, e.queue, e.messages, e.lag);
            received++;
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
    fclose(in);
    printf("\nКорректных сообщений: %d\n", received);
    printf("Некорректных строк: %d\n", invalid);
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
