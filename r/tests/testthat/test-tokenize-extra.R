library(testthat)

tt <- token_types()

# --- README examples ---

test_that("README: jusqu'ici=>", {
  r <- tokenize("jusqu'ici=>")
  expect_equal(r$tokens, c("jusqu'", "ici", "=>"))
})

test_that("README: lecteur-rice-x-s", {
  r <- tokenize("lecteur-rice-x-s")
  expect_equal(r$tokens, "lecteur-rice-x-s")
})

test_that("README: peut-être--là", {
  r <- tokenize("peut-\u00eatre--l\u00e0")
  expect_equal(r$tokens, c("peut-\u00eatre", "--", "l\u00e0"))
})

test_that("README: correcteur·rices", {
  r <- tokenize("correcteur\u00b7rices")
  expect_equal(r$tokens, "correcteur\u00b7rices")
})

test_that("README: mais.maintenant", {
  r <- tokenize("mais.maintenant")
  expect_equal(r$tokens, c("mais", ".", "maintenant"))
})

test_that("README: [re]lecteur.rice.s", {
  r <- tokenize("[re]lecteur.rice.s")
  expect_equal(r$tokens, "[re]lecteur.rice.s")
})

test_that("README: autre(s)", {
  r <- tokenize("autre(s)")
  expect_equal(r$tokens, "autre(s)")
})

test_that("README: (autres)", {
  r <- tokenize("(autres)")
  expect_equal(r$tokens, c("(", "autres", ")"))
})

test_that("README: (autre(s))", {
  r <- tokenize("(autre(s))")
  expect_equal(r$tokens, c("(", "autre(s)", ")"))
})

test_that("README: oui..?", {
  r <- tokenize("oui..?")
  expect_equal(r$tokens, c("oui", "..?"))
})

test_that("README: dedans/dehors", {
  r <- tokenize("dedans/dehors")
  expect_equal(r$tokens, c("dedans", "/", "dehors"))
})

test_that("README: :happy: :) pour:", {
  r <- tokenize(":happy: :) pour:")
  expect_equal(r$tokens, c(":happy:", ":)", "pour", ":"))
})

test_that("README: citekey block", {
  r <- tokenize("[@becker_1982,p.12]")
  expect_equal(r$tokens, c("[", "@becker_1982", ",", "p.", "12", "]"))
})

# --- spaces field ---

test_that("spaces: single spaces between words", {
  r <- tokenize("le chat dort")
  expect_equal(r$spaces, c(TRUE, TRUE, FALSE))
})

test_that("spaces: no space before punctuation", {
  r <- tokenize("oui..?")
  expect_equal(r$spaces, c(FALSE, FALSE))
})

test_that("spaces: leading space is dropped", {
  r <- tokenize(" hello")
  expect_equal(r$tokens, "hello")
})

test_that("spaces: multiple spaces produce SPACESIGN token", {
  r <- tokenize("a  b")
  expect_equal(r$tokens, c("a", " ", "b"))
  expect_equal(r$types[2], tt[["SPACESIGN"]])
})

# --- sent_starts field ---

test_that("sent_starts: after strong punctuation", {
  r <- tokenize("oui..non")
  expect_equal(r$sent_starts[1], -1L)
  expect_equal(r$sent_starts[2], -1L)  # "..?" is PUNCTSTRONG
  expect_equal(r$sent_starts[3], 1L)   # "non" starts a sentence
})

test_that("sent_starts: after emoticon", {
  r <- tokenize(":-) oui")
  expect_equal(r$sent_starts[2], 1L)
})

test_that("sent_starts: after emoji", {
  r <- tokenize(":happy: oui")
  expect_equal(r$sent_starts[2], 1L)
})

test_that("sent_starts: after URL", {
  r <- tokenize("www.example.com oui")
  expect_equal(r$sent_starts[2], 1L)
})

test_that("sent_starts: first token is always -1", {
  r <- tokenize("hello")
  expect_equal(r$sent_starts[1], -1L)
})

test_that("sent_starts: consecutive strong punct doesn't trigger", {
  r <- tokenize("...?oui")
  # "...?" is one PUNCTSTRONG token, "oui" follows it
  expect_equal(r$sent_starts[2], 1L)
})

# --- offsets and lengths ---

test_that("offsets: ASCII text", {
  r <- tokenize("ab cd")
  expect_equal(r$offsets, c(0L, 3L))
  expect_equal(r$lengths, c(2L, 2L))
})

