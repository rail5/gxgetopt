# Getting Started

## Requirements

The only requirement is a C++20-compliant compiler and the standard library. The library is header-only, so no additional build steps are required.

## Defining options

Options are defined at compile time using the `GXGetOpt::Option<...>` template:

```cpp
GXGetOpt::Option<'h', "help", "Display this help message">
GXGetOpt::Option<'o', "", "Output file", GXGetOpt::RequiredArgument, "file">
GXGetOpt::Option<1000, "set-x", "Set the value of x", GXGetOpt::OptionalArgument, "value">
```

The template parameters are, in order:

1. The short option character (or a unique non-negative integer value for no short option)
2. The long option string (or an empty string for no long option)
3. A natural-language description for this option, which will be used in the help string
4. The argument requirement (one of `GXGetOpt::NoArgument`, `GXGetOpt::OptionalArgument`, or `GXGetOpt::RequiredArgument`) (defaults to `GXGetOpt::NoArgument`)
5. The "argument placeholder," which will be used in the help string to indicate the expected argument (defaults to `arg`)

Each option must have at least one **parseable** form (short or long).

A *parseable* short-option is a single printable, non-whitespace ASCII character. A *parseable* long-option is any non-empty string which does not include the configured long argument separator character (defaults to `=`).

## Defining a parser configuration

A parser configuration is defined at compile time using the `GXGetOpt::ParserCFG<...>` template:

```cpp
GXGetOpt::ParserCFG<> // Default configuration
GXGetOpt::ParserCFG<"-", "--"> // Default configuration (equivalent to the above)
GXGetOpt::ParserCFG<"/", "//">
GXGetOpt::ParserCFG<"-", "--", true, "+", "++">
GXGetOpt::ParserCFG<"-", "/", false, "+", "/-", ':'>
```

The template parameters are, in order:

1. The short option prefix (defaults to `-`, s.t. `-h` is a short option)
2. The long option prefix (defaults to `--`, s.t. `--help` is a long option)
3. Whether negated prefixes are enabled (defaults to `false`)
4. The negated short option prefix (defaults to `+`, s.t. `+h` is a negated short option; ignored if negated prefixes are disabled)
5. The negated long option prefix (defaults to `++`, s.t. `++help` is a negated long option; ignored if negated prefixes are disabled)
6. The long option argument separator (defaults to `=`, s.t. `--output=file` is a long option with an attached argument)

A prefix may be empty, in which case options of that type are specified *without* a prefix. For example, if the long option prefix is empty, then `help` is parsed as a long option. Each prefix must be unique.

## Defining a parser

A parser is defined at compile time using the `GXGetOpt::OptionParser<config, ...OptionsAndHelpText>` template. Its template arguments can contain option definitions and optional `GXGetOpt::HelpText<...>` entries:

```cpp
GXGetOpt::OptionParser<
	GXGetOpt::ParserCFG<>,
	GXGetOpt::Option<'h', "help", "Display this help message">,
	GXGetOpt::Option<'o', "", "Output file", GXGetOpt::RequiredArgument, "file">,
	GXGetOpt::Option<1000, "set-x", "Set the value of x", GXGetOpt::OptionalArgument, "value">
> parser;
```

### Add custom help text

Use `GXGetOpt::HelpText<"...">` entries to add compile-time headings, usage notes, or examples to the generated help string. They are display-only: they do not define options or affect parsing. Place them before, between, or after option definitions to control where the text appears in `Parser::getHelpString()`:

```cpp
#include "gxgetopt.h"
#include <iostream>

using HelpParser = GXGetOpt::OptionParser<
	GXGetOpt::ParserCFG<>,
	GXGetOpt::HelpText<"Usage: tool [options]">,
	GXGetOpt::HelpText<"\nOptions:">,
	GXGetOpt::Option<'o', "output", "Write output", GXGetOpt::RequiredArgument, "file">,
	GXGetOpt::HelpText<"\nExample: tool --output result.txt">
>;

int main() {
	std::cout << HelpParser::getHelpString();
}
```

`HelpText` and option descriptions appear in declaration order. The generated help text is formatted to wrap at column 78; use `\n` in a `HelpText` string to force a line break.

## Parsing

First, set the input source using one of the `setInputSource(...)` overloads:

```cpp
parser.setInputSource(argc, argv); // From main()
// You can also set it from a std::span<const char*> or a std::span<const std::string_view>
```

Then, call `next()` repeatedly to parse the next option:

```cpp
while (auto opt = parser.next()) {
	switch (opt.getShortOption()) {
		case 'h':
			std::cout << "Options:\n" << parser.getHelpString();
			break;
		case 'o':
			std::cout << "Output file: " << opt.getArgument().value() << '\n';
			break;
		case 1000:
			std::cout << "Set x to: " << opt.getArgument().value_or("default value") << '\n';
			break;
		case 'y':
			std::cout << "Flag y " << (opt.isNegated() ? "disabled" : "enabled") << '\n';
			break;
		case GXGetOpt::Sentinel::UnrecognizedOption:
			std::cout << "Unrecognized option: " << opt.getParsedOptionString() << '\n';
			break;
		case GXGetOpt::Sentinel::MissingRequiredArgument:
			std::cout << "Missing required argument for option: " << opt.getParsedOptionString() << '\n';
			break;
		case GXGetOpt::Sentinel::NonOptionArgument:
			std::cout << "Received non-option argument: " << opt.getArgument().value() << '\n';
			break;
	}
}
```

`next()` returns a `GXGetOpt::ParsedOption` object. This `ParsedOption` type contextually converts to `bool` and evaluates to `false` when the end of the input stream is reached.
