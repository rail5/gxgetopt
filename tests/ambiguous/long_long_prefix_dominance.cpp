#include "../../gxgetopt.h"

// Type: shortest-prefix acceptance while longest-prefix rejection (long vs long).
// Prefixes: "ab" (long) and "abcd" (negated long). Token "abcdfoo" has:
// 1) long-prefix parse with "ab": option "cdfoo" (accepted)
// 2) negated-long-prefix parse with "abcd": option "foo" (undefined, rejected)
using AmbiguousLongLongPrefixDominance = GXGetOpt::OptionParser<
	GXGetOpt::ParserCFG<"/", "ab", true, "+", "abcd">,
	GXGetOpt::Option<1001, "cdfoo", "long-only cdfoo">
>;

AmbiguousLongLongPrefixDominance parser;
