#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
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

gMap gMap_init(size_t cap) {
  if (cap == 0) {
    return (gMap){0};
  }

  // calloc will give us allocated memory with 0 initilized bytes, and handle
  // stuff like multiplication overflow for us which malloc does not.
  gEntry *mem = calloc(cap, sizeof(gEntry));

  if (mem == NULL) {
    return (gMap){0};
  }

  return (gMap){.size = 0, .capacity = cap, .entries = mem};
}

void testHash() {
  size_t hash = gMap_hash("123");
  printf("%zu\n", hash);

  size_t hash2 = gMap_hash("BFBGSFST");
  printf("%zu\n", hash2);

  size_t null = gMap_hash(NULL);
  printf("%zu\n", null);
}

void testInit() {
  gMap map = gMap_init(5);
  assert(map.entries != NULL);

  printf("map size: %zu\n", map.size);
  printf("map cap: %zu\n", map.capacity);
  printf("map entries: %p\n", (void *)map.entries);

  for (int i = 0; i < 5; i++) {
    printf("%d:\n", i + 1);
    printf("key: %p\n", (void *)map.entries[i].key);
    printf("value: %p\n", (void *)map.entries[i].value);
    printf("value_size: %zu\n", map.entries[i].value_size);
  }

  free(map.entries);

  gMap zeroMap = gMap_init(0);

  assert(zeroMap.entries == NULL);

  gMap maxMap = gMap_init(SIZE_MAX);

  assert(maxMap.entries == NULL);
}

bool gMap_set(gMap *map, const char *key, const void *value,
              size_t value_size) {
  if (key == NULL || value == NULL || map == NULL || map->entries == NULL ||
      map->capacity == 0 || value_size == 0) {
    return false;
  };

  size_t hash = gMap_hash(key);
  size_t index = hash % map->capacity;
  size_t key_size = strlen(key);

  if (key_size == 0) {
    return false;
  }

  for (size_t i = 0; i < map->capacity; i++) {
    if (map->entries[index].key == NULL) {
      void *k_mem = malloc(key_size);
      void *v_mem = malloc(value_size);

      if (k_mem == NULL || v_mem == NULL) {
        free(k_mem);
        free(v_mem);
        return false;
      }

      memcpy(k_mem, key, key_size);
      memcpy(v_mem, value, value_size);

      map->entries[index] =
          (gEntry){.key = k_mem, .value = v_mem, .value_size = value_size};
      map->size++;
      break;
    }
  }

  return true;
}

int main() {
  // testHash();
  testInit();
  return EXIT_SUCCESS;
}
