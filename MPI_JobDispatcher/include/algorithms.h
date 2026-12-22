#ifndef ALGORITHMS_H
#define ALGORITHMS_H

#include <stddef.h>
#include <stdint.h>

typedef void (*anagram_callback)(const char *permutation, void *context);

int count_primes_up_to(uint64_t n, uint64_t *count);

uint32_t count_distinct_prime_divisors(uint64_t n);

size_t generate_unique_anagrams(const char *text,
                                anagram_callback callback,
                                void *context);

#endif
