#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

void clear_input(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) { }
}

int ask_int(const char *question) {
    int value;
    while (1) {
        printf("%s", question);
        int r = scanf("%d", &value);
        if (r == EOF) { printf("\nКонец сессии. Выход.\n"); exit(0); }
        if (r == 1) { clear_input(); return value; }
        clear_input();
        printf("Не думаю что это число. Попробуй ещё раз.\n");
    }
}

void ask_string(const char *question, char *buf, int size) {
    if (size <= 1) { if (size == 1) buf[0] = '\0'; return; }
    printf("%s", question);
    if (fgets(buf, size, stdin) == NULL) {
        printf("\nВвод закрыт. Выход.\n");
        exit(0);
    }
    size_t len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') buf[len - 1] = '\0';
    else clear_input();
}

bool ask_yes_no(const char *question) {
    char buf[8];
    ask_string(question, buf, sizeof(buf));
    return buf[0] == 'y' || buf[0] == 'Y' || buf[0] == 'д' || buf[0] == 'Д';
}
