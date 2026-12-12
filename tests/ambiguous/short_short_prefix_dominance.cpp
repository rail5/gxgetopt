#include "../../gxgetopt.h"

// Type: shortest-prefix acceptance while longest-prefix rejection (short vs short).
// Prefixes: "+" (short) and "+-" (negated short). Token "+-x" has:
// 1) short-prefix parse: option '-' with required argument "x" (accepted)
// 2) negated-short-prefix parse: option 'x' (not defined, rejected)
using AmbiguousShortShortPrefixDominance = GXGetOpt::OptionParser<
	GXGetOpt::ParserCFG<"+", "/", true, "+-", "//">,
	GXGetOpt::Option<'-', "", "dash takes required arg", GXGetOpt::ArgumentRequirement::RequiredArgument, "arg">
>;

AmbiguousShortShortPrefixDominance parser;
