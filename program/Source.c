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

int main(void)
{
    setlocale(LC_ALL, "ru_RU.UTF-8");

    // Проверка структуры Event на одной записи.
    Event e = {10, 15, 3, 87, 64};

    printf("Событие: %02d:%02d %d %d %d\n", e.hour, e.minute, e.queue, e.messages, e.lag);
    printf("Размер буфера: %d\n", N);
    return 0;
}
