#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
  size_t size;
  size_t capacity;
  char *characters;
} gString;

gString gString_init(const char *c, size_t cap) {
  if (c == NULL) {
    return (gString){0};
  }

  size_t length = strlen(c);
  size_t capacity = (length > cap ? length : cap);

  if (capacity == SIZE_MAX) {
    return (gString){0};
  }

  capacity++;

  void *mem = malloc(capacity);

  if (mem == NULL) {
    return (gString){0};
  }

  memcpy(mem, c, (length + 1));

  return (gString){.size = length, .capacity = capacity, .characters = mem};
};

void testInit() {
  gString goblin = gString_init("Goblin", 0);

  assert(goblin.characters != NULL);

  printf("string: %s | size: %zu | capacity: %zu\n", goblin.characters,
         goblin.size, goblin.capacity);

  free(goblin.characters);

  gString gobbo = gString_init("Goblin", 2);

  assert(gobbo.characters != NULL);

  printf("string: %s | size: %zu | capacity: %zu\n", gobbo.characters,
         gobbo.size, gobbo.capacity);

  free(gobbo.characters);

  gString goblino = gString_init("Goblin", 20);

  assert(goblino.characters != NULL);

  printf("string: %s | size: %zu | capacity: %zu\n", goblino.characters,
         goblino.size, goblino.capacity);

  free(goblino.characters);

  gString nothing = gString_init("", 0);

  assert(nothing.characters != NULL);

  printf("string: %s | size: %zu | capacity: %zu\n", nothing.characters,
         nothing.size, nothing.capacity);

  free(nothing.characters);

  gString nullish = gString_init(NULL, 0);

  assert(nullish.characters == NULL);

  gString max = gString_init("GOBLIN", SIZE_MAX);

  assert(max.characters == NULL);
}

int main() {
  testInit();
  return EXIT_SUCCESS;
}
