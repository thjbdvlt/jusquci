/* Unit tests for jusquci core tokenizer.
 * Build: make -C tests
 * Run:   ./tests/test_tokenizer
 */

#include "../src/parser.h"
#include "../src/typifier.h"
#include <limits.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

static int failures = 0;
static int total = 0;

#define CHECK(cond, msg)                                                   \
  do {                                                                     \
    total++;                                                               \
    if (!(cond)) {                                                         \
      failures++;                                                          \
      fprintf(stderr, "FAIL: %s:%d: %s\n", __FILE__, __LINE__, msg);      \
    }                                                                      \
  } while (0)

/* Convert a UTF-8 string to jchar (uint32_t) array. */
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

/* Tokenize a UTF-8 string and return arrays of token texts and types. */
static int
tokenize(const char* input, char tokens[][64], int types[], int max_tokens)
{
  int len;
  jchar* str = to_jchar(input, &len);
  TParser pst;
  init_parser(&pst, str, len);

  int n = 0;
  int ttype;
  while ((ttype = get_token(&pst)) != TS_END && n < max_tokens) {
    if (ttype == TS_SPACE)
      continue;
    /* convert token back to UTF-8 */
    int pos = 0;
    for (int i = 0; i < pst.token.length; i++) {
      char buf[MB_LEN_MAX];
      int r = wctomb(buf, (wchar_t)pst.str[pst.token.index + i]);
      if (r > 0) {
        memcpy(&tokens[n][pos], buf, (size_t)r);
        pos += r;
      }
    }
    tokens[n][pos] = '\0';
    types[n] = ttype;
    n++;
  }
  free(str);
  return n;
}

/* Assert that input tokenizes to expected tokens with expected types. */
static void
check_tokens(const char* input,
  const char* expected[],
  const int expected_types[],
  int n_expected)
{
  char tokens[32][64];
  int types[32];
  int n = tokenize(input, tokens, types, 32);

  char msg[256];
  snprintf(msg, sizeof(msg), "input='%s': expected %d tokens, got %d",
    input, n_expected, n);
  CHECK(n == n_expected, msg);

  for (int i = 0; i < n && i < n_expected; i++) {
    snprintf(msg, sizeof(msg), "input='%s' token[%d]: expected '%s' (%d), got '%s' (%d)",
      input, i, expected[i], expected_types[i], tokens[i], types[i]);
    CHECK(strcmp(tokens[i], expected[i]) == 0, msg);
    CHECK(types[i] == expected_types[i], msg);
  }
}

/* Assert ttypify returns the expected type for a single token string. */
static void
check_ttypify(const char* input, int expected_type)
{
  int len;
  jchar* str = to_jchar(input, &len);
  int ttype = ttypify(str, len);
  free(str);

  char msg[256];
  snprintf(msg, sizeof(msg), "ttypify('%s'): expected %d, got %d",
    input, expected_type, ttype);
  CHECK(ttype == expected_type, msg);
}

