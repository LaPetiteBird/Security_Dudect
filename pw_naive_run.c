#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#define DUDECT_IMPLEMENTATION
#include "dudect.h"

#define PW_LEN          16
#define NOISE_ROUNDS    2000
#define AMPLIFICATION   4


static const uint8_t secret[PW_LEN] = "SecretPassword!";

// naive 
static int check_password_naive(const uint8_t *guess, const uint8_t *real, size_t len) {
  for (size_t i = 0; i < len; i++) {
    if (guess[i] != real[i]) {
      return 0;  // early exit
    }
  }
  return 1;
}


uint8_t do_one_computation(uint8_t *data) {


// amplification
  volatile uint8_t x = 0;
  for (int i = 0; i < NOISE_ROUNDS; i++) {
    x ^= (uint8_t)i;
  }

  for (int i = 0; i < AMPLIFICATION; i++) {
    x ^= (uint8_t)check_password_naive(data, secret, PW_LEN);
  }
  return x;
}


// class 0: mismatch at first byte
// class 1: mismatch only at last byte
void prepare_inputs(dudect_config_t *c, uint8_t *input_data, uint8_t *classes) {
  for (size_t i = 0; i < c->number_measurements; i++) {
    classes[i] = randombit();

    uint8_t *guess = input_data + (size_t)i * c->chunk_size;

    // start from the real secret
    memcpy(guess, secret, PW_LEN);

    if (classes[i] == 0) {
      guess[0] ^= 0xFF;
    } else {
      guess[PW_LEN - 1] ^= 0x01;
    }
  }
}

int main(int argc, char **argv) {
  (void)argc;
  (void)argv;

  dudect_config_t config = {
    .chunk_size = PW_LEN,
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
