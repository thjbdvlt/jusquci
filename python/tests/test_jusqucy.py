"""Unit tests for jusqucy Python bindings."""

import sys
import os

sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))

import jusqucy  # noqa: E402
from jusqucy.jusqucy import get_ttype_norm  # noqa: E402
from jusqucy.ttypes import TokenType  # noqa: E402

FAILURES = 0
TOTAL = 0


def check(cond, msg):
    global FAILURES, TOTAL
    TOTAL += 1
    if not cond:
        FAILURES += 1
        print(f"FAIL: {msg}")


def check_tokenize(text, expected_words, expected_types):
    words, types, spaces, sents, offsets, lengths, lines = jusqucy.tokenize(text)
    check(words == expected_words,
          f"tokenize({text!r}): words {words} != {expected_words}")
    check(types == expected_types,
          f"tokenize({text!r}): types {types} != {expected_types}")
    n = len(expected_words)
    check(len(spaces) == n and len(sents) == n and len(offsets) == n
          and len(lengths) == n and len(lines) == n,
          f"tokenize({text!r}): list length mismatch")


def check_ttypify(text, expected_type):
    result = jusqucy.ttypify(text)
    check(result == expected_type,
          f"ttypify({text!r}): got {result}, expected {expected_type}")


# --- words & elision ---
check_tokenize("jusqu'ici", ["jusqu'", "ici"],
               [TokenType.WORD.value, TokenType.WORD.value])
check_tokenize("entends-les", ["entends", "-les"],
               [TokenType.WORD.value, TokenType.WORD.value])

# --- inclusive language ---
check_tokenize("lecteur-rice-x-s", ["lecteur-rice-x-s"], [TokenType.WORD.value])
check_tokenize("humaine.e.s", ["humaine.e.s"], [TokenType.WORD.value])
check_tokenize("correcteur·rices", ["correcteur·rices"], [TokenType.WORD.value])
check_tokenize("autre(s)", ["autre(s)"], [TokenType.WORD.value])
check_tokenize("[re]lecteur.rice.s", ["[re]lecteur.rice.s"], [TokenType.WORD.value])

# --- compound words ---
check_tokenize("peut-être", ["peut-être"], [TokenType.WORD.value])
check_tokenize("vaison-la-romaine", ["vaison-la-romaine"], [TokenType.WORD.value])

# --- punctuation ---
check_tokenize("mais.maintenant", ["mais", ".", "maintenant"],
               [TokenType.WORD.value, TokenType.PUNCTSTRONG.value, TokenType.WORD.value])
check_tokenize("oui..?", ["oui", "..?"],
               [TokenType.WORD.value, TokenType.PUNCTSTRONG.value])
check_tokenize("(autres)", ["(", "autres", ")"],
               [TokenType.PUNCT.value, TokenType.WORD.value, TokenType.PUNCT.value])
check_tokenize("(autre(s))", ["(", "autre(s)", ")"],
               [TokenType.PUNCT.value, TokenType.WORD.value, TokenType.PUNCT.value])

# --- URL ---
check_tokenize("www.on-tenk.com", ["www.on-tenk.com"], [TokenType.URL.value])
check_tokenize("https://example.com", ["https://example.com"], [TokenType.URL.value])

# --- citekey ---
check_tokenize("@becker_1982", ["@becker_1982"], [TokenType.CITEKEY.value])

# --- numbers & ordinals ---
check_tokenize("12", ["12"], [TokenType.NUMBER.value])
check_tokenize("12ème", ["12ème"], [TokenType.ORDINAL.value])
check_tokenize("1ère", ["1ère"], [TokenType.ORDINAL.value])

# --- abbreviations ---
check_tokenize("p.", ["p."], [TokenType.ABBREV.value])
check_tokenize("éd.", ["éd."], [TokenType.ABBREV.value])

# --- emoticons & emoji ---
check_tokenize("=)", ["=)"], [TokenType.EMOTICON.value])
check_tokenize(":-)", [":-)"], [TokenType.EMOTICON.value])
check_tokenize(";-)", [";-)"], [TokenType.EMOTICON.value])
check_tokenize(":happy:", [":happy:"], [TokenType.EMOJI.value])
check_tokenize("^^", ["^^"], [TokenType.EMOTICON.value])
check_tokenize("ô.ô", ["ô.ô"], [TokenType.EMOTICON.value])
check_tokenize("xd", ["xd"], [TokenType.EMOTICON.value])

# --- newlines ---
check_tokenize("les\nautres", ["les", "\n", "autres"],
               [TokenType.WORD.value, TokenType.NEWLINE.value, TokenType.WORD.value])

# --- HTML entities ---
check_tokenize("et&amp;quoi", ["et", "&amp;", "quoi"],
               [TokenType.WORD.value, TokenType.PUNCT.value, TokenType.WORD.value])

# --- empty input ---
result = jusqucy.tokenize("")
check(all(len(lst) == 0 for lst in result), "empty input should return empty lists")

# --- byte offsets ---
words, types, spaces, sents, offsets, lengths, lines = jusqucy.tokenize("é à")
check(offsets[0] == 0 and lengths[0] == 2, "byte offset for 'é' (2 bytes in UTF-8)")
check(offsets[1] == 3 and lengths[1] == 2, "byte offset for 'à' after space")

# --- line numbers ---
words, types, spaces, sents, offsets, lengths, lines = jusqucy.tokenize("a\nb\nc")
check(lines == [0, 1, 1, 2, 2],
      f"line numbers: {lines}")

# --- ttypify ---
check_ttypify("-je", TokenType.WORD.value)
check_ttypify("-on", TokenType.WORD.value)
check_ttypify("1", TokenType.NUMBER.value)
check_ttypify(".", TokenType.PUNCTSTRONG.value)
check_ttypify("jelui", TokenType.WORD.value)
check_ttypify("cool", TokenType.WORD.value)
check_ttypify("-", TokenType.PUNCT.value)
check_ttypify("->", TokenType.PUNCT.value)
check_ttypify("https://", TokenType.URL.value)
check_ttypify("12ème", TokenType.ORDINAL.value)
check_ttypify(":-)", TokenType.EMOTICON.value)
check_ttypify(":happy:", TokenType.EMOJI.value)
check_ttypify("@becker1982", TokenType.CITEKEY.value)
check_ttypify("=)", TokenType.EMOTICON.value)

# --- get_ttype_norm ---
check(get_ttype_norm(TokenType.EMOTICON.value) == ":)", "norm emoticon")
check(get_ttype_norm(TokenType.EMOJI.value) == ":)", "norm emoji")
check(get_ttype_norm(TokenType.URL.value) == "https://", "norm url")
check(get_ttype_norm(TokenType.NUMBER.value) == "2", "norm number")
check(get_ttype_norm(TokenType.ORDINAL.value) == "2e", "norm ordinal")
check(get_ttype_norm(TokenType.WORD.value) == 0, "norm word (no norm)")

# --- summary ---
print(f"{TOTAL - FAILURES}/{TOTAL} tests passed")
sys.exit(1 if FAILURES else 0)
