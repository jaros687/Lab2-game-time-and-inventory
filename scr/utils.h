#ifndef UTILS_H
#define UTILS_H

#include <stdbool.h>

#define ITEMS_FILE  "items.txt"
#define DIARY_FILE  "diary.txt"
#define INPUT_FILE  "input.txt"
#define OUTPUT_FILE "output.txt"

#define MAX_ITEMS       10
#define MAX_NAME_LEN    33

#define MAX_SUPPLIES    256
#define MAX_SUPPLY_NAME 64

void clear_input(void);
int  ask_int(const char *question);
void ask_string(const char *question, char *buf, int size);
bool ask_yes_no(const char *question);

#endif
