# GXGetOpt

GXGetOpt is a C++20, header-only, platform-agnostic, compile-time-configured command-line option parser.

GXGetOpt (**G**eneralized, e**X**tended getopt) is properly viewed as a *parser generator* for a strict superset of grammars parseable by `getopt_long`. See [Design](Design.md) for an explanation of this.

## Highlights

 - Header-only, no external dependencies
 - Compile-time configuration of option grammar and parser behavior
 - Default option grammar equivalent to `getopt_long` -- a familiar CLI syntax for users
 - Automatic generation of a pre-formatted help string at compile-time, based on the provided option definitions and prefixes
 - Configurable option prefixes (short and long)
 - Negated option prefixes (e.g., `+` or `no-`) as configurable optional extensions to the grammar
 - Support for optional and required arguments
 - Support for short options, long options, short option clustering, and long option abbreviations
 - Support for various input sources (`argc`/`argv`, `std::span<std::string_view>`, etc)
 - Compile-time validation of parser configuration, including grammar ambiguity detection

## One-minute example

```cpp
#include "gxgetopt.h"
#include <iostream>
int main(int argc, char* argv[]) {
	using Parser = GXGetOpt::OptionParser<
		GXGetOpt::ParserCFG<>,
		GXGetOpt::Option<'h', "help", "Display this help message">,
		GXGetOpt::Option<'o', "output", "Output file", GXGetOpt::RequiredArgument, "file">
	>;
	Parser parser;
	parser.setInputSource(argc, argv);
	while (auto opt = parser.next()) {
		switch (opt.getShortOption()) {
			case 'h':
				std::cout << "Options:\n" << parser.getHelpString();
				break;
			case 'o':
				std::cout << "Output file: " << opt.getArgument().value() << '\n';
				break;
			case GXGetOpt::Sentinel::UnrecognizedOption:
			default:
				std::cout << "Unrecognized option: " << opt.getParsedOptionString() << '\n';
				break;
			case GXGetOpt::Sentinel::MissingRequiredArgument:
				std::cout << "Missing required argument for option: " << opt.getParsedOptionString() << '\n';
				break;
			case GXGetOpt::Sentinel::NonOptionArgument:
				std::cout << "Non-option argument: " << opt.getArgument().value() << '\n';
				break;
		}
	}
}
```
