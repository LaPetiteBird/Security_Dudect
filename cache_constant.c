
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#define DUDECT_IMPLEMENTATION
#include "src/dudect.h"

#define NUM_ENTRIES 256
#define STRIDE      256

static uint8_t big_table[NUM_ENTRIES * STRIDE];
static int table_initialized = 0;

static void init_table(void) {
  if (!table_initialized) {
    randombytes(big_table, sizeof(big_table));
    table_initialized = 1;
  }
}



static uint8_t ct_eq_mask(uint8_t x, uint8_t y) {
  uint8_t v = (uint8_t)(x ^ y);   


  v |= (uint8_t)(v >> 4);
  v |= (uint8_t)(v >> 2);
  v |= (uint8_t)(v >> 1);
  v &= 1u;


  v = (uint8_t)(1u - v); 

  return (uint8_t)(0u - v);
}


// always walk the whole table.
uint8_t do_one_computation(uint8_t *data) {
  init_table();

  uint8_t idx = data[0];
  uint8_t acc = 0;

  // touch all entries
  for (uint32_t i = 0; i < NUM_ENTRIES; i++) {
    size_t offset = (size_t)i * STRIDE;
    uint8_t val = big_table[offset];

    uint8_t mask = ct_eq_mask((uint8_t)i, idx);  
    acc ^= (uint8_t)(val & mask);
  }

  return acc;
}


//class 0: idx in {0..3}
//class 1: idx in {4..255}

void prepare_inputs(dudect_config_t *c, uint8_t *input_data, uint8_t *classes) {
  init_table();

  for (size_t i = 0; i < c->number_measurements; i++) {
    classes[i] = randombit();

    uint8_t *buf = input_data + (size_t)i * c->chunk_size;
    uint8_t r;

    if (classes[i] == 0) {
      randombytes(&r, 1);
      buf[0] = (uint8_t)(r & 3);
    } else {
      randombytes(&r, 1);
      buf[0] = (uint8_t)(4 + (r % (NUM_ENTRIES - 4)));
    }
  }
}

int main(int argc, char **argv) {
  (void)argc;
  (void)argv;

  dudect_config_t config = {
    .chunk_size = 1,
    .number_measurements = 100000,
  };

  dudect_ctx_t ctx;
  dudect_init(&ctx, &config);

  for (;;) {
    (void)dudect_main(&ctx);
  }

  dudect_free(&ctx);
  return 0;
}
