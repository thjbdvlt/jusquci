/* Declarative test runner: reads cases.tsv (generated from cases.json by jq)
 * and verifies the tokenizer against each case.
 *
 * TSV format (from `jq @tsv`):
 *   field 1: input (with \t \n \\ escapes)
 *   field 2: expected tokens, joined by | (each token also has \t \n \\ escapes)
 *   field 3: expected types, joined by | (may be empty)
 *
 * Usage: ./run_cases cases.tsv
 */

#include "../src/parser.h"
#include <limits.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

static int failures = 0;
static int total = 0;

/* Unescape \t \n \\ sequences in-place. */
static void
unescape(char* s)
{
  char* src = s;
  char* dst = s;
  while (*src) {
    if (src[0] == '\\' && src[1]) {
      switch (src[1]) {
        case 't':  *dst++ = '\t'; break;
        case 'n':  *dst++ = '\n'; break;
        case '\\': *dst++ = '\\'; break;
        default:   *dst++ = src[1]; break;
      }
      src += 2;
    } else {
      *dst++ = *src++;
    }
  }
  *dst = '\0';
}

/* Convert UTF-8 string to jchar array. */
static jchar*
to_jchar(const char* s, int* out_len)
{
  size_t len = strlen(s);
  jchar* buf = malloc((len + 1) * sizeof(jchar));
  mbstate_t state = {0};
  const char* p = s;
  int n = 0;
  while (*p) {
    wchar_t wc;
    size_t r = mbrtowc(&wc, p, MB_CUR_MAX, &state);
    if (r == (size_t)-1 || r == (size_t)-2)
      break;
    buf[n++] = (jchar)wc;
    p += r;
  }
  *out_len = n;
  return buf;
}

/* Split a string by delimiter. Returns array of strings (modifies input). */
static int
split(char* s, char delim, char* out[], int max)
{
  int n = 0;
  out[n++] = s;
  for (char* p = s; *p && n < max; p++) {
    if (*p == delim) {
      *p = '\0';
      out[n++] = p + 1;
    }
  }
  return n;
}

/* Tokenize input and compare against expected tokens/types. */
static void
check_case(const char* input, char* expected_tokens[], int n_expected,
  int expected_types[], int n_types)
{
  total++;

  int len;
  jchar* str = to_jchar(input, &len);
  TParser pst = {0};
  init_parser(&pst, str, len);

  char actual_tokens[64][256];
  int actual_types[64];
  int n_actual = 0;
  int ttype;

  while ((ttype = get_token(&pst)) != TS_END && n_actual < 64) {
    if (ttype == TS_SPACE)
      continue;
    int pos = 0;
    for (int i = 0; i < pst.token.length; i++) {
      char buf[MB_LEN_MAX];
      int r = wctomb(buf, (wchar_t)pst.str[pst.token.index + i]);
      if (r > 0) {
        memcpy(&actual_tokens[n_actual][pos], buf, (size_t)r);
        pos += r;
      }
    }
    actual_tokens[n_actual][pos] = '\0';
    actual_types[n_actual] = ttype;
    n_actual++;
  }
  free(str);

  if (n_actual != n_expected) {
    failures++;
    fprintf(stderr, "FAIL: input=%s: expected %d tokens, got %d\n",
      input, n_expected, n_actual);
    fprintf(stderr, "  expected:");
    for (int i = 0; i < n_expected; i++)
      fprintf(stderr, " [%s]", expected_tokens[i]);
    fprintf(stderr, "\n  actual:  ");
    for (int i = 0; i < n_actual; i++)
      fprintf(stderr, " [%s]", actual_tokens[i]);
    fprintf(stderr, "\n");
    return;
  }

  for (int i = 0; i < n_expected; i++) {
    if (strcmp(actual_tokens[i], expected_tokens[i]) != 0) {
      failures++;
      fprintf(stderr, "FAIL: input=%s token[%d]: expected [%s], got [%s]\n",
        input, i, expected_tokens[i], actual_tokens[i]);
    }
    if (n_types > 0 && i < n_types && actual_types[i] != expected_types[i]) {
      failures++;
      fprintf(stderr, "FAIL: input=%s token[%d]: expected type %d, got %d\n",
        input, i, expected_types[i], actual_types[i]);
    }
  }
}

int
main(int argc, char** argv)
{
  setlocale(LC_CTYPE, "");

  const char* path = argc > 1 ? argv[1] : "cases.tsv";
  FILE* f = fopen(path, "r");
  if (!f) {
    fprintf(stderr, "cannot open %s\n", path);
    return 1;
  }

  char line[4096];
  int line_num = 0;
  while (fgets(line, sizeof(line), f)) {
    line_num++;
    size_t ll = strlen(line);
    if (ll > 0 && line[ll - 1] == '\n')
      line[ll - 1] = '\0';

    if (line[0] == '\0' || line[0] == '#')
      continue;

    char* fields[3] = {NULL, NULL, NULL};
    int n_fields = split(line, '\t', fields, 3);
    if (n_fields < 2) {
      fprintf(stderr, "line %d: expected at least 2 tab-separated fields\n",
        line_num);
      failures++;
      total++;
      continue;
    }

    char* input = fields[0];
    char* tokens_field = fields[1];
    char* types_field = n_fields >= 3 ? fields[2] : NULL;

    unescape(input);

    /* split expected tokens by |, then unescape each one */
    char* expected_tokens[64];
    int n_expected = split(tokens_field, '|', expected_tokens, 64);
    for (int i = 0; i < n_expected; i++)
      unescape(expected_tokens[i]);

    /* split expected types by | */
    int expected_types[64];
    int n_types = 0;
    if (types_field && types_field[0]) {
      char* type_strs[64];
      n_types = split(types_field, '|', type_strs, 64);
      for (int i = 0; i < n_types; i++)
        expected_types[i] = atoi(type_strs[i]);
    }

    check_case(input, expected_tokens, n_expected, expected_types, n_types);
  }

  fclose(f);
  printf("%d/%d cases passed\n", total - failures, total);
  return failures > 0 ? 1 : 0;
}
