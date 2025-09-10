#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <time.h>
#include <ctype.h>
#include "inventory.h"
#include "util.h"

int count_lines(FILE *f) {
    int lines = 1;
    while (!feof(f)) {
        lines += (fgetc(f) == '\n');
    }
    rewind(f);
    return lines;
}

int find_next_comma(FILE *f) {
    int c;
    while (1) {
        c = fgetc(f);
        if (c == ',') return 1;
        if (c == '\n' || c == EOF) return 0;
    }
}

int end_of_line(FILE *f) {
    int c;
    while (1) {
        c = fgetc(f);
        if (c == '\n' || c == EOF) return 1;
        if (c != ' ' && c != '\t') return 0;
    }
}

int read_fmt(FILE *f, const char *fmt, void *value, int skip_empty_lines) {
    if (value == NULL) return 0;

    if (fscanf(f, fmt, value) != 1) {
        if (skip_empty_lines) {
            int c;
            while (1) {
                c = fgetc(f);
                if (c == '\n') return read_fmt(f, fmt, value, 1);
                if (c == EOF) return -1;
                if (c != ' ' && c != '\t') return 0;
            }
        } else {
            return 0;
        }
    }

    return 1;
}

char *read_string(FILE *f) {
    int capacity = 15;
    int len = 0;
    char *str = malloc(capacity);

    int c;
    while (1) {
        c = fgetc(f);
        if (c == EOF) break;
        if (c == ',' || c == '\n') {
            fseek(f, -1, SEEK_CUR);
            break;
        }
        if (len == 0 && (c == ' ' || c == '\t')) continue;

        if (len == capacity - 1) {
            capacity *= 2;
            str = realloc(str, capacity);
        }

        str[len++] = c;
    }
    str[len] = '\0';

    return str;
}

int input_int_range(const char *prompt, int min, int max) {
    int input;

    while (1) {
        printf("%s", prompt);
        if (scanf("%d", &input) != 1) {
            while (getchar() != '\n');
            printf("Enter a valid number\n");
        } else if (input < min || input > max) {
            printf("Number must be between %d and %d\n", min, max);
        } else {
            while (getchar() != '\n');
            return input;
        }
    }
}

int input_int(const char *prompt) {
    return input_int_range(prompt, INT_MIN, INT_MAX);
}

void input_str(char *buf, int n) {
    fgets(buf, n, stdin);
    int len = strnlen(buf, n);
    if (len > 0 && buf[len-1] == '\n') buf[len-1] = '\0'; // Replace \n with \0
    else {
        int c;
        while ((c = getchar()) != '\n' && c != EOF);
    }
}

int input_y_n(const char *prompt) {
    char c;
    while (1) {
        printf("%s", prompt);
        fflush(stdout);
        c = tolower(fgetc(stdin));
        if (c == '\n') continue;
        if (fgetc(stdin) != '\n') {
            while (fgetc(stdin) != '\n');
            continue;
        }
        if (c == 'y' || c == 'n') break;
    }
    return c == 'y';
}

int is_leap_year(int year) {
    return (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0));
}

int days_in_month(int month, int year) {
    static const int days_in_months[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    
    if (month == 2 && is_leap_year(year)) {
        return 29;
    }
    
    return days_in_months[month - 1];
}

int is_valid_date(int day, int month, int year) {
    if (month < 1 || month > 12) return 0;
    if (day < 1 || day > days_in_month(month, year)) return 0;
    if (year < 1900 || year > 9999) return 0;
    return 1;
}

time_t input_date(const char *prompt) {
    struct tm date = {0};

    while (1) {
        printf("%s", prompt);
        char date_str[20];
        input_str(date_str, sizeof(date_str));

        if (sscanf(date_str, "%d/%d/%d", &date.tm_mday, &date.tm_mon, &date.tm_year) != 3) {
            printf("Invalid date format. Please enter in the format DD/MM/YYYY.\n");
            continue;
        }

        if (!is_valid_date(date.tm_mday, date.tm_mon, date.tm_year)) {
            printf("Invalid date. Please enter a valid date.\n");
            continue;
        }

        date.tm_year -= 1900;
        date.tm_mon--;

        time_t date_time = mktime(&date);
        if (date_time != -1) return date_time;
        printf("Invalid date. Please enter a valid date.\n");
    }
}

struct Product *input_product() {
    printf("Enter product name or ID: ");
    int id;
    if (scanf("%d", &id) == 1) {
        while (getchar() != '\n');
        return get_product_by_id(id);
    }

    char name[256];
    input_str(name, 256);

    int n;
    struct Product *products = get_products(&n);
    for (int i = 0; i < n; i++) {
        if (strncmp(name, products[i].name, 256) == 0) return &(products[i]);
    }

    return NULL;
}
