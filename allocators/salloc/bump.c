#include "salloc.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>

static int arena_size;
static void *arena_start;
static void *pointer;

typedef struct {
  void *last;
  void *next;
  void *size;
} (ChunkMetaData);

static int salloc_init(void) {
  printf("init!!\n");
  arena_size = 100;
  arena_start = mmap(NULL, 100, PROT_READ | PROT_WRITE,
                     MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  pointer = arena_start;
  return 0;
}

static void *salloc_malloc(size_t size) {
  printf("malloc!!\n");
  pointer += 10;
  return pointer - 10;
}

static void *salloc_calloc(size_t nmemb, size_t size) {
  printf("calloc!!\n");
  return NULL;
}

static void *salloc_realloc(void *ptr, size_t size) {
  printf("realloc!!\n");
  return NULL;
}

static void salloc_free(void *ptr) {
  printf("free!!\n");
  if (pointer - 10 == ptr) {
    pointer -= 10;
  } else {
    printf("invalid free!!\n");
  }
}

static void salloc_teardown(void) {
  printf("teardown!!\n");
  munmap(arena_start, arena_size);
}

allocator_t salloc = {
    .malloc = salloc_malloc,
    .free = salloc_free,
    .realloc = salloc_realloc,
    .calloc = salloc_calloc,
    .init = salloc_init,
    .teardown = salloc_teardown,
    .name = "salloc",
    .author = "Duke B.",
    .version = "0.1.0",
    .description = "Simple allocator",
    .memory_backend = "none",
    .features =
        {
            .thread_safe = false,
            .per_thread_cache = false,
            .huge_page_support = false,
            .guard_pages = false,
            .guard_location = GUARD_NONE,
            .min_alignment = 8,
            .max_alignment = 4096,
        },
};
allocator_t *get_test_allocator(void) { return &salloc; }
allocator_t *get_bench_allocator(void) { return &salloc; }

int main() {
  printf("hi there!\n");
  salloc_init();
  char *firstptr = salloc_malloc(100);
  strcpy(firstptr, "5678");
  printf("this is allocated! %s\n", firstptr);
  char *secondptr = salloc_malloc(100);
  strcpy(secondptr, "1234");
  printf("this is also allocated! %s\n", secondptr);
  salloc_free(secondptr);
  secondptr = salloc_malloc(100);
  strcpy(secondptr, "2345");
  printf("this is the new allocated chunk! %s\n", secondptr);
  salloc_teardown();
}
