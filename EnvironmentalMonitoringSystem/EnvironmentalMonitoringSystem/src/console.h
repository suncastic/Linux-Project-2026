#ifndef CONSOLE_H
#define CONSOLE_H

#include <stddef.h>

#define INPUT_BUFFER_SIZE 256

int readLine(char *buffer, size_t size);

int readInt(const char *prompt, int minValue, int maxValue, int *result);

int readDouble(const char *prompt, double minValue, double maxValue, double *result);

int readText(const char *prompt, char *buffer, size_t size);

int isInputClosed(void);

void waitForEnter(void);

size_t utf8Length(const char *text);

void utf8TrimIncomplete(char *text);

void printPadded(const char *text, int width);

void printSeparator(char symbol, int length);

#endif
