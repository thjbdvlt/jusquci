library(testthat)
library(jsonlite)

# Load shared test cases from JSON
cases_path <- file.path("..", "..", "..", "tests", "cases.json")
cases <- fromJSON(cases_path, simplifyVector = FALSE)

tt <- token_types()

for (case in cases) {
  input <- case$input
  expected_tokens <- unlist(case$tokens)
  expected_types <- if (!is.null(case$types)) unlist(case$types) else integer(0)

  test_that(paste("case:", input), {
    r <- tokenize(input)
    expect_equal(r$tokens, expected_tokens)
    if (length(expected_types) > 0) {
      expect_equal(r$types, expected_types)
    }
  })
}
