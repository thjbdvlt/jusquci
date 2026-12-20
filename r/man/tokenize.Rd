\name{tokenize}
\alias{tokenize}
\alias{ttypify}
\alias{token_types}
\title{French Tokenizer}
\description{
Tokenize French text with support for inclusive language, emoticons,
URLs, citekeys, abbreviations, and more.
}
\usage{
tokenize(text)
ttypify(text)
token_types()
}
\arguments{
\item{text}{A single character string.}
}
\value{
\code{tokenize} returns a named list with elements:
\itemize{
\item \code{tokens}: character vector of token strings
\item \code{types}: integer vector of token type IDs
\item \code{spaces}: logical vector, TRUE if followed by a space
\item \code{sent_starts}: integer vector, 1 if sentence start, -1 otherwise
\item \code{offsets}: integer vector of byte offsets
\item \code{lengths}: integer vector of byte lengths
\item \code{line_numbers}: integer vector of line numbers (0-indexed)
}
\code{ttypify} returns an integer token type ID.
\code{token_types} returns a named integer vector of all type IDs.
}
\examples{
tokenize("jusqu'ici=>")
tokenize("lecteur-rice-x-s")
ttypify("-je")
ttypify("12\u00e8me")
token_types()
}
\keyword{tokenize}
