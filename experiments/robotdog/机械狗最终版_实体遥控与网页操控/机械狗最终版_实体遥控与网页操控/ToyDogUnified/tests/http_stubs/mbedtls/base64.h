#pragma once
#include <cstring>
// Only substitutes authentication encoding in the host HTTP parser tests.
inline int mbedtls_base64_encode(unsigned char* output, size_t capacity, size_t* n,
                                 const unsigned char*, size_t) {
  constexpr char fake[] = "test-auth";
  if (capacity < sizeof(fake)) return -1;
  memcpy(output, fake, sizeof(fake));
  *n = sizeof(fake) - 1;
  return 0;
}
