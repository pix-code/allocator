#include "salloc.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>

#define PAGE_SIZE 0x100000000

typedef struct ChunkMetadata {
  struct ChunkMetadata *prev;
  size_t size;
  struct ChunkMetadata *next;
}(ChunkMetadata);

static size_t Arena_Size;
static void *Arena_Start;
static ChunkMetadata *Last_Chunk;

// static void print_chunk_metadata(void *c) {
  // ChunkMetadata *metadata = (ChunkMetadata *)c - 1;
  // printf("%p <- %p:0x%lx -> %p\n", metadata->prev, metadata, metadata->size,
         // metadata->next);
// }

// static void print_chunks() {
  // printf("\n-- Heap --\n");
  // if (Last_Chunk != NULL) {
    // ChunkMetadata *chunk = Arena_Start;
    // do {
      // print_chunk_metadata(chunk + 1);
    // } while ((chunk = chunk->next));
  // }
// }

static int salloc_init(void) {
  Arena_Size = PAGE_SIZE;
  Arena_Start = mmap(NULL, Arena_Size, PROT_READ | PROT_WRITE,
                     MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);

  if (Arena_Start == MAP_FAILED) {
    return 1;
  } else {
    return 0;
  }
}

static void *salloc_malloc(size_t size) {
  if (size <= 0 || size >= SIZE_MAX - 4096) {
    return NULL;
  }

  ChunkMetadata *new_chunk = NULL;

  if (Last_Chunk != NULL) {
    ChunkMetadata *chunk = Arena_Start;
    do {
      if (chunk->size == 0 &&
          (char *)chunk->next - ((char *)chunk + sizeof(ChunkMetadata)) >=
              (long int)size) {
        new_chunk = chunk;
        new_chunk->size = size;
        // printf("free ");
        break;
      }
    } while ((chunk = chunk->next));

    if (new_chunk == NULL) {
      // printf("new ");
      new_chunk = (ChunkMetadata *)((char *)Last_Chunk + sizeof(ChunkMetadata) + Last_Chunk->size);
      Last_Chunk->next = new_chunk;
      *new_chunk = (ChunkMetadata){Last_Chunk, size, NULL};
      Last_Chunk = new_chunk;
    }
  } else {
    // printf("start ");
    new_chunk = Arena_Start;
    *new_chunk = (ChunkMetadata){NULL, size, NULL};
    Last_Chunk = new_chunk;
  }

  // printf("malloc -> %p\n", new_chunk);
  return new_chunk + 1;
}

static void salloc_free(void *ptr) {
  // printf("free(%p)\n", (ChunkMetadata *)ptr - 1);
  if (ptr == NULL) {
    return;
  }

  ChunkMetadata *metadata = (ChunkMetadata *)ptr - 1;

  if (metadata->prev != NULL) {
    if (metadata->next == NULL) {
      Last_Chunk = metadata->prev;
      metadata->prev->next = NULL;
    } else if (metadata->prev->size == 0) {
      metadata->prev->next = metadata->next;
      metadata->next->prev = metadata->prev;
    } else if (metadata->next->size == 0) {
      metadata->next = metadata->next->next;
    }
  } else {
    if (metadata == Last_Chunk) {
      Last_Chunk = NULL;
    }
  }

  metadata->size = 0;
}

static void *salloc_calloc(size_t nmemb, size_t size) {
  // printf("calloc(0x%lx, 0x%lx)", nmemb, size);
  if (nmemb * size < nmemb || nmemb * size < size) {
    return NULL;
  }
  char *ptr = salloc_malloc(nmemb * size);

  if (ptr != NULL) {
    for (char *p = ptr; p < ptr + nmemb * size; p++) {
      *p = 0;
    }
  }

  return ptr;
}

static void *salloc_realloc(void *ptr, size_t size) {
  // printf("realloc(%p, 0x%lx)\n", ptr, size);
  salloc_free(ptr);
  return salloc_malloc(size);
}

static void salloc_teardown(void) { munmap(Arena_Start, Arena_Size); }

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
            .max_alignment = PAGE_SIZE,
        },
};

allocator_t *get_test_allocator(void) { return &salloc; }

allocator_t *get_bench_allocator(void) { return &salloc; }

/*int main() {
  salloc_init();

  // start with 4 0x10 chunks
  printf("=== Malloc ===\n");
  char *p1 = salloc_malloc(0x10);
  char *p2 = salloc_malloc(0x10);
  char *p3 = salloc_malloc(0x10);
  char *p4 = salloc_malloc(0x10);
  print_chunks();

  // free the middle two
  printf("\n=== Free ===\n");
  salloc_free(p2);
  salloc_free(p3);
  print_chunks();

  // allocate two chunks, one too big to fit in the hole and another perfectly
  // sized
  printf("\n=== Malloc ===\n");
  p2 = salloc_malloc(0x60);
  p3 = salloc_malloc(0x38);
  print_chunks();

  // free first and last chunks
  printf("\n=== Free ===\n");
  salloc_free(p1);
  salloc_free(p4);
  print_chunks();

  // allocate two chunks of 0x10
  printf("\n=== Malloc ===\n");
  p1 = salloc_malloc(0x10);
  p4 = salloc_malloc(0x10);
  print_chunks();

  printf("\n=== Free ===\n");
  salloc_free(p2);
  salloc_free(p4);
  print_chunks();

  printf("\n=== Free ===\n");
  salloc_free(p3);
  salloc_free(p1);
  print_chunks();

  printf("\n=== Malloc ===\n");
  salloc_malloc(0x68);
  salloc_malloc(0x68);
  salloc_malloc(0x68);
  salloc_malloc(0x68);
  print_chunks();

  salloc_teardown();
}*/
