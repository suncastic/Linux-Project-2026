#include "console.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int inputClosed = 0;

static void trimWhitespace(char *text)
{
    size_t length = strlen(text);
    size_t start = 0;

    while (length > 0 && isspace((unsigned char)text[length - 1])) {
        text[--length] = '\0';
    }
    while (text[start] != '\0' && isspace((unsigned char)text[start])) {
        start++;
    }
    if (start > 0) {
        memmove(text, text + start, length - start + 1);
    }
}

int isInputClosed(void)
{
    return inputClosed;
}

int readLine(char *buffer, size_t size)
{
    size_t length;

    if (buffer == NULL || size == 0) {
        return 0;
    }
    if (inputClosed || fgets(buffer, (int)size, stdin) == NULL) {
        inputClosed = 1;
        buffer[0] = '\0';
        return 0;
    }

    length = strlen(buffer);
    if (length > 0 && buffer[length - 1] == '\n') {
        buffer[--length] = '\0';
    } else {
        int symbol;
        while ((symbol = getchar()) != '\n' && symbol != EOF) {
        }
        utf8TrimIncomplete(buffer);
    }

    trimWhitespace(buffer);
    return 1;
}

int readInt(const char *prompt, int minValue, int maxValue, int *result)
{
    char buffer[INPUT_BUFFER_SIZE];

    for (;;) {
        char *end = NULL;
        long value;

        printf("%s", prompt);
        fflush(stdout);
        if (!readLine(buffer, sizeof buffer)) {
            printf("\n");
            return 0;
        }
        if (buffer[0] == '\0') {
            printf("Грешка: не е въведена стойност. Опитайте отново.\n");
            continue;
        }

        errno = 0;
        value = strtol(buffer, &end, 10);
        if (*end != '\0' || errno == ERANGE) {
            printf("Грешка: \"%s\" не е цяло число. Опитайте отново.\n", buffer);
            continue;
        }
        if (value < minValue || value > maxValue) {
            printf("Грешка: стойността трябва да бъде между %d и %d.\n", minValue, maxValue);
            continue;
        }

        *result = (int)value;
        return 1;
    }
}

int readDouble(const char *prompt, double minValue, double maxValue, double *result)
{
    char buffer[INPUT_BUFFER_SIZE];

    for (;;) {
        char *end = NULL;
        char *comma;
        double value;

        printf("%s", prompt);
        fflush(stdout);
        if (!readLine(buffer, sizeof buffer)) {
            printf("\n");
            return 0;
        }
        if (buffer[0] == '\0') {
            printf("Грешка: не е въведена стойност. Опитайте отново.\n");
            continue;
        }

        comma = strchr(buffer, ',');
        if (comma != NULL) {
            *comma = '.';
        }

        errno = 0;
        value = strtod(buffer, &end);
        
        if (*end != '\0' || errno == ERANGE || value != value) {
            printf("Грешка: \"%s\" не е валидно число. Опитайте отново.\n", buffer);
            continue;
        }
        if (value < minValue || value > maxValue) {
            printf("Грешка: стойността трябва да бъде между %.1f и %.1f.\n", minValue, maxValue);
            continue;
        }

        *result = value;
        return 1;
    }
}

int readText(const char *prompt, char *buffer, size_t size)
{
    char input[INPUT_BUFFER_SIZE];

    for (;;) {
        printf("%s", prompt);
        fflush(stdout);
        if (!readLine(input, sizeof input)) {
            printf("\n");
            return 0;
        }
        if (input[0] == '\0') {
            printf("Грешка: текстът не може да бъде празен. Опитайте отново.\n");
            continue;
        }

        strncpy(buffer, input, size - 1);
        buffer[size - 1] = '\0';
        if (strlen(input) >= size) {
            utf8TrimIncomplete(buffer);
            printf("Внимание: текстът е съкратен до \"%s\".\n", buffer);
        }
        return 1;
    }
}

void waitForEnter(void)
{
    char buffer[INPUT_BUFFER_SIZE];

    if (inputClosed) {
        return;
    }
    printf("\nНатиснете Enter, за да продължите...");
    fflush(stdout);
    readLine(buffer, sizeof buffer);
}

size_t utf8Length(const char *text)
{
    size_t count = 0;

    for (; *text != '\0'; text++) {
        if (((unsigned char)*text & 0xC0) != 0x80) {
            count++;
        }
    }
    return count;
}

void utf8TrimIncomplete(char *text)
{
    size_t length = strlen(text);
    size_t start;
    size_t expected;
    unsigned char lead;

    if (length == 0) {
        return;
    }

    start = length - 1;
    while (start > 0 && ((unsigned char)text[start] & 0xC0) == 0x80) {
        start--;
    }

    lead = (unsigned char)text[start];
    if (lead < 0x80) {
        expected = 1;
    } else if ((lead & 0xE0) == 0xC0) {
        expected = 2;
    } else if ((lead & 0xF0) == 0xE0) {
        expected = 3;
    } else if ((lead & 0xF8) == 0xF0) {
        expected = 4;
    } else {
        expected = 1;
    }

    if (length - start < expected) {
        text[start] = '\0';
    }
}

void printPadded(const char *text, int width)
{
    int padding = width - (int)utf8Length(text);

    printf("%s", text);
    while (padding-- > 0) {
        putchar(' ');
    }
}

void printSeparator(char symbol, int length)
{
    int i;

    for (i = 0; i < length; i++) {
        putchar(symbol);
    }
    putchar('\n');
}
