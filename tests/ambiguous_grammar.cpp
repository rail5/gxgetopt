#include "../gxgetopt.h"

// This source must fail to compile.  Prefixes and options below create
// two accepting parses for "abcd": short c consumes d as an argument,
// while long d may be parsed after the abc prefix.
using Ambiguous = GXGetOpt::OptionParser<
	GXGetOpt::ParserCFG<"ab", "abc">{},
	GXGetOpt::Option<'c', "", "Short option taking an argument", "arg", GXGetOpt::ArgumentRequirement::RequiredArgument>{},
	GXGetOpt::Option<'d', "d", "Long option">{}
>;

Ambiguous parser;
