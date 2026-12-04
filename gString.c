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

bool gString_insert(gString *s, size_t i, char *c) {
  if (s == NULL || s->characters == NULL || c == NULL) {
    return false;
  }

  if (i > s->size) {
    return false;
  }

  size_t new_length = strlen(c);

  if (new_length == 0) {
    return true;
  }

  // accound for the null terminator here
  if (new_length > SIZE_MAX - s->size - 1) {
    return false;
  }

  size_t required_cap = (new_length + 1) + s->size;

  if (required_cap > s->capacity) {
    if (SIZE_MAX / 2 < required_cap) {
      return false;
    }

    size_t double_cap = required_cap * 2;

    void *mem = realloc(s->characters, double_cap);

    if (mem == NULL) {
      return false;
    }

    s->characters = mem;
    s->capacity = double_cap;
  }

  // place where we want our existing characters to move to;
  char *move_dest = &s->characters[i + new_length];
  // where in our string are the characters to move located at:
  char *move_source = &s->characters[i];
  // how many bytes are the characters to move?
  size_t bytes_to_move = s->size - i + 1;

  memmove(move_dest, move_source, bytes_to_move);
  memcpy(move_source, c, new_length);

  s->size = s->size + new_length;

  return true;
}

bool gString_remove(gString *s, size_t start, size_t end) {
  if (s == NULL || s->characters == NULL) {
    return false;
  }

  if (end < start) {
    return false;
  }
  if (start >= s->size) {
    return false;
  }

  if (end >= s->size) {
    end = s->size - 1;
  }

  char *move_dest = &s->characters[start];
  char *move_source = &s->characters[end + 1];
  size_t bytes_to_move = s->size - end;

  memmove(move_dest, move_source, bytes_to_move);

  size_t removed_length = end - start + 1;
  s->size -= removed_length;

  return true;
}

bool gString_free(gString *s) {
  if (s == NULL || s->characters == NULL) {
    return false;
  }

  free(s->characters);
  *s = (gString){0};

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

void testInsert() {
  gString Puck = gString_init("Puck", 4);
  assert(Puck.characters != NULL);

  if (gString_insert(&Puck, 0, "King ") != false) {
    printf("%s\n", Puck.characters);
  };

  free(Puck.characters);

  gString Gobbo = gString_init("Gobbo", 5);
  assert(Gobbo.characters != NULL);

  if (gString_insert(&Gobbo, 3, "XX") != false) {
    printf("%s\n", Gobbo.characters);
  }

  free(Gobbo.characters);

  gString Goblin = gString_init("Goblin", 6);
  assert(Goblin.characters != NULL);

  if (gString_insert(&Goblin, 6, "!") != false) {
    printf("%s\n", Goblin.characters);
  }

  free(Goblin.characters);

  gString django = gString_init("Goblin", 2);
  assert(django.characters != NULL);

  if (gString_insert(&django, 2, "") != false) {
    printf("%s\n", django.characters);
  }

  free(django.characters);

  gString malicious_goblin = gString_init("Goblin", 6);
  assert(malicious_goblin.characters != NULL);

  if (gString_insert(&malicious_goblin, 7, "X") == false) {
    printf("Insert at unexisting index failed as expected.\n");
  }

  free(malicious_goblin.characters);
}

void testRemove() {
  gString goblin1 = gString_init("Goblin", 6);
  assert(goblin1.characters != NULL);

  if (gString_remove(&goblin1, 2, 4) != false) {
    printf("%s\n", goblin1.characters);
  }
  free(goblin1.characters);

  gString goblin2 = gString_init("Goblin", 6);
  assert(goblin2.characters != NULL);

  if (gString_remove(&goblin2, 0, 1) != false) {
    printf("%s\n", goblin2.characters);
  }
  free(goblin2.characters);

  gString goblin3 = gString_init("Goblin", 6);
  assert(goblin3.characters != NULL);

  if (gString_remove(&goblin3, 5, 5) != false) {
    printf("%s\n", goblin3.characters);
  }
  free(goblin3.characters);

  gString goblin4 = gString_init("Goblin", 6);
  assert(goblin4.characters != NULL);

  if (gString_remove(&goblin4, 3, 99) != false) {
    printf("%s\n", goblin4.characters);
  }
  free(goblin4.characters);

  gString goblin5 = gString_init("Goblin", 6);
  assert(goblin5.characters != NULL);

  if (gString_remove(&goblin5, 0, 5) != false) {
    if (strcmp(goblin5.characters, "") == 0) {
      printf("Goblin5 characters removed\n");
    }
  }
  free(goblin5.characters);

  gString goblin6 = gString_init("Goblin", 6);
  assert(goblin6.characters != NULL);

  if (gString_remove(&goblin6, 4, 2) == false) {
    printf("Start index cannot be bigger than end index.\n");
  }

  if (gString_remove(&goblin6, 6, 8) == false) {
    printf("Indices need to be in original strings range.\n");
  }

  free(goblin6.characters);
}

void testFree() {
  gString Gobbo = gString_init("Goblin", 6);
  assert(Gobbo.characters != NULL);

  if (gString_free(&Gobbo) == true) {
    printf("String freed.\n");
  }

  assert(Gobbo.characters == NULL);
  printf("%zu\n", Gobbo.capacity);
  printf("%zu\n", Gobbo.size);

  if (gString_free(&Gobbo) == false) {
    printf("String already freed.\n");
  }

  if (gstring_append(&Gobbo, "asdasd") == false) {
    printf("Cannot appened to freed string.\n");
  }
}

int main() {
  // testInit();
  // testAppend();
  // testChop();
  // testInsert();
  // testRemove();
  testFree();
  return EXIT_SUCCESS;
}
