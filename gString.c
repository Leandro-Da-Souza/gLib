#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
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

  // account the terminating character for allocation.
  capacity++;

  void *mem = malloc(capacity);

  if (mem == NULL) {
    return (gString){0};
  }

  // normally length would be the size without the terminator, but since cap can
  // be bigger the the actual length of the string we need to do this.
  size_t required_bytes = length + 1;
  memcpy(mem, c, required_bytes);

  return (gString){.size = length, .capacity = capacity, .characters = mem};
};

bool gstring_append(gString *g, char *c) {
  if (c == NULL || g == NULL || g->characters == NULL) {
    return false;
  }

  size_t incoming_length = strlen(c);

  // incoming strlen is 0? you called this with no value? why would you even do
  // this?
  if (incoming_length == 0) {
    return true;
  }

  if (incoming_length > SIZE_MAX - (g->size)) {
    return false;
  }

  size_t required_capacity = incoming_length + g->size;

  if (required_capacity == SIZE_MAX) {
    return false;
  }

  // account for that terminating null,
  required_capacity++;

  // double the cap if if we are reaching
  if (required_capacity > g->capacity) {
    if (SIZE_MAX / 2 < required_capacity) {
      return false;
    }

    size_t double_cap = required_capacity * 2;

    void *mem = realloc(g->characters, double_cap);

    if (mem == NULL) {
      return false;
    }

    g->characters = mem;
    g->capacity = double_cap;
  }

  char *dest = &g->characters[g->size];
  memcpy(dest, c, (incoming_length + 1));
  g->size += incoming_length;

  return true;
}

bool gString_chop(gString *s, size_t n) {
  if (s == NULL || s->characters == NULL) {
    return false;
  }

  if (n == 0) {
    return true;
  }

  if (n >= s->size) {
    s->size = 0;
  } else {
    s->size -= n;
  }

  s->characters[s->size] = '\0';

  return true;
}

void testAppend() {
  gString gobbo = gString_init("Gobbo", 6);
  assert(gobbo.characters != NULL);

  printf("%s\n", gobbo.characters);
  printf("%zu\n", gobbo.size);
  printf("%zu\n", gobbo.capacity);

  if (gstring_append(&gobbo, " King") == false) {
    printf("Appending failed. #1\n");
  }

  printf("%s\n", gobbo.characters);
  printf("%zu\n", gobbo.size);
  printf("%zu\n", gobbo.capacity);

  if (gstring_append(&gobbo, "!") == false) {
    printf("Appending failed. #2\n");
  }

  printf("%s\n", gobbo.characters);
  printf("%zu\n", gobbo.size);
  printf("%zu\n", gobbo.capacity);

  if (gstring_append(&gobbo, "") == true) {
    printf("Empty string appened return true.\n");
  } else {
    printf("Empty append failed. \n");
  }

  if (gstring_append(&gobbo, " of the Heap") == false) {
    printf("Appending failed. #3\n");
  }

  if (gstring_append(&gobbo, NULL) == false) {
    printf("Null Append returned false.\n");
  }

  printf("%s\n", gobbo.characters);
  printf("%zu\n", gobbo.size);
  printf("%zu\n", gobbo.capacity);

  free(gobbo.characters);
}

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

void testChop() {
  gString Gobbo = gString_init("Goblin", 6);

  assert(Gobbo.characters != NULL);

  printf("%s\n", Gobbo.characters);
  printf("%zu\n", Gobbo.size);
  printf("%zu\n", Gobbo.capacity);

  if (gString_chop(&Gobbo, 3) == true) {
    printf("%s\n", Gobbo.characters);
    printf("%zu\n", Gobbo.size);
    printf("%zu\n", Gobbo.capacity);
  };

  if (gString_chop(&Gobbo, 0) == true) {
    printf("Chopping 0 and should return original string:\n");
    printf("%s\n", Gobbo.characters);
  }

  if (gString_chop(&Gobbo, 15) == true) {
    printf("If chop is more than the size of string, delete whole thing");
    printf("%s\n", Gobbo.characters);
  }
  free(Gobbo.characters);
}

int main() {
  // testInit();
  // testAppend();
  testChop();
  return EXIT_SUCCESS;
}
