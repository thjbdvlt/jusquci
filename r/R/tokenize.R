#' Tokenize a French text
#'
#' Splits a string into tokens using the jusquci tokenizer. Returns a list
#' with token texts, types, spacing information, sentence boundaries,
#' byte offsets, byte lengths, and line numbers.
#'
#' @param text A single character string to tokenize.
#' @return A named list with elements:
#'   - `tokens`: character vector of token strings
#'   - `types`: integer vector of token type IDs (see [token_types()])
#'   - `spaces`: logical vector, `TRUE` if the token is followed by a space
#'   - `sent_starts`: integer vector, `1` if the token starts a sentence, `-1` otherwise
#'   - `offsets`: integer vector of byte offsets in the original string
#'   - `lengths`: integer vector of byte lengths
#'   - `line_numbers`: integer vector of line numbers (0-indexed)
#' @examples
#' tokenize("jusqu'ici=>")
#' tokenize("lecteur-rice-x-s peut-être--là")
#' @export
tokenize <- function(text) {
  stopifnot(is.character(text), length(text) == 1)
  .Call("r_tokenize", text, PACKAGE = "jusquci")
}

#' Get the token type of a single token string
#'
#' @param text A single character string (one token).
#' @return An integer token type ID (see [token_types()]).
#' @examples
#' ttypify("-je")
#' ttypify("12ème")
#' ttypify(":-)")
#' @export
ttypify <- function(text) {
  stopifnot(is.character(text), length(text) == 1)
  .Call("r_ttypify", text, PACKAGE = "jusquci")
}

#' Token type IDs and names
#'
#' @return A named integer vector mapping token type names to IDs.
#' @examples
#' token_types()
#' @export
token_types <- function() {
  c(
    SPACE = 1L, WORD = 2L, COMPOUND = 3L, PUNCTSTRONG = 4L,
    PUNCT = 5L, NUMBER = 6L, URL = 7L, CITEKEY = 8L,
    EMOTICON = 9L, EMOJI = 10L, ABBREV = 11L, CTRL = 12L,
    ORDINAL = 13L, NEWLINE = 14L, SPACESIGN = 15L
  )
}
