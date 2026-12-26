// Подключение стандартных библиотек и отключение предупреждений Visual Studio.
#define _CRT_SECURE_NO_WARNINGS
#include <locale.h>
#include <stdio.h>
#include <string.h>

// Регламент архивации: обработка каждых 50 корректных событий.
#define N 50

// Структура события очереди сообщений: время, номер очереди, количество сообщений и задержка.
typedef struct {
    int hour;
    int minute;
    int queue;
    int messages;
    int lag;
} Event;

// Прототипы вспомогательных функций.
int readEvent(char* line, Event* e); // Прототип функции чтения и проверки строки; e — адрес структуры для результата.
int addEvent(Event a[], int* n, Event e); // Прототип добавления; n передаётся по адресу для изменения счётчика.
int isFull(int n); // Прототип проверки заполнения буфера.
int isSame(Event a, Event b); // Прототип проверки двух событий на совпадение.
int removeDuplicates(Event a[], int n, Event b[]); // Прототип копирования уникальных событий из a в b.
int findEvent(Event a[], int n, int queue); // Прототип линейного поиска первой записи заданной очереди.
void sortEvents(Event a[], int n); // Прототип сортировки; void означает, что результат не возвращается.
int writeEvents(FILE* file, Event a[], int n); // Прототип записи массива событий в открытый файл.

int main(void)
{
    // Настройка локали и объявление переменных.
    setlocale(LC_ALL, "ru_RU.UTF-8");

    // Файловые потоки, буфер исходных событий, архив уникальных записей и счётчики.
    FILE* in, * out;
    Event buffer[N], archive[N], e;
    char line[256];
    int n = 0, k, queue, index;
    int received = 0, invalid = 0, duplicates = 0;
    int saved = 0, periods = 0;
    int end = 0;

    // Открытие входного файла и проверка его доступности.
    in = fopen("input.txt", "r");
    if (in == NULL) {
        printf("Не удалось открыть input.txt\n");
        return 1;
    }

    // Ввод номера очереди для поиска и проверка корректности ввода.
    printf("Введите номер очереди для поиска: ");
    if (scanf("%d", &queue) != 1 || queue < 0) {
        printf("Неверный номер очереди\n");
        fclose(in);
        return 1;
    }

    // Создание архива с перезаписью предыдущего содержимого.
    out = fopen("archive.txt", "w");
    if (out == NULL) {
        printf("Не удалось создать archive.txt\n");
        fclose(in);
        return 1;
    }

    // Чтение входного файла по одной строке до достижения его конца.
    while (!end) {
        if (fgets(line, sizeof(line), in) != NULL) {
            // Пропускаем слишком длинные строки(проверка длины строки).
            if (strchr(line, '\n') == NULL && !feof(in)) {
                int c = fgetc(in);
                if (c != EOF && c != '\n') {
                    while (c != '\n' && c != EOF)
                        c = fgetc(in);
                    invalid++;
                    continue;
                }
            }
            // Корректные записи добавляем в буфер, некорректные учитываем отдельно.
            if (readEvent(line, &e)) {
                addEvent(buffer, &n, e);
                received++;
            }
            else {
                invalid++;
            }
        }
        else {
            // Завершение чтения: проверка, не произошла ли ошибка файлового потока.
            end = 1;
            if (ferror(in)) {
                printf("Ошибка чтения файла\n");
                fclose(in);
                fclose(out);
                return 1;
            }
        }

        // Обрабатываем 50 записей или остаток в конце файла.
        if (n > 0 && (isFull(n) || end)) {
            // Поиск первой записи заданной очереди до фильтрации и сортировки.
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

            // Удаление дубликатов, сортировка уникальных записей и сохранение в архив.
            k = removeDuplicates(buffer, n, archive);
            sortEvents(archive, k);
            if (writeEvents(out, archive, k) == -1) {
                printf("Ошибка записи архива\n");
                fclose(in);
                fclose(out);
                return 1;
            }
            // Обновление общей статистики и логическая очистка буфера.
            duplicates += n - k;
            saved += k;
            n = 0;
        }
    }

    // Закрытие файлов и проверка окончательного сохранения архива.
    fclose(in);
    if (fclose(out) == EOF) {
        printf("Ошибка сохранения архива\n");
        return 1;
    }

    // Вывод итоговой статистики обработки.
    printf("\nВсего сообщений: %d\n", received + invalid);
    printf("Записей до фильтрации: %d\n", received);
    printf("Некорректных строк: %d\n", invalid);
    printf("Удалено дубликатов: %d\n", duplicates);
    printf("Записано в архив: %d\n", saved);
    printf("Архивных периодов: %d\n", periods);
    return 0;
}
//Функции.
// Чтение и проверка одной записи.
int readEvent(char* line, Event* e)
{
    // Считываем пять числовых полей; extra помогает обнаружить лишние символы.
    char extra;
    if (sscanf(line, "%d:%d %d %d %d %c", &e->hour, &e->minute, &e->queue, &e->messages, &e->lag, &extra) != 5)
        return 0;
    // Проверяем допустимые диапазоны времени и неотрицательность остальных полей.
    if (e->hour < 0 || e->hour > 23 || e->minute < 0 || e->minute > 59)
        return 0;
    if (e->queue < 0 || e->messages < 0 || e->lag < 0)
        return 0;
    return 1;
}

// Добавление записи в буфер(корректного события в массив).
int addEvent(Event a[], int* n, Event e)
{
    // Проверяем наличие свободного места, затем добавляем запись и увеличиваем счётчик.
    if (*n >= N)
        return 0;
    a[*n] = e;
    (*n)++;
    return 1;
}

// Проверка регламента архивации(заполненности буфера).
int isFull(int n)
{
    return n >= N;
}

// Сравнение записей без учёта времени(проверка, являются ли 2 события дубликатами)..
int isSame(Event a, Event b)
{
    return a.queue == b.queue && a.messages == b.messages && a.lag == b.lag;
}

// Копирование записей без дубликатов в отдельный массив.
int removeDuplicates(Event a[], int n, Event b[])
{
    // Количество уникальных записей в результирующем массиве.
    int k = 0;
    // Сравниваем каждую исходную запись с уже сохранёнными уникальными событиями.
    for (int i = 0; i < n; i++) {
        int found = 0;
        for (int j = 0; j < k; j++) {
            if (isSame(a[i], b[j])) {
                found = 1;
                break;
            }
        }
        // Если дубликат не найден, копируем запись в новый массив.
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
    // Последовательно просматриваем массив до первого совпадения номера очереди.
    for (int i = 0; i < n; i++) {
        if (a[i].queue == queue)
            return i;
    }
    return -1;
}

// Сортировка пузырьком по очереди, затем по времени.
void sortEvents(Event a[], int n)
{
    // Сравниваем соседние элементы, не затрагивая уже отсортированный конец массива.
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - i - 1; j++) {
            // Переводим время двух событий в минуты от начала суток.
            int t1 = a[j].hour * 60 + a[j].minute;
            int t2 = a[j + 1].hour * 60 + a[j + 1].minute;
            // Приоритет сортировки: номер очереди, при равенстве — время события.
            if (a[j].queue > a[j + 1].queue || (a[j].queue == a[j + 1].queue && t1 > t2)) {
                // Обмен двух структур местами через временную переменную.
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
    // Записываем каждое событие в выходной файл; при ошибке возвращаем -1.
    for (int i = 0; i < n; i++) {
        if (fprintf(file, "%02d:%02d %d %d %d\n", a[i].hour, a[i].minute, a[i].queue, a[i].messages, a[i].lag) < 0)
            return -1;
    }
    return n;
}