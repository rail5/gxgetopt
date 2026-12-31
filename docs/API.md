# API Reference

## Namespaces

 - `GXGetOpt` (primary namespace)
 - `GXGetOpt::Helpers` (internal helpers, not intended for direct use, not intended as a stable API)

## Core enums and constants

### ArgumentRequirement

```cpp
enum class ArgumentRequirement : std::uint8_t {
	NoArgument,
	RequiredArgument,
	OptionalArgument,
};

// Convenience constants
static constexpr ArgumentRequirement NoArgument       = ArgumentRequirement::NoArgument;
static constexpr ArgumentRequirement RequiredArgument = ArgumentRequirement::RequiredArgument;
static constexpr ArgumentRequirement OptionalArgument = ArgumentRequirement::OptionalArgument;
```

Specifies whether an option accepts an argument, and if so, whether the argument is required or optional.

Three convenience constants are provided, s.t. you can write `GXGetOpt::NoArgument` instead of `GXGetOpt::ArgumentRequirement::NoArgument`, etc.

### Sentinel

```cpp
// Values omitted for the documentation
enum Sentinel : std::int8_t {
	NonOptionArgument,
	EndOfInput,
	MissingRequiredArgument,
	UnrecognizedOption,
	DisallowedNegation,
};
```

These are values that might be assigned to `ParsedOption::shortOption` to indicate special cases. Ordinarily, `shortOption` will report the identity of the option that was parsed; in other cases, it will report one of these sentinel values. See `ParsedOption` for details.

The particular numeric values of these sentinels are not guaranteed to be stable across versions, so you should not rely on them. Instead, use the named constants. The only thing which is guaranteed is that they are *negative* values, and that they are distinct from each other.

Each of the sentinel names are relatively self-explanatory; one meaningful difference exists for `Sentinel::EndOfInput`: `EndOfInput` is the only sentinel which is not returned in response to an input token. Instead, it's returned *after* all input tokens have been consumed.

 - `Sentinel::NonOptionArgument` - indicates that the parsed option is a non-option argument (a positional argument)
 - `Sentinel::EndOfInput` - indicates that the end of the input stream has been reached
 - `Sentinel::MissingRequiredArgument` - indicates that an option was received which requires an argument, but no argument was provided
 - `Sentinel::UnrecognizedOption` - indicates that an unrecognized option was received
 - `Sentinel::DisallowedNegation` - indicates that an option was received with a negated prefix, but the option was defined as not allowing negation

## `ParsedOption`

The `ParsedOption` type is the return type of `OptionParser::next()`. As opposed to the `Option<...>` type, which is a compile-time description of an option, `ParsedOption` is a *runtime* representation of a parsed option.

### Accessors

#### `ShortOpt getShortOption() const`

Returns the short option identity of the parsed option (that is, the short-opt character or integer value you provided in the option definition), or one of the `Sentinel` values.

#### `std::string_view getParsedOptionString() const`

Returns the actual option string that was parsed. This string_view contains *only* the characters of the option itself, and does not include any prefix, argument, or other clustered short options.

E.g., if the input token was `--output=file`, then `getParsedOptionString()` will return `output`. Or, if the input token was a short-option cluster like `-abc`, then `getParsedOptionString()` will return `a` for the first option, `b` for the second option, and `c` for the third option.

This is a view into the original input token.

#### `std::string_view getParsedPrefixString() const`

Returns the actual prefix that was parsed. This string_view contains *only* the characters of the prefix.

E.g., if the input token was `--output=file`, then `getParsedPrefixString()` will return `--`.

This is a view into the original input token.

#### `const std::optional<std::string_view>& getArgument() const`

Returns the argument to this option, if any. If the option does not accept an argument, or if the option accepts an optional argument but none was provided, then this will be `std::nullopt`. Otherwise, it will contain a string_view of the argument. If the option indicated by `getShortOption()` *requires* an argument, this is guaranteed to be non-nullopt. If an option was received which required an argument and no argument was provided, then `getShortOption()` will return `Sentinel::MissingRequiredArgument` and `getArgument()` will be nullopt.

#### `bool hasArgument() const`

Returns `true` if this option has an argument, and `false` otherwise. This is equivalent to `getArgument().has_value()`.

#### `bool isNegated() const`

Returns `true` if this option was received with a negated prefix, and `false` otherwise. If the parser is configured to not support negated prefixes, this will always return `false`.

#### `bool isShortOption() const`

Returns `true` if this option was received with a short-option prefix, and `false` otherwise. This can be used to distinguish `-h` from `--help`, etc.

#### `bool isLongOption() const`

Returns `true` if this option was received with a long-option prefix, and `false` otherwise. This can be used to distinguish `-h` from `--help`, etc.

