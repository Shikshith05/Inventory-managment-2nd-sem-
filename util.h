#pragma once
#include <stdio.h>
#include <time.h>
#include "inventory.h"

int count_lines(FILE *f);

// Consumes whitespace characters until the next ',' is found or the line/file ends.
// Returns 1 if found, 0 otherwise.
int find_next_comma(FILE *f);

// Consumes whitespace characters until the next newline or EOF is found.
// Returns 1 if found, 0 otherwise.
int end_of_line(FILE *f);

// Returns 1 for success, 0 for failure, -1 for EOF(only occurs when skip_empty_lines = 1)
int read_fmt(FILE *f, const char *fmt, void *value, int skip_empty_lines);

// Caller is responsible to free allocated string
char *read_string(FILE *f);

int input_int_range(const char *prompt, int min, int max);

int input_int(const char *prompt);

void input_str(char *buf, int n);

int input_y_n(const char *prompt);

time_t input_date(const char *prompt);

struct Product *input_product();
