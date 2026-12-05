#ifndef R_CONTAINERS_H
#define R_CONTAINERS_H 1

#define BITSET_WORDS(count) (((count) + 31) / 32)
#define BITSET_GET(set, index) (((set)[(index) >> 5] >> ((index) & 31)) & 1)
#define BITSET_SET(set, index) ((set)[(index) >> 5] |= 1u << ((index) & 31))

#endif
