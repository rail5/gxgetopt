# GXGetOpt

GXGetOpt is a C++20, header-only, platform-agnostic, zero-allocation, compile-time-configured command-line option parser.

GXGetOpt (**G**eneralized, e**X**tended getopt) is properly viewed as a *parser generator* for a strict superset of grammars parseable by `getopt_long`. See [Design](docs/Design.md) for an explanation of this.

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

## Usage

### Case 1: Basic (`getopt_long`-like) usage

```cpp
#include "gxgetopt.h"
#include <iostream>
#include <filesystem>

int main(int argc, char* argv[]) {
	GXGetOpt::OptionParser<
		GXGetOpt::ParserCFG<>,
		GXGetOpt::Option<'h', "help", "Display this help message">,
		GXGetOpt::Option<'x', "set-x", "Set the value of x", GXGetOpt::OptionalArgument, "arg">,
		GXGetOpt::Option<'o', "output", "Output file", GXGetOpt::RequiredArgument, "file">
	> parser;

	parser.setInputSource(argc, argv);
	std::string_view x = "default value";
	std::filesystem::path outputFile;

	while (auto opt = parser.next()) {
		switch (opt.getShortOption()) {
			case 'h':
				std::cout << "Options:\n";
				std::cout << parser.getHelpString();
				break;
			case 'x':
				x = opt.getArgument().value_or("default value");
				break;
			case 'o':
				outputFile = opt.getArgument().value();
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

### Case 2: Custom prefixes

```cpp
// ...
GXGetOpt::OptionParser<
	GXGetOpt::ParserCFG<"/", "//">,
	GXGetOpt::Option<'h', "help", "Display this help message">,
	GXGetOpt::Option<'x', "set-x", "Set the value of x", GXGetOpt::OptionalArgument, "arg">
> parser;
```

Under this configuration, the parser will recognize `/h` and `//help` as the help option, and `/x` and `//set-x` as the set-x option.

### Case 3: Negated prefixes

```cpp
// ...
GXGetOpt::OptionParser<
	GXGetOpt::ParserCFG<"-", "--", true, "+", "++">,
	GXGetOpt::Option<'h', "help", "Display this help message">,
	GXGetOpt::Option<'x', "set-x", "Set the value of x", GXGetOpt::OptionalArgument, "arg">
> parser;
```

Under this configuration, the parser will recognize `-h`, `--help`, `+h`, and `++help` as the help option. If the prefix is either `+` or `++`, the option is considered negated, and this can be checked with `opt.isNegated()`.

This may be useful, e.g., for flag-based options where the user can explicitly enable or disable a feature, as in Bash's `set -o` and `set +o` commands.

### Case 4: GCC-style nested option parsers

```cpp
// Outer parser: recognizes -W...
GXGetOpt::OptionParser<
    GXGetOpt::ParserCFG<>,
    GXGetOpt::Option<'W', "warning", "Set a warning option", GXGetOpt::RequiredArgument, "warning_option">,
    GXGetOpt::Option<'h', "help", "Display this help message">
> main_parser;

// Inner parser: recognizes argument to -W
// e.g., -Wunused-variable, -Wno-unused-variable, -Werror=unused-variable
GXGetOpt::OptionParser<
    GXGetOpt::ParserCFG<"-", "", true, "+", "no-">,
    GXGetOpt::Option<1001, "unused-variable", "Enable/disable unused variable warnings">,
    GXGetOpt::Option<1002, "error", "Enable/disable treating warnings as errors", GXGetOpt::OptionalArgument, "warning_option">,
    GXGetOpt::Option<1003, "help", "Display this help message">
> warning_parser;

auto handle_warning_option = [&warning_parser](std::string_view arg) {
    warning_parser.setInputSource({&arg, 1});
    auto opt = warning_parser.next();
    switch (opt.getShortOption()) {
        case 1001:
            std::cout << (opt.isNegated() ? "Disabling" : "Enabling") << " unused variable warnings\n";
            break;
        case 1002: {
            std::string_view warning_option = opt.getArgument().value_or("all");
            std::cout << (opt.isNegated() ? "Disabling" : "Enabling") << " warnings as errors for: " << warning_option << '\n';
            break;
        }
        case 1003:
            std::cout << "Each option can be prefixed with 'no-' to disable it.\n"
              << "Warning options:\n"
              << warning_parser.getHelpString();
            break;
        default:
        case GXGetOpt::Sentinel::UnrecognizedOption:
            std::cout << "Unknown warning option: " << opt.getParsedOptionString() << '\n';
            break;
    }
};

main_parser.setInputSource(argc, argv);

while (auto opt = main_parser.next()) {
    switch (opt.getShortOption()) {
        case 'W':
            handle_warning_option(opt.getArgument().value());
            break;
        case 'h':
            std::cout << "Options:\n"
              << main_parser.getHelpString();
            break;
    }
}
```

The above configures 2 parsers. The main parser recognizes `-W`, and dispatches its *argument* to the secondary parser.

