/* R interface for jusquci tokenizer. */

#include <R.h>
#include <Rinternals.h>
#include <R_ext/Rdynload.h>
#include <limits.h>
#include <locale.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#include "parser.h"
#include "typifier.h"

/* Token type constants (must match parser.h) */
#define R_TS_SPACE      1
#define R_TS_WORD       2
#define R_TS_COMPOUND   3
#define R_TS_PUNCTSTRONG 4
#define R_TS_PUNCT      5
#define R_TS_NUMBER     6
#define R_TS_URL        7
#define R_TS_CITEKEY    8
#define R_TS_EMOTICON   9
#define R_TS_EMOJI      10
#define R_TS_ABBREV     11
#define R_TS_CTRL       12
#define R_TS_ORDINAL    13
#define R_TS_NEWLINE    14
#define R_TS_SPACESIGN  15

/* Convert UTF-8 string to jchar (uint32_t) array.
 * Returns a malloc'd buffer; caller must free. */
static jchar*
utf8_to_jchar(const char* str, int* out_len)
{
  size_t len = strlen(str);
  jchar* buf = malloc((len + 1) * sizeof(jchar));
  if (!buf) {
    *out_len = 0;
    return NULL;
  }
  mbstate_t state = {0};
  const char* p = str;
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

/* Convert a jchar substring to an R CHARSXP (UTF-8). */
static SEXP
jchar_to_charsxp(const jchar* str, int len)
{
  /* UTF-8 max 4 bytes per code point */
  size_t bufsize = (size_t)len * 4 + 1;
  char* buf = R_alloc(bufsize, 1);
  mbstate_t state = {0};
  size_t pos = 0;
  for (int i = 0; i < len; i++) {
    size_t r = wcrtomb(&buf[pos], (wchar_t)str[i], &state);
    if (r == (size_t)-1)
      break;
    pos += r;
  }
  buf[pos] = '\0';
  return Rf_mkChar(buf);
}

/* Check if a token type marks a sentence boundary (after this token). */
static int
is_sent_end(int ttype)
{
  return ttype == R_TS_EMOTICON || ttype == R_TS_EMOJI ||
         ttype == R_TS_URL || ttype == R_TS_PUNCTSTRONG;
}

SEXP
r_tokenize(SEXP r_text)
{
  if (TYPEOF(r_text) != STRSXP || LENGTH(r_text) != 1)
    Rf_error("expected a single string");

  const char* str = Rf_translateCharUTF8(STRING_ELT(r_text, 0));

  int len;
  jchar* jstr = utf8_to_jchar(str, &len);
  if (!jstr)
    Rf_error("memory allocation failed");

  /* First pass: count non-space tokens */
  TParser pst_count;
  init_parser(&pst_count, jstr, len);
  int n_tokens = 0;
  int ttype;
  while ((ttype = get_token(&pst_count)) != TS_END) {
    if (ttype != TS_SPACE)
      n_tokens++;
  }

  /* Allocate result vectors */
  SEXP r_tokens = PROTECT(Rf_allocVector(STRSXP, n_tokens));
  SEXP r_types = PROTECT(Rf_allocVector(INTSXP, n_tokens));
  SEXP r_spaces = PROTECT(Rf_allocVector(LGLSXP, n_tokens));
  SEXP r_sents = PROTECT(Rf_allocVector(INTSXP, n_tokens));
  SEXP r_offsets = PROTECT(Rf_allocVector(INTSXP, n_tokens));
  SEXP r_lengths = PROTECT(Rf_allocVector(INTSXP, n_tokens));
  SEXP r_lines = PROTECT(Rf_allocVector(INTSXP, n_tokens));

  /* Second pass: fill vectors */
  TParser pst;
  init_parser(&pst, jstr, len);
  int i = 0;
  int* types_buf = INTEGER(r_types);
  while ((ttype = get_token(&pst)) != TS_END) {
    if (ttype == TS_SPACE) {
      if (i > 0)
        LOGICAL(r_spaces)[i - 1] = 1;
      continue;
    }
    SET_STRING_ELT(r_tokens, i,
      jchar_to_charsxp(&jstr[pst.token.index], pst.token.length));
    types_buf[i] = ttype;
    LOGICAL(r_spaces)[i] = 0;
    INTEGER(r_offsets)[i] = pst.token.byte_index;
    INTEGER(r_lengths)[i] = pst.token.byte_length;
    INTEGER(r_lines)[i] = pst.token.line_number;
    i++;
  }

  /* Compute sent_starts: 1 if this token starts a sentence, -1 otherwise.
   * A token starts a sentence if the previous token was a sentence-end
   * type AND this token is not itself a sentence-end type. */
  int* sents_buf = INTEGER(r_sents);
  for (int y = 0; y < n_tokens; y++) {
    int prev = (y > 0) ? types_buf[y - 1] : R_TS_NEWLINE;
    if (is_sent_end(prev) && !is_sent_end(types_buf[y]))
      sents_buf[y] = 1;
    else
      sents_buf[y] = -1;
  }

  /* Build named list */
  SEXP result = PROTECT(Rf_allocVector(VECSXP, 7));
  SEXP names = PROTECT(Rf_allocVector(STRSXP, 7));
  SET_STRING_ELT(names, 0, Rf_mkChar("tokens"));
  SET_STRING_ELT(names, 1, Rf_mkChar("types"));
  SET_STRING_ELT(names, 2, Rf_mkChar("spaces"));
  SET_STRING_ELT(names, 3, Rf_mkChar("sent_starts"));
  SET_STRING_ELT(names, 4, Rf_mkChar("offsets"));
  SET_STRING_ELT(names, 5, Rf_mkChar("lengths"));
  SET_STRING_ELT(names, 6, Rf_mkChar("line_numbers"));
  Rf_setAttrib(result, R_NamesSymbol, names);

  SET_VECTOR_ELT(result, 0, r_tokens);
  SET_VECTOR_ELT(result, 1, r_types);
  SET_VECTOR_ELT(result, 2, r_spaces);
  SET_VECTOR_ELT(result, 3, r_sents);
  SET_VECTOR_ELT(result, 4, r_offsets);
  SET_VECTOR_ELT(result, 5, r_lengths);
  SET_VECTOR_ELT(result, 6, r_lines);

  free(jstr);
  UNPROTECT(9);
  return result;
}

SEXP
r_ttypify(SEXP r_text)
{
  if (TYPEOF(r_text) != STRSXP || LENGTH(r_text) != 1)
    Rf_error("expected a single string");

  const char* str = Rf_translateCharUTF8(STRING_ELT(r_text, 0));

  int len;
  jchar* jstr = utf8_to_jchar(str, &len);
  if (!jstr)
    Rf_error("memory allocation failed");

  int ttype = ttypify(jstr, len);
  free(jstr);

  SEXP result = PROTECT(Rf_allocVector(INTSXP, 1));
  INTEGER(result)[0] = ttype;
  UNPROTECT(1);
  return result;
}

/* Register native routines */
static const R_CallMethodDef call_methods[] = {
  {"r_tokenize", (DL_FUNC)&r_tokenize, 1},
  {"r_ttypify", (DL_FUNC)&r_ttypify, 1},
  {NULL, NULL, 0}
};

void
R_init_jusquci(DllInfo* dll)
{
  R_registerRoutines(dll, NULL, call_methods, NULL, NULL);
  R_useDynamicSymbols(dll, FALSE);
  setlocale(LC_CTYPE, "");
}
