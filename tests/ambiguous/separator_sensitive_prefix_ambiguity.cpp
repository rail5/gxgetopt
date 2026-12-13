#include "../../gxgetopt.h"

// Must fail: with long separator ':', this pair of long prefixes is ambiguous.
// Prefixes "ab" and "ab:" overlap. The delta ':' trims to empty when interpreted
// in long-option space (separator-aware), producing an ambiguity witness.
using SeparatorSensitivePrefixAmbiguity = GXGetOpt::OptionParser<
	GXGetOpt::ParserCFG<"+", "ab", true, "++", "ab:", ':'>,
	GXGetOpt::Option<1001, "foo", "Foo">
>;

SeparatorSensitivePrefixAmbiguity parser;
