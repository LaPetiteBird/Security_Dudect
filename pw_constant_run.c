
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#define DUDECT_IMPLEMENTATION
#include "src/dudect.h"

#define PW_LEN 16

static const uint8_t secret[PW_LEN] = "SecretPassword!"; 

// constant time style 
static int check_password_ct(const uint8_t *guess, const uint8_t *real, size_t len) {
  uint8_t diff = 0;
  for (size_t i = 0; i < len; i++) {
    diff |= (uint8_t)(guess[i] ^ real[i]);
  }
  return diff == 0;  // 1 if equal, 0 otherwise
}

uint8_t do_one_computation(uint8_t *data) {
  int ok = check_password_ct(data, secret, PW_LEN);
  return (uint8_t)ok;
}

void prepare_inputs(dudect_config_t *c, uint8_t *input_data, uint8_t *classes) {

  //   class 0 mismatch at first byte
  //   class 1 mismatch only at last byte
  for (size_t i = 0; i < c->number_measurements; i++) {
    classes[i] = randombit();

    uint8_t *guess = input_data + (size_t)i * c->chunk_size;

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
    .number_measurements = 1e6,
  };

  dudect_ctx_t ctx;
  dudect_init(&ctx, &config);


  for (;;) {
    (void)dudect_main(&ctx);
  }
  dudect_free(&ctx);
  return 0;
}
