#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct LogEntry
{
    int id;
    char *message;
    char *timestamp;
} LogEntry;

LogEntry *create_entry(int id, const char *msg, const char *time)
{
    LogEntry *entry = (LogEntry *)malloc(sizeof(LogEntry));
    if (!entry)
        return NULL;
    entry->id = id;
    entry->message = strdup(msg);
    
    // memory-leak error
    // entry->timestamp = strdup("00:00:00");
    entry->timestamp = strdup(time);

    return entry;
}

void free_entry(LogEntry *entry)
{
    if (!entry)
        return;
    free(entry->message);
    free(entry->timestamp);

    // double-free error
    // free(entry->message);

    free(entry);
}

void format_log_header(const char *title)
{
    // char header_buffer[16];
    // strcpy(header_buffer, title);
    printf("Header: %s\n", title);
}

int main()
{
    printf("--- Запуск програми журналу подій ---\n");
    
    // 1. Тест заголовочного буфера
    // heap-buffer-overflow
    // format_log_header("Цей заголовок є занадто довгим для 16 байт");
    format_log_header("Цей заголовок не такий уж й довгий для виклику цієї функції!");
 
    // 2. Тест створення запису
    LogEntry *entry = create_entry(101, "Системна помилка підключення",
                                   "12:45:30");
    if (entry)
    {
        printf("Запис [%d] [%s]: %s\n", entry->id, entry->timestamp, entry -> message);
        free_entry(entry);
    }
    return 0;
}