#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <errno.h>
#include <math.h>

static int sum_line(char *line, size_t number)
{
    char *p = line;
    float sum = 0.0f;
    int has_numbers = 0;

    while (*p) {
        while (isspace((unsigned char)*p))
            p++;
        if (!*p)
            break;

        char *end;
        errno = 0;
        float value = strtof(p, &end);
        if (p == end || (*end && !isspace((unsigned char)*end)) ||
            errno == ERANGE || !isfinite(value)) {
            fprintf(stderr, "Invalid number on line %zu\n", number);
            return 1;
        }

        sum += value;
        if (!isfinite(sum)) {
            fprintf(stderr, "Sum overflow on line %zu\n", number);
            return 1;
        }
        has_numbers = 1;
        p = end;
    }

    if (has_numbers && printf("%.7g\n", sum) < 0) {
        perror("Output error");
        return 1;
    }
    return 0;
}

int main(void)
{
    size_t capacity = 256, length = 0, number = 1;
    char *line = malloc(capacity);
    if (!line) {
        perror("malloc");
        return 1;
    }

    int result = 0;
    int c;
    while ((c = getchar()) != EOF) {
        if (c == '\n') {
            line[length] = '\0';
            result = sum_line(line, number++);
            if (result)
                break;
            length = 0;
            continue;
        }
        if (c == '\0') {
            fprintf(stderr, "Invalid data on line %zu\n", number);
            result = 1;
            break;
        }
        if (length + 1 == capacity) {
            char *temp = realloc(line, capacity * 2);
            if (!temp) {
                perror("realloc");
                result = 1;
                break;
            }
            line = temp;
            capacity *= 2;
        }
        line[length++] = (char)c;
    }

    if (ferror(stdin)) {
        perror("Input error");
        result = 1;
    } else if (!result && length > 0) {
        line[length] = '\0';
        result = sum_line(line, number);
    }
    free(line);
    if (fflush(stdout) == EOF) {
        perror("Output error");
        result = 1;
    }
    return result;
}