test_that("offsets: UTF-8 multibyte", {
  r <- tokenize("\u00e9t\u00e9")
  expect_equal(r$offsets[1], 0L)
  expect_equal(r$lengths[1], 5L)  # é(2) + t(1) + é(2) = 5 bytes
})

test_that("offsets: mixed ASCII and UTF-8", {
  r <- tokenize("a\u00e9b")
  expect_equal(r$offsets[1], 0L)
  expect_equal(r$lengths[1], 4L)  # a(1) + é(2) + b(1) = 4 bytes
})

test_that("offsets: reconstruction matches input", {
  text <- "le chat dort."
  r <- tokenize(text)
  reconstructed <- paste0(r$tokens, collapse = "")
  # Account for spaces between tokens
  expect_equal(nchar(text), sum(r$lengths) + sum(r$spaces))
})

# --- line_numbers ---

test_that("line_numbers: single line", {
  r <- tokenize("hello world")
  expect_equal(r$line_numbers, c(0L, 0L))
})

test_that("line_numbers: multiple newlines", {
  r <- tokenize("a\n\nb")
  expect_equal(r$line_numbers, c(0L, 1L, 2L, 2L))
})

test_that("line_numbers: newline at end", {
  r <- tokenize("a\n")
  expect_equal(r$line_numbers, c(0L, 1L))
})

# --- error handling ---

test_that("error: non-character input", {
  expect_error(tokenize(42))
  expect_error(tokenize(TRUE))
  expect_error(tokenize(NULL))
})

test_that("error: vector input", {
  expect_error(tokenize(c("a", "b")))
})

test_that("error: ttypify non-character", {
  expect_error(ttypify(42))
})

test_that("error: ttypify vector", {
  expect_error(ttypify(c("a", "b")))
})

# --- edge cases ---

test_that("edge: single character", {
  r <- tokenize("a")
  expect_equal(r$tokens, "a")
  expect_equal(r$types, tt[["WORD"]])
})

test_that("edge: single punctuation", {
  r <- tokenize(".")
  expect_equal(r$tokens, ".")
  expect_equal(r$types, tt[["PUNCTSTRONG"]])
})

test_that("edge: only spaces", {
  r <- tokenize("   ")
  expect_equal(length(r$tokens), 1)
  expect_equal(r$types, tt[["SPACESIGN"]])
})

test_that("edge: only newline", {
  r <- tokenize("\n")
  expect_equal(r$tokens, "\n")
  expect_equal(r$types, tt[["NEWLINE"]])
})

test_that("edge: unicode word", {
  r <- tokenize("\u00e9l\u00e8ve")
  expect_equal(r$tokens, "\u00e9l\u00e8ve")
  expect_equal(r$types, tt[["WORD"]])
})

test_that("edge: number with suffix", {
  r <- tokenize("10k")
  expect_equal(r$tokens, c("10", "k"))
  expect_equal(r$types, c(tt[["NUMBER"]], tt[["WORD"]]))
})

test_that("edge: arrow", {
  r <- tokenize("-->")
  expect_equal(r$tokens, "-->")
  expect_equal(r$types, tt[["PUNCT"]])
})

test_that("edge: equals arrow", {
  r <- tokenize("===>")
  expect_equal(r$tokens, "===>")
})

test_that("edge: apostrophe variants", {
  r <- tokenize("l'\u00e9t\u00e9")
  expect_equal(r$tokens[1], "l'")
  r2 <- tokenize("l\u2019\u00e9t\u00e9")
  expect_equal(r2$tokens[1], "l\u2019")
})

test_that("edge: degree sign abbreviation", {
  r <- tokenize("n\u00b0 47")
  expect_equal(r$tokens[1], "n\u00b0")
  expect_equal(r$types[1], tt[["ABBREV"]])
})

# --- ttypify: more cases ---

test_that("ttypify: empty string", {
  expect_equal(ttypify(""), -1)  # TS_START
})

test_that("ttypify: space", {
  expect_equal(ttypify(" "), tt[["SPACE"]])
})

test_that("ttypify: newline", {
  expect_equal(ttypify("\n"), tt[["NEWLINE"]])
})

test_that("ttypify: compound word", {
  expect_equal(ttypify("peut-\u00eatre"), tt[["WORD"]])
})

test_that("ttypify: inclusive word", {
  expect_equal(ttypify("lecteur-rice-x-s"), tt[["WORD"]])
})

test_that("ttypify: abbrev", {
  expect_equal(ttypify("p."), tt[["ABBREV"]])
  expect_equal(ttypify("\u00e9d."), tt[["ABBREV"]])
})

