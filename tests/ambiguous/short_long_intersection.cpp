#include "../../gxgetopt.h"

// Type: short-vs-long language intersection.
// Witness shape: with short prefix "ab" and long prefix "abc", token "abcd" has two parses:
// 1) short option 'c' with required argument 'd'
// 2) long option "d"
using AmbiguousShortLongIntersection = GXGetOpt::OptionParser<
	GXGetOpt::ParserCFG<"ab", "abc">,
	GXGetOpt::Option<'c', "", "short option taking an argument", GXGetOpt::ArgumentRequirement::RequiredArgument, "arg">,
	GXGetOpt::Option<'d', "d", "long option d">
>;

AmbiguousShortLongIntersection parser;