#### `bool isNonOptionArgument() const`

Returns `true` if this ParsedOption object represents a non-option argument (a positional argument). This is simply a check for `getShortOption() == Sentinel::NonOptionArgument`.

If `isNonOptionArgument()` returns `true`, then `getArgument()` will contain the string_view of the non-option argument.

#### `bool isEndOfInput() const`

Returns `true` if this ParsedOption object represents the end of the input stream. This is simply a check for `getShortOption() == Sentinel::EndOfInput`.

#### `bool isMissingRequiredArgument() const`

Returns `true` if this option requires an argument but none was provided. This is simply a check for `getShortOption() == Sentinel::MissingRequiredArgument`.

If `isMissingRequiredArgument()` returns `true`, then `getParsedOptionString()` will contain the string_view of the option which was missing its required argument.

#### `bool isUnrecognizedOption() const`

Returns `true` if this ParsedOption object represents an unrecognized option. This is simply a check for `getShortOption() == Sentinel::UnrecognizedOption`.

If `isUnrecognizedOption()` returns `true`, then `getParsedOptionString()` will contain the string_view of the unrecognized option.

#### `bool isDisallowedNegation() const`

Returns `true` if this option was received with a negated prefix, but the option was defined as not allowing negation. This is simply a check for `getShortOption() == Sentinel::DisallowedNegation`.

#### `operator bool() const`

Contextually converts a ParsedOption to `bool`. Returns `false` if this ParsedOption represents the end of the input stream, and `true` otherwise. This allows you to write code like:

```cpp
while (auto opt = parser.next()) { /* ... */ }
GXGetOpt::ParsedOption opt = parser.next();
if (opt) { /* ... */ }
```

## `Option<...>`

The `Option<...>` type is a compile-time description of an option. It is used as a template parameter to `OptionParser<...>` to define the options which the parser will recognize.

### Template parameters

#### `short_opt`

The short-option identifier for this option.

The `ShortOpt` type is a signed 32-bit integer.

This value can be any non-negative integer. In most cases, it should be a single printable non-whitespace ASCII character (decimal values 33-126). However, it can also be a larger integer value, which allows you to define options which do not have a short-option form. Negative values are reserved for the `Sentinel` values.

#### `long_opt`

A string literal which is the long-option identifier for this option.

If empty, this option does not have a long-option form. If not empty, it must be unique among all options defined for the parser, and cannot contain the defined "long-option argument separator" character (which defaults to `=` if not specified).

#### `description`

A string literal which provides a natural-language description of this option, used to generate the help string. This description is not used by the parser itself, and can be empty if you do not intend to use `getHelpString()`.

#### `arg_requirement`

One of `GXGetOpt::NoArgument`, `GXGetOpt::RequiredArgument`, or `GXGetOpt::OptionalArgument`. This specifies whether this option accepts an argument, and if so, whether the argument is required or optional. If not specified, it defaults to `GXGetOpt::NoArgument`.

#### `placeholder_text`

A string literal which provides a placeholder name for the argument to this option, used to generate the help string. This is only relevant if `arg_requirement` is not `GXGetOpt::NoArgument`. If not specified, it defaults to `"arg"`.

An example of how this is used:

 - An option has long identifier `--output`
 - This option *requires* an argument
 - The placeholder text is `"file"`

Then the help string will include: `--output <file>`

 - An option has the same long identifier `--output`
 - But it accepts an *optional* argument
 - The placeholder text is `"file"`

Then the help string will include: `--output[=file]`

#### `can_be_negated`

Indicates whether this option can be negated. Defaults to `GXGetOpt::Negatable` if unspecified. Only meaningful if the parser configuration enables negated prefixes. If set to `GXGetOpt::NotNegatable`, then this option will be rejected with `Sentinel::DisallowedNegation` if it is received with a negated prefix.

### Validation constraints

If any validation checks fail, the program will fail to compile.

The following constraints are enforced:

 - The `short_opt` must not be negative.
 - At least one of `short_opt` or `long_opt` must be **parseable**. A parseable short-option is a single printable, non-whitespace ASCII character. A parseable long-option is a non-empty string.
 - Each `short_opt` value defined within a parser must be unique among all options defined for the parser.
 - Each non-empty `long_opt` value defined within a parser must be unique among all options defined for the parser.
 - No `long_opt` value may contain the configured long-option argument separator character (defaults to `=` if not specified).

## `ParserCFG<...>`

The `ParserCFG<...>` type is a compile-time description of the parser configuration. It is used as a template parameter to `OptionParser<...>` to define the prefixes and other configuration options for the parser.

### Template parameters

#### `ShortPrefix`

A string literal: the prefix which indicates a short option. Defaults to `"-"`.

#### `LongPrefix`

