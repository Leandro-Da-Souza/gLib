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

  // increase key_size to account for null terminator
  key_size++;

  for (size_t i = 0; i < map->capacity; i++) {
    // if key does not exist => make new entry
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
      return true;
    }
    // if keys matches => overwrite entry
    if (strcmp(map->entries[index].key, key) == 0) {
      void *v_mem = realloc(map->entries[index].value, value_size);
      if (v_mem == NULL) {
        return false;
      }

      memcpy(v_mem, value, value_size);
      map->entries[index].value = v_mem;
      map->entries[index].value_size = value_size;
      return true;
    } else {
      // diff keys produces same index, use linear probing to find a slot in the
      // next iteration of the loop
      index = (index + 1) % map->capacity;
    }
  }

  return false;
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

void testSet() {
  gMap map = gMap_init(5);
  assert(map.entries != NULL);

  if (gMap_set(&map, "test", &(int){4}, sizeof(int)) == true) {
    gEntry entry = map.entries[gMap_hash("test") % map.capacity];
    printf("Insert succeeded.\n");
    printf("Key: %s\n", entry.key);
    printf("Value: %d\n", *(int *)entry.value);
    printf("Value Size: %zu\n", entry.value_size);
  };

  if (gMap_set(&map, "test", &(double){2.25}, sizeof(double)) == true) {
    gEntry entry = map.entries[gMap_hash("test") % map.capacity];
    printf("Insert succeeded.\n");
    printf("Key: %s\n", entry.key);
    printf("Value: %.2f\n", *(double *)entry.value);
    printf("Value Size: %zu\n", entry.value_size);
  }

  for (size_t i = 0; i < map.capacity; i++) {
    free(map.entries[i].key);
    free(map.entries[i].value);
  }
  free(map.entries);

  gMap map2 = gMap_init(5);
  assert(map2.entries != NULL);

  if (gMap_set(&map2, "A", &(int){100}, sizeof(int)) == true) {
    for (size_t i = 0; i < map2.capacity; i++) {
      if (map2.entries[i].key != NULL) {
        printf("Index: %zu\n", i);
        printf("Key: %s\n", map2.entries[i].key);
        printf("Value: %d\n", *(int *)map2.entries[i].value);
        printf("Value Size: %zu\n", map2.entries[i].value_size);
      } else {
        printf("Index %zu: Empty\n", i);
      }
    }
  }

  if (gMap_set(&map2, "F", &(int){200}, sizeof(int)) == true) {
    for (size_t i = 0; i < map2.capacity; i++) {
      if (map2.entries[i].key != NULL) {
        printf("Index: %zu\n", i);
        printf("Key: %s\n", map2.entries[i].key);
        printf("Value: %d\n", *(int *)map2.entries[i].value);
        printf("Value Size: %zu\n", map2.entries[i].value_size);
      } else {
        printf("Index %zu: Empty\n", i);
      }
    }
  }

  if (gMap_set(&map2, "E", &(int){300}, sizeof(int)) == true) {
    for (size_t i = 0; i < map2.capacity; i++) {
      if (map2.entries[i].key != NULL) {
        printf("Index: %zu\n", i);
        printf("Key: %s\n", map2.entries[i].key);
        printf("Value: %d\n", *(int *)map2.entries[i].value);
        printf("Value Size: %zu\n", map2.entries[i].value_size);
      } else {
        printf("Index %zu: Empty\n", i);
      }
    }
  }

  if (gMap_set(&map2, "J", &(int){400}, sizeof(int)) == true) {
    for (size_t i = 0; i < map2.capacity; i++) {
      if (map2.entries[i].key != NULL) {
        printf("Index: %zu\n", i);
        printf("Key: %s\n", map2.entries[i].key);
        printf("Value: %d\n", *(int *)map2.entries[i].value);
        printf("Value Size: %zu\n", map2.entries[i].value_size);
      } else {
        printf("Index %zu: Empty\n", i);
      }
    }
  }

  if (gMap_set(&map2, "B", &(int){500}, sizeof(int)) == true) {
    for (size_t i = 0; i < map2.capacity; i++) {
      if (map2.entries[i].key != NULL) {
        printf("Index: %zu\n", i);
        printf("Key: %s\n", map2.entries[i].key);
        printf("Value: %d\n", *(int *)map2.entries[i].value);
        printf("Value Size: %zu\n", map2.entries[i].value_size);
      } else {
        printf("Index %zu: Empty\n", i);
      }
    }
  }

  if (gMap_set(&map2, "C", &(int){600}, sizeof(int)) == false) {
    printf("Insert failed successfully. \n");
  }

  if (gMap_set(&map2, "F", &(int){999}, sizeof(int)) == true) {
    for (size_t i = 0; i < map2.capacity; i++) {
      if (map2.entries[i].key != NULL) {
        printf("Index: %zu\n", i);
        printf("Key: %s\n", map2.entries[i].key);
        printf("Value: %d\n", *(int *)map2.entries[i].value);
        printf("Value Size: %zu\n", map2.entries[i].value_size);
      } else {
        printf("Index %zu: Empty\n", i);
      }
    }
  }

  for (size_t i = 0; i < map2.capacity; i++) {
    free(map2.entries[i].key);
    free(map2.entries[i].value);
  }
  free(map2.entries);
}

int main() {
  // testHash();
  // testInit();
  testSet();
  return EXIT_SUCCESS;
}
