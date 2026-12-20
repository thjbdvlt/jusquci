library(testthat)

tt <- token_types()

test_that("words and elision", {
  r <- tokenize("jusqu'ici")
  expect_equal(r$tokens, c("jusqu'", "ici"))
  expect_equal(r$types, c(tt[["WORD"]], tt[["WORD"]]))

  r <- tokenize("entends-les")
  expect_equal(r$tokens, c("entends", "-les"))
  expect_equal(r$types, c(tt[["WORD"]], tt[["WORD"]]))
})

test_that("inclusive language", {
  r <- tokenize("lecteur-rice-x-s")
  expect_equal(r$tokens, "lecteur-rice-x-s")
  expect_equal(r$types, tt[["WORD"]])

  r <- tokenize("humaine.e.s")
  expect_equal(r$tokens, "humaine.e.s")

  r <- tokenize("correcteur\u00b7rices")
  expect_equal(r$tokens, "correcteur\u00b7rices")

  r <- tokenize("autre(s)")
  expect_equal(r$tokens, "autre(s)")

  r <- tokenize("[re]lecteur.rice.s")
  expect_equal(r$tokens, "[re]lecteur.rice.s")
})

test_that("compound words", {
  r <- tokenize("peut-\u00eatre")
  expect_equal(r$tokens, "peut-\u00eatre")
  expect_equal(r$types, tt[["WORD"]])

  r <- tokenize("vaison-la-romaine")
  expect_equal(r$tokens, "vaison-la-romaine")
})

test_that("punctuation", {
  r <- tokenize("mais.maintenant")
  expect_equal(r$tokens, c("mais", ".", "maintenant"))
  expect_equal(r$types, c(tt[["WORD"]], tt[["PUNCTSTRONG"]], tt[["WORD"]]))

  r <- tokenize("oui..?")
  expect_equal(r$tokens, c("oui", "..?"))
  expect_equal(r$types, c(tt[["WORD"]], tt[["PUNCTSTRONG"]]))

  r <- tokenize("(autres)")
  expect_equal(r$tokens, c("(", "autres", ")"))
  expect_equal(r$types, c(tt[["PUNCT"]], tt[["WORD"]], tt[["PUNCT"]]))

  r <- tokenize("(autre(s))")
  expect_equal(r$tokens, c("(", "autre(s)", ")"))
})

test_that("URL", {
  r <- tokenize("www.on-tenk.com")
  expect_equal(r$tokens, "www.on-tenk.com")
  expect_equal(r$types, tt[["URL"]])

  r <- tokenize("https://example.com")
  expect_equal(r$tokens, "https://example.com")
  expect_equal(r$types, tt[["URL"]])
})

test_that("citekey", {
  r <- tokenize("@becker_1982")
  expect_equal(r$tokens, "@becker_1982")
  expect_equal(r$types, tt[["CITEKEY"]])
})

test_that("numbers and ordinals", {
  r <- tokenize("12")
  expect_equal(r$types, tt[["NUMBER"]])

  r <- tokenize("12\u00e8me")
  expect_equal(r$tokens, "12\u00e8me")
  expect_equal(r$types, tt[["ORDINAL"]])

  r <- tokenize("1\u00e8re")
  expect_equal(r$types, tt[["ORDINAL"]])
})

test_that("abbreviations", {
  r <- tokenize("p.")
  expect_equal(r$tokens, "p.")
  expect_equal(r$types, tt[["ABBREV"]])

  r <- tokenize("\u00e9d.")
  expect_equal(r$types, tt[["ABBREV"]])
})

test_that("emoticons and emoji", {
  r <- tokenize("=)")
  expect_equal(r$tokens, "=)")
  expect_equal(r$types, tt[["EMOTICON"]])

  r <- tokenize(":-)")
  expect_equal(r$types, tt[["EMOTICON"]])

  r <- tokenize(";-)")
  expect_equal(r$types, tt[["EMOTICON"]])

  r <- tokenize(":happy:")
  expect_equal(r$types, tt[["EMOJI"]])

  r <- tokenize("^^")
  expect_equal(r$types, tt[["EMOTICON"]])

  r <- tokenize("\u00f4.\u00f4")
  expect_equal(r$types, tt[["EMOTICON"]])

  r <- tokenize("xd")
  expect_equal(r$types, tt[["EMOTICON"]])
})

test_that("newlines", {
  r <- tokenize("les\nautres")
  expect_equal(r$tokens, c("les", "\n", "autres"))
  expect_equal(r$types, c(tt[["WORD"]], tt[["NEWLINE"]], tt[["WORD"]]))
})

test_that("HTML entities", {
  r <- tokenize("et&amp;quoi")
  expect_equal(r$tokens, c("et", "&amp;", "quoi"))
  expect_equal(r$types, c(tt[["WORD"]], tt[["PUNCT"]], tt[["WORD"]]))
})

test_that("empty input", {
  r <- tokenize("")
  expect_equal(length(r$tokens), 0)
  expect_equal(length(r$types), 0)
})

test_that("byte offsets", {
  r <- tokenize("\u00e9 \u00e0")
  expect_equal(r$offsets[1], 0L)
  expect_equal(r$lengths[1], 2L)
  expect_equal(r$offsets[2], 3L)
  expect_equal(r$lengths[2], 2L)
})

test_that("line numbers", {
  r <- tokenize("a\nb\nc")
  expect_equal(r$line_numbers, c(0L, 1L, 1L, 2L, 2L))
})

test_that("sent_starts", {
  r <- tokenize("mais.maintenant")
  expect_equal(r$sent_starts[3], 1L)
})

test_that("ttypify", {
  expect_equal(ttypify("-je"), tt[["WORD"]])
  expect_equal(ttypify("-on"), tt[["WORD"]])
  expect_equal(ttypify("1"), tt[["NUMBER"]])
  expect_equal(ttypify("."), tt[["PUNCTSTRONG"]])
  expect_equal(ttypify("jelui"), tt[["WORD"]])
  expect_equal(ttypify("cool"), tt[["WORD"]])
  expect_equal(ttypify("-"), tt[["PUNCT"]])
  expect_equal(ttypify("->"), tt[["PUNCT"]])
  expect_equal(ttypify("https://"), tt[["URL"]])
  expect_equal(ttypify("12\u00e8me"), tt[["ORDINAL"]])
  expect_equal(ttypify(":-)"), tt[["EMOTICON"]])
  expect_equal(ttypify(":happy:"), tt[["EMOJI"]])
  expect_equal(ttypify("@becker1982"), tt[["CITEKEY"]])
  expect_equal(ttypify("=)"), tt[["EMOTICON"]])
})

test_that("token_types returns all types", {
  types <- token_types()
  expect_equal(length(types), 15)
  expect_equal(types[["WORD"]], 2L)
  expect_equal(types[["EMOTICON"]], 9L)
  expect_equal(types[["ORDINAL"]], 13L)
})