int
main(void)
{
  setlocale(LC_CTYPE, "");

  /* --- words & elision --- */
  {
    const char* exp[] = { "jusqu'", "ici", "=>" };
    const int   typ[] = { TS_WORD, TS_WORD, TS_PUNCT };
    check_tokens("jusqu'ici=>", exp, typ, 3);
  }
  {
    const char* exp[] = { "celle-ci", "-->", "ici" };
    const int   typ[] = { TS_WORD, TS_PUNCT, TS_WORD };
    check_tokens("celle-ci-->ici", exp, typ, 3);
  }
  {
    const char* exp[] = { "entends", "-les" };
    const int   typ[] = { TS_WORD, TS_WORD };
    check_tokens("entends-les", exp, typ, 2);
  }

  /* --- inclusive language --- */
  {
    const char* exp[] = { "lecteur-rice-x-s" };
    const int   typ[] = { TS_WORD };
    check_tokens("lecteur-rice-x-s", exp, typ, 1);
  }
  {
    const char* exp[] = { "correcteur·rices" };
    const int   typ[] = { TS_WORD };
    check_tokens("correcteur·rices", exp, typ, 1);
  }
  {
    const char* exp[] = { "humaine.e.s" };
    const int   typ[] = { TS_WORD };
    check_tokens("humaine.e.s", exp, typ, 1);
  }
  {
    const char* exp[] = { "[re]lecteur.rice.s" };
    const int   typ[] = { TS_WORD };
    check_tokens("[re]lecteur.rice.s", exp, typ, 1);
  }
  {
    const char* exp[] = { "autre(s)" };
    const int   typ[] = { TS_WORD };
    check_tokens("autre(s)", exp, typ, 1);
  }

  /* --- compound words --- */
  {
    const char* exp[] = { "peut-être", "--", "là" };
    const int   typ[] = { TS_WORD, TS_PUNCT, TS_WORD };
    check_tokens("peut-être--là", exp, typ, 3);
  }
  {
    const char* exp[] = { "vaison-la-romaine" };
    const int   typ[] = { TS_WORD };
    check_tokens("vaison-la-romaine", exp, typ, 1);
  }

  /* --- punctuation --- */
  {
    const char* exp[] = { "mais", ".", "maintenant" };
    const int   typ[] = { TS_WORD, TS_PUNCTSTRONG, TS_WORD };
    check_tokens("mais.maintenant", exp, typ, 3);
  }
  {
    const char* exp[] = { "oui", "..?" };
    const int   typ[] = { TS_WORD, TS_PUNCTSTRONG };
    check_tokens("oui..?", exp, typ, 2);
  }
  {
    const char* exp[] = { "dedans", "/", "dehors" };
    const int   typ[] = { TS_WORD, TS_PUNCT, TS_WORD };
    check_tokens("dedans/dehors", exp, typ, 3);
  }
  {
    const char* exp[] = { "(", "autres", ")" };
    const int   typ[] = { TS_PUNCT, TS_WORD, TS_PUNCT };
    check_tokens("(autres)", exp, typ, 3);
  }
  {
    const char* exp[] = { "(", "autre(s)", ")" };
    const int   typ[] = { TS_PUNCT, TS_WORD, TS_PUNCT };
    check_tokens("(autre(s))", exp, typ, 3);
  }

  /* --- URL --- */
  {
    const char* exp[] = { "www.on-tenk.com" };
    const int   typ[] = { TS_URL };
    check_tokens("www.on-tenk.com", exp, typ, 1);
  }
  {
    const char* exp[] = { "https://example.com" };
    const int   typ[] = { TS_URL };
    check_tokens("https://example.com", exp, typ, 1);
  }

  /* --- citekey --- */
  {
    const char* exp[] = { "[", "@becker_1982", ",", "p.", "12", "]" };
    const int   typ[] = { TS_PUNCT, TS_CITEKEY, TS_PUNCT, TS_ABBREV, TS_NUMBER, TS_PUNCT };
    check_tokens("[@becker_1982,p.12]", exp, typ, 6);
  }

  /* --- numbers & ordinals --- */
  {
    const char* exp[] = { "12" };
    const int   typ[] = { TS_NUMBER };
    check_tokens("12", exp, typ, 1);
  }
  {
    const char* exp[] = { "12ème" };
    const int   typ[] = { TS_ORDINAL };
    check_tokens("12ème", exp, typ, 1);
  }
  {
    const char* exp[] = { "1ère" };
    const int   typ[] = { TS_ORDINAL };
    check_tokens("1ère", exp, typ, 1);
  }
  {
    const char* exp[] = { "10", "k" };
    const int   typ[] = { TS_NUMBER, TS_WORD };
    check_tokens("10k", exp, typ, 2);
  }

  /* --- abbreviations --- */
  {
    const char* exp[] = { "p." };
    const int   typ[] = { TS_ABBREV };
    check_tokens("p.", exp, typ, 1);
  }
  {
    const char* exp[] = { "éd." };
    const int   typ[] = { TS_ABBREV };
    check_tokens("éd.", exp, typ, 1);
  }

  /* --- emoticons & emoji --- */
  {
    const char* exp[] = { "=)" };
    const int   typ[] = { TS_EMOTICON };
    check_tokens("=)", exp, typ, 1);
  }
  {
    const char* exp[] = { ":-)" };
    const int   typ[] = { TS_EMOTICON };
    check_tokens(":-)", exp, typ, 1);
  }
  {
    const char* exp[] = { ";-)" };
    const int   typ[] = { TS_EMOTICON };
    check_tokens(";-)", exp, typ, 1);
  }
  {
    const char* exp[] = { ":happy:", ":)", "pour", ":" };
    const int   typ[] = { TS_EMOJI, TS_EMOTICON, TS_WORD, TS_PUNCTSTRONG };
    check_tokens(":happy: :) pour:", exp, typ, 4);
  }
  {
    const char* exp[] = { "ô.ô", "^^", "=)", ":", "-", ")", "xd" };
    const int   typ[] = { TS_EMOTICON, TS_EMOTICON, TS_EMOTICON, TS_PUNCTSTRONG, TS_PUNCT, TS_PUNCT, TS_EMOTICON };
    check_tokens("ô.ô^^=):-)xd", exp, typ, 7);
  }

  /* --- newlines --- */
  {
    const char* exp[] = { "les", "\n", "autres" };
    const int   typ[] = { TS_WORD, TS_NEWLINE, TS_WORD };
    check_tokens("les\nautres", exp, typ, 3);
  }

  /* --- HTML entities --- */
  {
    const char* exp[] = { "et", "&amp;", "quoi" };
    const int   typ[] = { TS_WORD, TS_PUNCT, TS_WORD };
    check_tokens("et&amp;quoi", exp, typ, 3);
  }

  /* --- empty input --- */
  {
    char tokens[1][64];
    int types[1];
    int n = tokenize("", tokens, types, 1);
    CHECK(n == 0, "empty input should produce 0 tokens");
  }

  /* --- ttypify --- */
  check_ttypify("-je", TS_WORD);
  check_ttypify("-on", TS_WORD);
  check_ttypify("1", TS_NUMBER);
  check_ttypify(".", TS_PUNCTSTRONG);
  check_ttypify("jelui", TS_WORD);
  check_ttypify("a.", TS_WORD);
  check_ttypify("cool", TS_WORD);
  check_ttypify("-", TS_PUNCT);
  check_ttypify("->", TS_PUNCT);
  check_ttypify("https://", TS_URL);
  check_ttypify("12ème", TS_ORDINAL);
  check_ttypify(":-)", TS_EMOTICON);
  check_ttypify(":happy:", TS_EMOJI);
  check_ttypify("@becker1982", TS_CITEKEY);

  /* --- summary --- */
  printf("%d/%d tests passed\n", total - failures, total);
  if (failures > 0) {
    printf("%d FAILURES\n", failures);
    return 1;
  }
  return 0;
}