test_that("ttypify: number variants", {
  expect_equal(ttypify("0"), tt[["NUMBER"]])
  expect_equal(ttypify("3.14"), tt[["NUMBER"]])
  expect_equal(ttypify("1/2"), tt[["NUMBER"]])
})

test_that("ttypify: ordinal variants", {
  expect_equal(ttypify("1er"), tt[["ORDINAL"]])
  expect_equal(ttypify("2\u00e8me"), tt[["ORDINAL"]])
  expect_equal(ttypify("3\u1d49"), tt[["ORDINAL"]])
})

test_that("ttypify: emoticon variants", {
  expect_equal(ttypify(":)"), tt[["EMOTICON"]])
  expect_equal(ttypify(":("), tt[["EMOTICON"]])
  expect_equal(ttypify(":D"), tt[["EMOTICON"]])
  expect_equal(ttypify(";)"), tt[["EMOTICON"]])
  expect_equal(ttypify("x.x"), tt[["EMOTICON"]])
  expect_equal(ttypify("o_o"), tt[["EMOTICON"]])
})

test_that("ttypify: url variants", {
  expect_equal(ttypify("www."), tt[["URL"]])
  expect_equal(ttypify("http://"), tt[["URL"]])
  expect_equal(ttypify("https://"), tt[["URL"]])
})

test_that("ttypify: citekey variants", {
  expect_equal(ttypify("@user"), tt[["CITEKEY"]])
  expect_equal(ttypify("@_12xZle"), tt[["CITEKEY"]])
})

# --- token_types consistency ---

test_that("token_types: all values are unique", {
  types <- token_types()
  expect_equal(length(unique(types)), length(types))
})

test_that("token_types: values match C constants", {
  types <- token_types()
  expect_equal(types[["SPACE"]], 1L)
  expect_equal(types[["WORD"]], 2L)
  expect_equal(types[["COMPOUND"]], 3L)
  expect_equal(types[["PUNCTSTRONG"]], 4L)
  expect_equal(types[["PUNCT"]], 5L)
  expect_equal(types[["NUMBER"]], 6L)
  expect_equal(types[["URL"]], 7L)
  expect_equal(types[["CITEKEY"]], 8L)
  expect_equal(types[["EMOTICON"]], 9L)
  expect_equal(types[["EMOJI"]], 10L)
  expect_equal(types[["ABBREV"]], 11L)
  expect_equal(types[["CTRL"]], 12L)
  expect_equal(types[["ORDINAL"]], 13L)
  expect_equal(types[["NEWLINE"]], 14L)
  expect_equal(types[["SPACESIGN"]], 15L)
})

# --- result structure ---

test_that("result: has all 7 named elements", {
  r <- tokenize("test")
  expect_equal(names(r), c("tokens", "types", "spaces", "sent_starts",
                            "offsets", "lengths", "line_numbers"))
})

test_that("result: all vectors have same length", {
  r <- tokenize("le chat dort.")
  n <- length(r$tokens)
  expect_equal(length(r$types), n)
  expect_equal(length(r$spaces), n)
  expect_equal(length(r$sent_starts), n)
  expect_equal(length(r$offsets), n)
  expect_equal(length(r$lengths), n)
  expect_equal(length(r$line_numbers), n)
})

test_that("result: types are integers", {
  r <- tokenize("test")
  expect_type(r$types, "integer")
  expect_type(r$offsets, "integer")
  expect_type(r$lengths, "integer")
  expect_type(r$line_numbers, "integer")
  expect_type(r$sent_starts, "integer")
  expect_type(r$spaces, "logical")
  expect_type(r$tokens, "character")
})

# --- complex sentences ---

test_that("complex: full sentence", {
  r <- tokenize("Le quotidien, s'invente-t-il par mille.mani\u00e8re de braconner???")
  expect_true(length(r$tokens) > 5)
  expect_equal(r$tokens[1], "Le")
  expect_equal(r$tokens[length(r$tokens)], "???")
})

test_that("complex: mixed content", {
  r <- tokenize("Voir https://example.com pour plus d'infos :-)")
  expect_true("https://example.com" %in% r$tokens)
  expect_true(":-)" %in% r$tokens)
})

test_that("complex: inclusive + punctuation", {
  r <- tokenize("les humain.e.s sont là.")
  expect_true("humain.e.s" %in% r$tokens)
  expect_equal(r$tokens[length(r$tokens)], ".")
})