A string literal: the prefix which indicates a long option. Defaults to `"--"`.

#### `NegatedOptionsEnabled`

A boolean: whether negated prefixes are enabled. Defaults to `false`.

#### `NegatedShortPrefix`

A string literal: the prefix which indicates a negated short option. Defaults to `"+"`. Ignored if `NegatedOptionsEnabled` is `false`.

#### `NegatedLongPrefix`

A string literal: the prefix which indicates a negated long option. Defaults to `"++"`. Ignored if `NegatedOptionsEnabled` is `false`.

#### `LongOptionArgumentSeparator`

A `char`: the character which separates a long option from its attached argument. Defaults to `'='`. Must be a printable, non-whitespace ASCII character (decimal values 33-126).

### Validation constraints

If any validation checks fail, the program will fail to compile.

The following constraints are enforced on parser configuration:

 - Each prefix must be unique. That is, `ShortPrefix`, `LongPrefix`, `NegatedShortPrefix`, and `NegatedLongPrefix` must all be distinct strings.
 - If `NegatedOptionsEnabled` is `false`, then `NegatedShortPrefix` and `NegatedLongPrefix` are ignored, and may be empty or equal to other prefixes.
 - The long-option argument separator character must be a printable, non-whitespace ASCII character (decimal values 33-126).

## `HelpText`

`GXGetOpt::HelpText<text>` is a compile-time help-output element. Its `text` template argument is a string literal. It adds text to `getHelpString()` but does not define an option and does not affect parsing.

Use it among the `Option<...>` template arguments of an `OptionParser`. HelpText entries and option entries are rendered in the order they appear:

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

HelpText is formatted to wrap at column 78. A newline (`\n`) forces a line break; other whitespace separates words and is normalized. A word longer than the available line width may be hyphenated across lines. Use HelpText for headings, usage notes, and examples, and use an option's description parameter for text belonging to that option.

## `OptionParser<config, ...OptionsAndHelpText>`

The `OptionParser<config, ...OptionsAndHelpText>` type is the main parser type. Its template parameter pack can contain `Option<...>` and `HelpText<...>` elements. The defined *type* (including template parameters) is a compile-time description of the parser: `Option<...>` elements determine the options it recognizes, while `HelpText<...>` elements contribute only to generated help output. The *instance* of this type is the runtime parser object, which holds the parser state and performs the parsing.

### Input source setters

Calling any overload of `setInputSource()` will reset the parser state, and prepare it to parse from the given input source.

#### `void setInputSource(int argc, const char* const* argv, bool skip_argv0 = true)`

Sets the input source to parse from the given `argc` and `argv` parameters, as passed to `main()`. If `skip_argv0` is `true`, then the first token in the input source (conventionally the program name) will be skipped. If `skip_argv0` is `false`, then the first token will be treated as a normal argument.

#### `void setInputSource(std::span<const char* const> args)`

Sets the input source to parse from the given span of C-style string pointers. The first token will be treated as a normal argument.

#### `void setInputSource(std::span<const std::string_view> args)`

Sets the input source to parse from the given span of `std::string_view` objects. The first token will be treated as a normal argument.

### `ParsedOption next<parseNegations>()`

Parses the next element of the input source, and returns a `ParsedOption` object representing the parsed option or argument. If the end of the input source has been reached, this will return a `ParsedOption` object which represents the end of input.

The template parameter `parseNegations` is a boolean value, and defaults to `true` if not specified. If `parseNegations` is set to `false`, then the parser will ignore negated prefixes: that is, negated prefixes will be unrecognized, and any options specified in their negated form will be treated as unrecognized options. This can be used to temporarily disable negation parsing.

This method is stateful: each call to `next()` will consume the next token from the input source, and advance the parser state. To reset the parser state (i.e., to rewind to the beginning), call `setInputSource()` again.

### `template <class T> T getRemainingArgs() const`

Gets all remaining (unparsed) arguments from the input source, and returns them as a container of type `T`.

The type `T` must match exactly the actually-provided input source. It can only be one of:

 - `std::pair<int, const char* const*>` (matches an argc/argv input source)
 - `std::span<const char* const>` (a span of C-style string pointers)
 - `std::span<const std::string_view>` (a span of string_view objects)

If a type `T` is requested which does not match the actually-provided input source, `getRemainingArgs()` will throw a `std::logic_error` at runtime.

### `static constexpr std::string_view getHelpString()`

Returns the compile-time-generated help string for this parser. It combines option labels and descriptions with any `HelpText<...>` entries in template-parameter order, and includes the configured prefixes and argument placeholders. The result is formatted to a maximum width of 78 columns. Each emitted line ends with a newline character; if no output is generated, the returned view is empty. It is suitable for direct printing to `stdout` or `stderr`.
