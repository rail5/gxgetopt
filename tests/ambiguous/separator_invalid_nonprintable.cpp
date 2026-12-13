#include "../../gxgetopt.h"

// Must fail: long argument separator must be printable non-whitespace ASCII.
using InvalidSeparatorWhitespace = GXGetOpt::OptionParser<
	GXGetOpt::ParserCFG<"-", "--", false, "+", "++", ' '>,
	GXGetOpt::Option<'a', "alpha", "Alpha">
>;

InvalidSeparatorWhitespace parser;
