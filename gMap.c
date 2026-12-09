#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define HASH_CONSTANT 73
#define MAX_LOAD_FACTOR 0.8

typedef struct {
  char *key;
  void *value;
  size_t value_size;
  bool tombstone;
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

bool gMap_resize(gMap *map, size_t new_capacity) {
  if (map == NULL || map->entries == NULL) {
    return false;
  }

  // support only growing for now.
  if (map->capacity >= new_capacity) {
    return false;
  }

  gEntry *mem = calloc(new_capacity, sizeof(gEntry));

  if (mem == NULL) {
    return false;
  }

  for (size_t i = 0; i < map->capacity; i++) {
    if (map->entries[i].key != NULL) {
      size_t hash = gMap_hash(map->entries[i].key);
      size_t new_index = hash % new_capacity;

      // collision, destination slot is occupied, do some linear probing
      while (mem[new_index].key != NULL) {
        new_index = (new_index + 1) % new_capacity;
      }

      mem[new_index] = map->entries[i];
    }
  }

  // free the old array
  free(map->entries);
  map->entries = mem;
  map->capacity = new_capacity;

  return true;
}

// static method to avoid a bunch of insert repetion
static bool gMap_insert(gMap *map, size_t index, const char *key,
                        const void *value, size_t value_size, size_t key_size) {

  void *k_mem = malloc(key_size);
  void *v_mem = malloc(value_size);

  if (k_mem == NULL || v_mem == NULL) {
    free(k_mem);
    free(v_mem);
    return false;
  }

  memcpy(k_mem, key, key_size);
  memcpy(v_mem, value, value_size);

  map->entries[index] = (gEntry){.key = k_mem,
                                 .value = v_mem,
                                 .value_size = value_size,
                                 .tombstone = false};
  map->size++;
  return true;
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
  // A sentinel value, used as flag
  size_t tombstone_index = SIZE_MAX;

  if (key_size == 0) {
    return false;
  }

  // increase key_size to account for null terminator
  key_size++;

  for (size_t i = 0; i < map->capacity; i++) {
    // Set the first encounterd tombstone to tombstone_index
    if (map->entries[index].tombstone && tombstone_index == SIZE_MAX) {
      tombstone_index = index;
    }
    // if key does not exist => make new entry
    if (map->entries[index].key == NULL &&
        map->entries[index].tombstone == false) {
      // resize if we are reaching capacity
      if ((double)(map->size + 1) / map->capacity > MAX_LOAD_FACTOR) {
        if (SIZE_MAX / 2 < map->capacity) {
          return false;
        }

        if (gMap_resize(map, map->capacity * 2)) {
          return gMap_set(map, key, value, value_size);
        } else {
          return false;
        }
      }

      // if we have encounterd a tomb, reuse the plot.
      if (tombstone_index != SIZE_MAX) {
        index = tombstone_index;
      }

      return gMap_insert(map, index, key, value, value_size, key_size);
    }

    // if keys matches => overwrite entry and not a tomb, overwrite!
    if (map->entries[index].tombstone == false &&
        strcmp(map->entries[index].key, key) == 0) {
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

  // end of the line, we check if we have a valid tombstone entry and use that,
  // OR we resize and try the set again.

  if ((double)(map->size + 1) / map->capacity <= MAX_LOAD_FACTOR &&
      tombstone_index != SIZE_MAX) {
    return gMap_insert(map, tombstone_index, key, value, value_size, key_size);
  }

  if (SIZE_MAX / 2 < map->capacity) {
    return false;
  }

  if (gMap_resize(map, map->capacity * 2)) {
    return gMap_set(map, key, value, value_size);
  } else {
    return false;
  }
}

void *gMap_get(const gMap *map, const char *key) {
  if (map == NULL || map->entries == NULL || key == NULL ||
      map->capacity == 0) {
    return NULL;
  }

  size_t hash = gMap_hash(key);
  size_t index = hash % map->capacity;

  for (size_t i = 0; i < map->capacity; i++) {
    // empty and never died, can safely assume entry has never existed.
    if (map->entries[index].key == NULL &&
        map->entries[index].tombstone == false) {
      return NULL;
    }

    if (map->entries[index].tombstone == false &&
        strcmp(key, map->entries[index].key) == 0) {
      return map->entries[index].value;
    }

    index = (index + 1) % map->capacity;
  }

  return NULL;
}

bool gMap_remove(gMap *map, const char *key) {
  if (map == NULL || map->entries == NULL || key == NULL ||
      map->capacity == 0) {
    return false;
  }

  size_t hash = gMap_hash(key);
  size_t index = hash % map->capacity;
  // reuse same search as in get, but if we have a match we free key/val and set
  // tombstone to true
  for (size_t i = 0; i < map->capacity; i++) {

    if (map->entries[index].key == NULL &&
        map->entries[index].tombstone == false) {
      return false;
    }

    if (map->entries[index].tombstone == false &&
        strcmp(key, map->entries[index].key) == 0) {
      free(map->entries[index].key);
      free(map->entries[index].value);

      map->entries[index] = (gEntry){
          .key = NULL, .value = NULL, .value_size = 0, .tombstone = true};
      map->size--;
      return true;
    }

    index = (index + 1) % map->capacity;
  }
  return false;
}

bool gMap_free(gMap *map) {
  if (map == NULL || map->entries == NULL) {
    return false;
  }

  for (size_t i = 0; i < map->capacity; i++) {
    free(map->entries[i].key);
    free(map->entries[i].value);
  }

  free(map->entries);

  *map = (gMap){0};
  return true;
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
  printf("Size: %zu | Capacity: %zu\n", map.size, map.capacity);
  if (gMap_set(&map, "test", &(double){2.25}, sizeof(double)) == true) {
    gEntry entry = map.entries[gMap_hash("test") % map.capacity];
    printf("Insert succeeded.\n");
    printf("Key: %s\n", entry.key);
    printf("Value: %.2f\n", *(double *)entry.value);
    printf("Value Size: %zu\n", entry.value_size);
  }
  printf("Size: %zu | Capacity: %zu\n", map.size, map.capacity);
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

  printf("Size: %zu | Capacity: %zu\n", map2.size, map2.capacity);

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
  printf("Size: %zu | Capacity: %zu\n", map2.size, map2.capacity);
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
  printf("Size: %zu | Capacity: %zu\n", map2.size, map2.capacity);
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
  printf("Size: %zu | Capacity: %zu\n", map2.size, map2.capacity);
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
  printf("Size: %zu | Capacity: %zu\n", map2.size, map2.capacity);
  if (gMap_set(&map2, "C", &(int){600}, sizeof(int)) == true) {
    printf("Insert succeeded successfully. \n");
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
  printf("Size: %zu | Capacity: %zu\n", map2.size, map2.capacity);
  for (size_t i = 0; i < map2.capacity; i++) {
    free(map2.entries[i].key);
    free(map2.entries[i].value);
  }
  free(map2.entries);
}

void testResize() {
  gMap map = gMap_init(5);
  assert(map.entries != NULL);
  assert(map.size == 0);
  assert(map.capacity == 5);

  for (size_t i = 0; i < map.capacity; i++) {
    char key[] = {'A' + i, '\0'};

    if (gMap_set(&map, key, &(int){i}, sizeof(int)) == true) {
      gEntry entry = map.entries[i];
      printf("Index: %zu | Key: %s\n", i, entry.key);
      printf("value: %d\n", *(int *)entry.value);
    }
  }

  if (gMap_resize(&map, 10) == false) {
    printf("resize failed. \n");
  } else {
    assert(map.size == 5);
    assert(map.capacity == 10);
    for (size_t i = 0; i < map.capacity; i++) {
      if (map.entries[i].key != NULL) {
        gEntry entry = map.entries[i];
        printf("Index: %zu | Key: %s\n", i, entry.key);
        printf("value: %d\n", *(int *)entry.value);
      }
    }
  }

  assert(gMap_resize(&map, 1) == false);
  assert(gMap_resize(&map, 10) == false);
  assert(gMap_resize(&map, SIZE_MAX) == false);

  for (size_t i = 0; i < map.capacity; i++) {
    if (map.entries[i].key != NULL) {
      gEntry entry = map.entries[i];
      printf("Index: %zu | Key: %s\n", i, entry.key);
      printf("value: %d\n", *(int *)entry.value);
    }
  }

  for (size_t i = 0; i < map.capacity; i++) {
    free(map.entries[i].key);
    free(map.entries[i].value);
  }

  free(map.entries);
}

void testGet() {
  gMap map = gMap_init(5);
  assert(map.entries != NULL);

  if (gMap_set(&map, "test", &(int){24}, sizeof(int))) {
    int *get = gMap_get(&map, "test");
    assert(get != NULL);
    assert(*get == 24);
    printf("get: %d\n", *get);
  }

  // test retrieving non existent key
  assert(gMap_get(&map, "NULL") == NULL);

  for (size_t i = 0; i < map.capacity; i++) {
    free(map.entries[i].key);
    free(map.entries[i].value);
  }

  free(map.entries);

  gMap new_map = gMap_init(5);
  assert(new_map.entries != NULL);
  printf("new map cap: %zu\n", new_map.capacity);

  if (gMap_set(&new_map, "A", &(int){12}, sizeof(int))) {
    printf("A inserted successfully!\n");
  }

  if (gMap_set(&new_map, "F", &(int){39}, sizeof(int))) {
    printf("F inserted successfully!\n");
  }

  int *f = gMap_get(&new_map, "F");
  assert(f != NULL);

  printf("Original value: %d\n", *f);

  // Modify through borrowed pointer
  *f = 55;

  // Retrieve the value again
  int *changed = gMap_get(&new_map, "F");
  assert(changed != NULL);
  assert(*changed == 55);

  printf("Changed value: %d\n", *changed);

  // Resize and retrieve both entries
  if (gMap_resize(&new_map, 10)) {
    assert(new_map.capacity == 10);
    int *a = gMap_get(&new_map, "A");
    int *f = gMap_get(&new_map, "F");

    assert(a != NULL);
    assert(f != NULL);
    assert(*a == 12);
    assert(*f == 55);

    printf("Capacity after resize: %zu\n", new_map.capacity);
    printf("A after resize: %d\n", *a);
    printf("F after resize: %d\n", *f);
  }

  for (size_t i = 0; i < new_map.capacity; i++) {
    free(new_map.entries[i].key);
    free(new_map.entries[i].value);
  }

  free(new_map.entries);
}

void testRemove() {
  gMap map = gMap_init(5);
  assert(map.entries != NULL);

  // Insert two colliding keys
  assert(gMap_set(&map, "A", &(int){100}, sizeof(int)));
  assert(gMap_set(&map, "F", &(int){200}, sizeof(int)));
  assert(map.size == 2);

  // Remove A and verify its tombstone
  assert(gMap_remove(&map, "A"));
  assert(map.size == 1);
  assert(map.capacity == 5);
  assert(gMap_get(&map, "A") == NULL);

  assert(map.entries[0].tombstone == true);
  assert(map.entries[0].key == NULL);
  assert(map.entries[0].value == NULL);

  printf("Removal successful.\n");

  // Retrieve F through the tombstone
  int *f = gMap_get(&map, "F");
  assert(f != NULL);
  assert(*f == 200);

  printf("Probing through tombstone successful.\n");

  // Overwrite F without creating a duplicate
  assert(gMap_set(&map, "F", &(int){999}, sizeof(int)));
  assert(map.size == 1);
  assert(map.entries[0].tombstone == true);
  assert(*(int *)gMap_get(&map, "F") == 999);

  printf("Overwrite through tombstone successful.\n");

  // Insert K, which should reuse A's grave
  assert(gMap_set(&map, "K", &(int){300}, sizeof(int)));
  assert(map.size == 2);
  assert(map.entries[0].tombstone == false);
  assert(strcmp(map.entries[0].key, "K") == 0);
  assert(*(int *)gMap_get(&map, "K") == 300);

  printf("Tombstone reuse successful.\n");

  // Attempt to remove nonexistent and already removed keys
  assert(gMap_remove(&map, "Z") == false);
  assert(gMap_remove(&map, "A") == false);
  assert(map.size == 2);

  printf("Invalid removal handled successfully.\n");

  // Release all allocated memory
  for (size_t i = 0; i < map.capacity; i++) {
    free(map.entries[i].key);
    free(map.entries[i].value);
  }

  free(map.entries);

  printf("All removal tests passed!\n");
}

int main() {
  // testHash();
  // testInit();
  // testSet();
  // testResize();
  // testGet();
  testRemove();
  return EXIT_SUCCESS;
}
