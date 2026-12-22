#include "algorithms.h"

#include <string.h>

static int is_prime(uint64_t number)
{
    if (number < 2) {
        return 0;
    }

    for (uint64_t divisor = 2; divisor <= number / divisor; ++divisor) {
        if (number % divisor == 0) {
            return 0;
        }
    }
    return 1;
}

int count_primes_up_to(uint64_t n, uint64_t *count)
{
    if (count == NULL) {
        return -1;
    }

    *count = 0;
    for (uint64_t number = 2; number <= n; ++number) {
        if (is_prime(number)) {
            ++*count;
        }
        if (number == UINT64_MAX) {
            break;
        }
    }
    return 0;
}

uint32_t count_distinct_prime_divisors(uint64_t n)
{
    uint32_t count = 0;
    for (uint64_t divisor = 2; divisor <= n; ++divisor) {
        if (is_prime(divisor) && n % divisor == 0) {
            ++count;
        }
        if (divisor == UINT64_MAX) {
            break;
        }
    }
    return count;
}

static size_t generate_permutations(const char *text, size_t length,
                                    size_t position, int *used,
                                    char *permutation,
                                    anagram_callback callback, void *context)
{
    if (position == length) {
        permutation[length] = '\0';
        callback(permutation, context);
        return 1;
    }

    size_t count = 0;
    for (size_t i = 0; i < length; ++i) {
        if (used[i]) {
            continue;
        }

        int already_used_here = 0;
        for (size_t previous = 0; previous < i; ++previous) {
            if (text[previous] == text[i] && !used[previous]) {
                already_used_here = 1;
                break;
            }
        }
        if (already_used_here) {
            continue;
        }

        used[i] = 1;
        permutation[position] = text[i];
        count += generate_permutations(text, length, position + 1, used,
                                       permutation, callback, context);
        used[i] = 0;
    }
    return count;
}

size_t generate_unique_anagrams(const char *text,
                                anagram_callback callback,
                                void *context)
{
    if (text == NULL || callback == NULL) {
        return 0;
    }

    size_t length = strlen(text);
    if (length == 0 || length > 8) {
        return 0;
    }

    int used[8] = {0};
    char permutation[9];
    return generate_permutations(text, length, 0, used, permutation,
                                 callback, context);
}
