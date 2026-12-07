#define _POSIX_C_SOURCE 200809L
#include "record.h"
#include <ctype.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int record_load(const char *path)
{
    FILE *file = fopen(path, "rb");
    if (!file) return 0;
    int c, score = 0;
    bool digits = false, valid = true;
    do { c = fgetc(file); } while (isspace(c));
    while (c >= '0' && c <= '9') {
        int digit = c - '0';
        digits = true;
        if (score > (INT_MAX - digit) / 10) valid = false;
        else score = score * 10 + digit;
        c = fgetc(file);
    }
    while (isspace(c)) c = fgetc(file);
    valid = valid && digits && c == EOF && !ferror(file);
    fclose(file);
    return valid ? score : 0;
}

bool record_save(const char *path, int score)
{
    char temp[4096];
    int length = snprintf(temp, sizeof temp, "%s.tmp.XXXXXX", path);
    if (length < 0 || (size_t)length >= sizeof temp) return false;
    int fd = mkstemp(temp);
    if (fd < 0) return false;
    FILE *file = fdopen(fd, "w");
    bool ok = false;
    if (file) {
        ok = fprintf(file, "%d\n", score) > 0;
        if (fclose(file) != 0) ok = false;
    } else close(fd);
    if (ok && rename(temp, path) == 0) return true;
    unlink(temp);
    return false;
}
