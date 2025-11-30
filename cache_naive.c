#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#define DUDECT_IMPLEMENTATION
#include "src/dudect.h"

#define NUM_ENTRIES 256          // number of table entries
#define STRIDE      256          // bytes between entries 
#define REPEATS     32           // repeat access to amplify timing difference

static uint8_t big_table[NUM_ENTRIES * STRIDE];
static int table_initialized = 0;


static void init_table(void) {
  if (!table_initialized) {
    randombytes(big_table, sizeof(big_table));
    table_initialized = 1;
  }
}


uint8_t do_one_computation(uint8_t *data) {
  init_table();

  uint8_t idx = data[0];                 
  size_t offset = (size_t)idx * STRIDE;  // pick one cache line

  volatile uint8_t acc = 0;
  for (int r = 0; r < REPEATS ; r++) {
    acc ^= big_table[offset];           // same line, multiple times
  }
  return acc;
}


void prepare_inputs(dudect_config_t *c, uint8_t *input_data, uint8_t *classes) {
  init_table();

  for (size_t i = 0; i < c->number_measurements; i++) {
    classes[i] = randombit();

    uint8_t *buf = input_data + (size_t)i * c->chunk_size;
    uint8_t r;

    if (classes[i] == 0) {
      // class 0
      randombytes(&r, 1);
      buf[0] = (uint8_t)(r & 3);
    } else {
      // class 1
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
    .number_measurements = 100000 
  };

  dudect_ctx_t ctx;
  dudect_init(&ctx, &config);

  for (;;) {
    (void)dudect_main(&ctx);
  }

  dudect_free(&ctx);
  return 0;
}
