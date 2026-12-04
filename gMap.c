#include <stdlib.h>
#include <string.h>
#define HASH_CONSTANT 73

typedef struct {
  char *key;
  void *value;
  size_t value_size;
} gEntry;

typedef struct {
  size_t size;
  size_t capacity;
  gEntry *entries;
} gMap;

size_t gMap_hash(const char *key) {
  if (key == NULL) {
    return 0;
  }

  size_t hash = 0;
  size_t i = 0;

  while (key[i] != '\0') {
    hash = hash * HASH_CONSTANT + (unsigned char)key[i];
    i++;
  }

  return hash;
}

int main() { return EXIT_SUCCESS; }
