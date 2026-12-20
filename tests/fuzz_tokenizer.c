/* libFuzzer harness for jusquci tokenizer.
 *
 * Maps fuzzer input bytes to interesting Unicode code points so the
 * fuzzer efficiently explores the parser's state space (French letters,
 * punctuation, emoticon characters, inclusive language markers, etc.)
 *
 * Build:  make -C tests fuzz
 * Run:    make -C tests fuzz-run FUZZ_TIME=60
 */

#include "../src/parser.h"
#include "../src/typifier.h"
#include <locale.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* Map a byte to an interesting code point for the tokenizer.
 * Weighted towards characters that trigger distinct parser code paths. */
static jchar
map_byte(uint8_t b)
{
  /* Common ASCII letters (lowercase + uppercase) */
  if (b < 26)
    return (jchar)('a' + b);
  if (b < 52)
    return (jchar)('A' + (b - 26));

  /* French accented characters */
  static const jchar french[] = {
    0x00E0, 0x00E2, 0x00E4, 0x00E7, 0x00E8, 0x00E9, 0x00EA, 0x00EB,
    0x00EE, 0x00EF, 0x00F4, 0x00F6, 0x00F9, 0x00FB, 0x00FC, 0x0153,
    0x00C0, 0x00C2, 0x00C7, 0x00C8, 0x00C9, 0x00CA, 0x00CB, 0x00CE,
    0x00CF, 0x00D4, 0x00D9, 0x00DB, 0x00DC,
  };
  if (b < 52 + 29)
    return french[b - 52];

  /* Digits */
  if (b < 52 + 29 + 10)
    return (jchar)('0' + (b - 52 - 29));

  /* Structural / punctuation characters the parser cares about */
  static const jchar special[] = {
    '-', '-', '-',                   /* hyphen (weighted: very common) */
    '\'', 0x2019, 0x2018,           /* apostrophes */
    '.', '.', '.',                   /* dot (weighted) */
    ',', ';', ':', '!', '?', 0x2026,
    '(', ')', '[', ']', '{', '}',
    '/', '\\', '|', '+', '=', '*', '^', '~', '&', '#', '@', '%',
    '<', '>', '"', '`',
    ' ', ' ', ' ',                   /* space (weighted) */
    '\t', '\n', '\r',
    0x00B7,                          /* · (middle dot, inclusive lang) */
    0x00B0,                          /* ° (degree) */
    0x2026,                          /* … (ellipsis) */
    0x00AB, 0x00BB,                  /* « » */
    /* emoticon components */
    'o', 'O', 'x', 'X', 'v', 'V', 'd', 'D', 'p', 'P', 's', 'S', '3',
    /* ordinal suffix chars */
    'e', 'r', 0x1D49,                /* ᵉ */
    /* URL starters */
    'w', 'h', 't', 'p', ':',
    /* citekey */
    '_',
    /* zero-width and control */
    0x200B, 0x0000, 0x0001, 0x007F,
    /* high code points (edge cases) */
    0xFFFF, 0x10FFFF, 0xD800,        /* invalid: surrogate, max */
    /* more letters for word building */
    'b', 'c', 'f', 'g', 'j', 'k', 'l', 'm', 'n', 'q', 'r', 's', 't',
    'u', 'z', 'y',
  };
  static const size_t n_special = sizeof(special) / sizeof(special[0]);
  if (b >= 52 + 29 + 10 && b < 52 + 29 + 10 + n_special)
    return special[b - 52 - 29 - 10];

  /* Fallback: use the raw byte value as a code point */
  return (jchar)b;
}

int
LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
  static int locale_set = 0;
  if (!locale_set) {
    setlocale(LC_CTYPE, "C.UTF-8");
    locale_set = 1;
  }

  if (size == 0)
    return 0;

  /* Cap input size to keep each iteration fast */
  if (size > 512)
    size = 512;

  int len = (int)size;
  jchar* str = malloc(((size_t)len + 1) * sizeof(jchar));
  if (!str)
    return 0;

  for (size_t i = 0; i < size; i++)
    str[i] = map_byte(data[i]);

  TParser pst = {0};
    init_parser(&pst, str, len);

  /* Run the tokenizer. Cap iterations to catch infinite loops:
   * each get_token call must advance pos or return TS_END. */
  int ttype;
  int max_iterations = len * 4 + 16;
  int iterations = 0;
  while ((ttype = get_token(&pst)) != TS_END) {
    if (++iterations > max_iterations) {
      /* Potential infinite loop — abort to flag it */
      free(str);
      __builtin_trap();
    }
  }

  /* Also exercise ttypify on each token boundary */
  TParser pst2 = {0};
  init_parser(&pst2, str, len);
  while (get_token(&pst2) != TS_END) {
    if (pst2.token.length > 0 && pst2.token.index >= 0 &&
        pst2.token.index + pst2.token.length <= len) {
      (void)ttypify(&str[pst2.token.index], pst2.token.length);
    }
  }

  free(str);
  return 0;
}
