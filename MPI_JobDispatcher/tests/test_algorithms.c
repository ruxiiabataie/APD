#include "algorithms.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char values[40320][9];
    size_t count;
} anagram_results;

static void save_anagram(const char *permutation, void *context)
{
    anagram_results *results = context;
    if (results->count < 40320) {
        strcpy(results->values[results->count++], permutation);
    }
}

static int has_value(const anagram_results *results, const char *value)
{
    for (size_t i = 0; i < results->count; ++i) {
        if (strcmp(results->values[i], value) == 0) {
            return 1;
        }
    }
    return 0;
}

static int compare_anagrams(const void *left, const void *right)
{
    return strcmp(left, right);
}

static int unique_values(const anagram_results *results)
{
    anagram_results sorted = *results;
    qsort(sorted.values, sorted.count, sizeof(sorted.values[0]),
          compare_anagrams);
    for (size_t i = 1; i < sorted.count; ++i) {
        if (strcmp(sorted.values[i - 1], sorted.values[i]) == 0) {
            return 0;
        }
    }
    return 1;
}

static int test_prime_counts(void)
{
    const struct { uint64_t input, expected; } cases[] = {
        {1, 0}, {2, 1}, {10, 4}, {20, 8}, {100000, 9592}
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        uint64_t actual = UINT64_MAX;
        if (count_primes_up_to(cases[i].input, &actual) != 0 ||
            actual != cases[i].expected) {
            fprintf(stderr, "PRIMES %llu: expected %llu, got %llu\n",
                    (unsigned long long)cases[i].input,
                    (unsigned long long)cases[i].expected,
                    (unsigned long long)actual);
            return 0;
        }
    }
    return count_primes_up_to(2, NULL) == -1;
}

static int test_prime_divisors(void)
{
    const struct { uint64_t input; uint32_t expected; } cases[] = {
        {1, 0}, {7, 1}, {12, 2}, {18, 2}, {30, 3}, {64, 1}
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        uint32_t actual = count_distinct_prime_divisors(cases[i].input);
        if (actual != cases[i].expected) {
            fprintf(stderr, "PRIMEDIVISORS %llu: expected %u, got %u\n",
                    (unsigned long long)cases[i].input,
                    cases[i].expected, actual);
            return 0;
        }
    }
    return 1;
}

static int test_anagrams(void)
{
    anagram_results abc = {0};
    const char *abc_expected[] = {"ABC", "ACB", "BAC", "BCA", "CAB", "CBA"};
    if (generate_unique_anagrams("ABC", save_anagram, &abc) != 6 ||
        abc.count != 6 || !unique_values(&abc)) {
        return 0;
    }
    for (size_t i = 0; i < 6; ++i) {
        if (!has_value(&abc, abc_expected[i])) return 0;
    }

    anagram_results aab = {0};
    const char *aab_expected[] = {"AAB", "ABA", "BAA"};
    if (generate_unique_anagrams("AAB", save_anagram, &aab) != 3 ||
        aab.count != 3 || !unique_values(&aab)) return 0;
    for (size_t i = 0; i < 3; ++i) {
        if (!has_value(&aab, aab_expected[i])) return 0;
    }

    anagram_results anna = {0};
    if (generate_unique_anagrams("ANNA", save_anagram, &anna) != 6 ||
        anna.count != 6 || !unique_values(&anna)) return 0;

    anagram_results eight = {0};
    if (generate_unique_anagrams("ABCDEFGH", save_anagram, &eight) != 40320 ||
        eight.count != 40320 || !unique_values(&eight)) return 0;

    anagram_results invalid = {0};
    return generate_unique_anagrams("", save_anagram, &invalid) == 0 &&
           generate_unique_anagrams(NULL, save_anagram, &invalid) == 0 &&
           generate_unique_anagrams("ABCDEFGHI", save_anagram, &invalid) == 0 &&
           generate_unique_anagrams("ABC", NULL, &invalid) == 0;
}

int main(void)
{
    if (!test_prime_counts() || !test_prime_divisors() || !test_anagrams()) {
        return EXIT_FAILURE;
    }
    puts("All algorithm tests passed.");
    return EXIT_SUCCESS;
}
