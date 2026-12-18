#include <stdio.h>
#include <string.h>

//проверка на полиндром, шаг 2 потому что кирилица занимает два байта
int is_palindrome(const char *w, int len) {
    for (int i = 0; i < len / 2; i += 2) {
        if (w[i] != w[len-2-i] || w[i+1] != w[len-1-i])
            return 0;
    }
    return 1;
}

//копирует слово в обратном порядке по 2-байтовым буквам
int reverse_copy(char *dst, const char *src, int len) {
    for (int i = 0; i < len; i += 2) {
        dst[i] = src[len -2-i];
        dst[i+1] = src[len-1-i];
    }
    return len;
}

int main(void) {
    char str[256], result[256];
    printf("Введите строку: ");
    if (!fgets(str, sizeof(str), stdin)) return 1;
    size_t n = strlen(str);
    if (n && str[n - 1] == '\n') str[n - 1] = '\0';
    int out = 0, i = 0;
    while (str[i]) {
        while (str[i] == ' ') i++;          // пропускаем пробелы
        if (!str[i]) break;

        int start = i;
        while (str[i] && str[i] != ' ') i++; // ищем конец слова
        int len = i - start;

        if (!is_palindrome(&str[start], len)) {
            if (out) result[out++] = ' ';
            out += reverse_copy(&result[out], &str[start], len);
        }
    }
    result[out] = '\0';
    printf("%s\n", result);
    return 0;
}