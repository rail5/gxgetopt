#include "../../gxgetopt.h"

// Must fail: long option names cannot contain the configured long-argument separator.
using LongOptionContainsSeparator = GXGetOpt::OptionParser<
	GXGetOpt::ParserCFG<"-", "--", false, "+", "++", ':'>,
	GXGetOpt::Option<'a', "al:pha", "Alpha">
>;

LongOptionContainsSeparator parser;