Under this configuration, the program will recognize `-Wunused-variable` and `-Wno-unused-variable` (to enable or disable, respectively). The program will also recognize `-Werror`, `-Werror=unused-variable`, `-Wno-error=unused-variable`, etc.

Each parser in the above example also automatically generates its own help string at compile-time. The outer parser's help string will be printed on `-h`, and the inner parser's help string will be printed on `-Whelp`.

```
$ program -h
Options:
  -W, --warning <warning_option> Set a warning option
  -h, --help                     Display this help message

$ program -Whelp
Each option can be prefixed with 'no-' to disable it.
Warning options:
  unused-variable        Enable/disable unused variable warnings
  error[=warning_option] Enable/disable treating warnings as errors
  help                   Display this help message
```

### Case 5: DOS-style option parser

```cpp
using OptionParser = GXGetOpt::OptionParser<
    GXGetOpt::ParserCFG<"-", "/", false, "+", "++", ':'>,
	GXGetOpt::Option<1000, "h", "Display this help message">,
	GXGetOpt::Option<1001, "x", "Set the value of x", GXGetOpt::OptionalArgument, "arg">
>;

OptionParser parser;

parser.setInputSource(argc, argv);

std::string_view x = "default";

while (auto opt = parser.next()) {
    switch (opt.getShortOption()) {
        case 1001:
            x = opt.getArgument().value_or("default value");
            break;
        case 1000:
            std::cout << "Options:\n"
              << parser.getHelpString();
            break;
    }
}
```

The above configuration will recognize `/h`, `/x`, and `/x:argument`. Since options are long-only, they cannot be clustered. The short-prefix and the two negated prefixes are ignored, since all options are long-only and negations are disabled. The long-option-argument-separator character is configued to `:` instead of `=`, matching DOS conventions.

The generated help menu (printed from `/h`) also prints the configured syntax:

```
$ program /h
Options:
  /h       Display this help message
  /x[:arg] Set the value of x
```

## Help text formatting

GXGetOpt automatically generates a help string at compile-time based on the provided option definitions and parser configuration. The generated help string is pre-formatted to wrap at column 78, aligns the option identifiers and descriptions in a readable way, and has a terminating newline. It is suitable for direct printing to `stdout` or `stderr`.

Each option is printed in the order it was defined in the parser configuration. The options are printed as:

 - Short-option prefix + short option character (if defined)
 - Long-option prefix + long option string (if defined)
 - Argument placeholder (if the option takes an argument). The format of the placeholder also indicates whether the argument is required or optional, and how to specify the argument.
 - Description text, wrapped at column 78 and aligned with other descriptions.

You can also insert "HelpText" sections before/after/between options in the parser definition, which will also be formatted to wrap at column 78 and will be printed in the same position in the help string as they were defined in the parser configuration.

For example:

```cpp
GXGetOpt::OptionParser<
	GXGetOpt::ParserCFG<>,

	GXGetOpt::HelpText<"Options:">,

	GXGetOpt::Option<'h', "help", "Display this help message\nHere is a forced second line for the description">,

	GXGetOpt::HelpText<"\nOptions with arguments:">,

	GXGetOpt::Option<'x', "set-x", "Set the value of x", GXGetOpt::OptionalArgument, "arg">,
	GXGetOpt::Option<'o', "output", "Output file", GXGetOpt::RequiredArgument, "file">,

	GXGetOpt::HelpText<"\nShort-only options:">,

	GXGetOpt::Option<'v', "", "Verbose mode">,
	GXGetOpt::Option<'a', "", "Set the value of a", GXGetOpt::RequiredArgument, "arg">,
	GXGetOpt::Option<'b', "", "Optionally set the value of b", GXGetOpt::OptionalArgument, "arg">,

	GXGetOpt::HelpText<"\nLong-only options:">,

	GXGetOpt::Option<1000, "long-only", "A long-only option">,
	GXGetOpt::Option<1001, "long-with-arg", "A long option with a required argument", GXGetOpt::RequiredArgument, "arg">,
	GXGetOpt::Option<1002, "long-with-optional-arg", "A long option with an optional argument", GXGetOpt::OptionalArgument, "arg">,

	GXGetOpt::HelpText<"\nThis is a very long bit of text that will be wrapped at column 78 and formatted across multiple lines.">
>
```

Produces the following help string:

```
Options:
  -h, --help                     Display this help message
                                 Here is a forced second line for the
                                 description

Options with arguments:
  -x, --set-x[=arg]              Set the value of x
  -o, --output <file>            Output file

Short-only options:
  -v                             Verbose mode
  -a <arg>                       Set the value of a
  -b[arg]                        Optionally set the value of b

Long-only options:
  --long-only                    A long-only option
  --long-with-arg <arg>          A long option with a required argument
  --long-with-optional-arg[=arg] A long option with an optional argument

This is a very long bit of text that will be wrapped at column 78 and
formatted across multiple lines.
```

## License

GXGetOpt is free software licensed under the [GPL-2.0-or-later](https://spdx.org/licenses/GPL-2.0-or-later.html) license.
