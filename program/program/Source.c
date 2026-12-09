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
int isSame(Event a, Event b);
int removeDuplicates(Event a[], int n, Event b[]);
int findEvent(Event a[], int n, int queue);
void sortEvents(Event a[], int n);
int writeEvents(FILE* file, Event a[], int n);

int main(void)
{
    setlocale(LC_ALL, "ru_RU.UTF-8");

    FILE* in, * out;
    Event buffer[N], archive[N], e;
    int n = 0, k, periods = 0, queue, index;
    char line[256];
    int received = 0, invalid = 0;
    int duplicates = 0, unique = 0;

    in = fopen("input.txt", "r");
    if (in == NULL) {
        printf("Не удалось открыть input.txt\n");
        return 1;
    }

    printf("Введите номер очереди для поиска: ");
    if (scanf("%d", &queue) != 1 || queue < 0) {
        printf("Неверный номер очереди\n");
        fclose(in);
        return 1;
    }

    out = fopen("archive.txt", "w");
    if (out == NULL) {
        printf("Не удалось создать archive.txt\n");
        fclose(in);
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
                index = findEvent(buffer, n, queue);
                printf("Период %d\n", periods);
                if (index != -1) {
                    e = buffer[index];
                    printf("Первая запись: %02d:%02d %d %d %d\n", e.hour, e.minute, e.queue, e.messages, e.lag);
                }
                else {
                    printf("Очередь не найдена\n");
                }
                k = removeDuplicates(buffer, n, archive);
                sortEvents(archive, k);
                if (writeEvents(out, archive, k) == -1) {
                    printf("Ошибка записи архива\n");
                    fclose(in);
                    fclose(out);
                    return 1;
                }
                duplicates += n - k;
                unique += k;
                printf("Накоплено %d, дубликатов %d, осталось %d\n", n, n - k, k);
                printf("Записи после сортировки:\n");
                for (int i = 0; i < k; i++) {
                    printf("%02d:%02d %d %d %d\n", archive[i].hour, archive[i].minute, archive[i].queue, archive[i].messages, archive[i].lag);
                }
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
        fclose(out);
        return 1;
    }
    // Проверяем остаток записей в конце файла.
    if (n > 0) {
        periods++;
        index = findEvent(buffer, n, queue);
        printf("Период %d\n", periods);
        if (index != -1) {
            e = buffer[index];
            printf("Первая запись: %02d:%02d %d %d %d\n", e.hour, e.minute, e.queue, e.messages, e.lag);
        }
        else {
            printf("Очередь не найдена\n");
        }
        k = removeDuplicates(buffer, n, archive);
        sortEvents(archive, k);
        if (writeEvents(out, archive, k) == -1) {
            printf("Ошибка записи архива\n");
            fclose(in);
            fclose(out);
            return 1;
        }
        duplicates += n - k;
        unique += k;
        printf("Накоплено %d, дубликатов %d, осталось %d\n", n, n - k, k);
        printf("Записи после сортировки:\n");
        for (int i = 0; i < k; i++) {
            printf("%02d:%02d %d %d %d\n", archive[i].hour,archive[i].minute, archive[i].queue, archive[i].messages, archive[i].lag);
        }
    }

    fclose(in);
    if (fclose(out) == EOF) {
        printf("Ошибка сохранения архива\n");
        return 1;
    }
    printf("\nКорректных сообщений: %d\n", received);
    printf("Некорректных строк: %d\n", invalid);
    printf("Удалено дубликатов: %d\n", duplicates);
    printf("Записано в архив: %d\n", unique);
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

// Сравнение записей без учёта времени.
int isSame(Event a, Event b)
{
    return a.queue == b.queue && a.messages == b.messages && a.lag == b.lag;
}

// Копирование записей без дубликатов в отдельный массив.
int removeDuplicates(Event a[], int n, Event b[])
{
    int k = 0;
    for (int i = 0; i < n; i++) {
        int found = 0;
        for (int j = 0; j < k; j++) {
            if (isSame(a[i], b[j])) {
                found = 1;
                break;
            }
        }
        if (found == 0) {
            b[k] = a[i];
            k++;
        }
    }
    return k;
}

// Поиск первой записи заданной очереди.
int findEvent(Event a[], int n, int queue)
{
    for (int i = 0; i < n; i++) {
        if (a[i].queue == queue)
            return i;
    }
    return -1;
}

// Сортировка пузырьком по очереди, затем по времени.
void sortEvents(Event a[], int n)
{
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - i - 1; j++) {
            int t1 = a[j].hour * 60 + a[j].minute;
            int t2 = a[j + 1].hour * 60 + a[j + 1].minute;
            if (a[j].queue > a[j + 1].queue || (a[j].queue == a[j + 1].queue && t1 > t2)) {
                Event temp = a[j];
                a[j] = a[j + 1];
                a[j + 1] = temp;
            }
        }
    }
}

// Запись обработанных событий в архив.
int writeEvents(FILE* file, Event a[], int n)
{
    for (int i = 0; i < n; i++) {
        if (fprintf(file, "%02d:%02d %d %d %d\n", a[i].hour, a[i].minute, a[i].queue, a[i].messages, a[i].lag) < 0)
            return -1;
    }
    return n;
}
