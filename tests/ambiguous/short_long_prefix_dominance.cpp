#include "../../gxgetopt.h"

// Type: shortest-prefix acceptance while longest-prefix rejection (short vs long).
// With prefixes "ab" (short) and "abc" (long), token "abcd" is accepted as short cluster c,d
// but rejected as a long option. Longest-prefix commit is therefore unsafe.
using AmbiguousShortLongPrefixDominance = GXGetOpt::OptionParser<
	GXGetOpt::ParserCFG<"ab", "abc">,
	GXGetOpt::Option<'c', "", "short c">,
	GXGetOpt::Option<'d', "", "short d">
>;

AmbiguousShortLongPrefixDominance parser;
