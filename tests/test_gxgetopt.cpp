#include "../gxgetopt.h"

#include <array>
#include <getopt.h>
#include <unistd.h>

#include <cstdlib>
#include <iostream>
#include <optional>
#include <span>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace {

int failures = 0;
int passed = 0;

void check(bool condition, std::string_view testName, std::string_view detail) {
	if (condition) {
		++passed;
		return;
	}
	++failures;
	std::cerr << "FAIL: " << testName << " - " << detail << '\n';
}

void check(bool condition, std::string_view testName) {
	check(condition, testName, "assertion failed");
}

template <std::size_t FirstCount, std::size_t SecondCount>
consteval auto make_repeated_words(char first, char second) {
	GXGetOpt::Helpers::FixedString<FirstCount + SecondCount + 2> text;
	text.append(first, FirstCount);
	text.append(' ');
	text.append(second, SecondCount);
	return text;
}

template <std::size_t Count>
consteval auto make_repeated_text(char character) {
	GXGetOpt::Helpers::FixedString<Count + 5> text;
	text.append(character, Count);
	text.append(" end");
	return text;
}

template <std::size_t Count>
consteval auto make_repeated_string(char character) {
	GXGetOpt::Helpers::FixedString<Count + 1> text;
	text.append(character, Count);
	return text;
}

using ShortWordOptionParser = GXGetOpt::OptionParser<
	GXGetOpt::ParserCFG<>,
	GXGetOpt::Option<'x', "", "Main">
>;
static_assert(ShortWordOptionParser::getHelpString() == "  -x Main\n");

using ShortWordHelpTextParser = GXGetOpt::OptionParser<
	GXGetOpt::ParserCFG<>,
	GXGetOpt::HelpText<"Main options:">
>;
static_assert(ShortWordHelpTextParser::getHelpString() == "Main options:\n");

using EmptyDescriptionParser = GXGetOpt::OptionParser<
	GXGetOpt::ParserCFG<>,
	GXGetOpt::Option<'z', "z", "">
>;
static_assert(EmptyDescriptionParser::getHelpString() == "  -z, --z \n");

void reset_getopt_state() {
	// BSD-style libc implementations use optreset + optind=1.
	// GNU libc (and Haiku's getopt_long implementation) uses optind=0 for full reinitialization.
#if defined(__APPLE__) || defined(__FreeBSD__) || defined(__NetBSD__) || defined(__OpenBSD__) || defined(__DragonFly__)
	optreset = 1;
	optind = 1;
#else
	optind = 0;
#endif
	opterr = 0;
	optarg = nullptr;
	optopt = 0;
}

struct ArgumentVector {
	std::vector<std::string> storage;
	std::vector<char*> argv;

	ArgumentVector(std::initializer_list<std::string_view> args) {
		for (std::string_view arg : args) storage.emplace_back(arg);
		argv.reserve(storage.size());
		for (std::string& arg : storage) argv.push_back(arg.data());
	}

	ArgumentVector(const std::vector<std::string>& args) {
		for (const std::string& arg : args) storage.push_back(arg);
		argv.reserve(storage.size());
		for (std::string& arg : storage) argv.push_back(arg.data());
	}

	char** data() { return argv.data(); }
	int size() const { return static_cast<int>(argv.size()); }
};

template <class T>
bool throws_logic_error(T&& fn) {
	try {
		fn();
		return false;
	} catch (const std::logic_error&) {
		return true;
	} catch (...) {
		return false;
	}
}

template <class Parser>
void check_pair_remaining_args(Parser& parser, const std::vector<std::string>& expected, std::string_view testName) {
	auto result = parser.template getRemainingArgs<std::pair<int, const char* const*>>();
	std::vector<std::string> values;
	for (int i = 0; i < result.first; ++i) values.emplace_back(result.second[i]);
	check(values == expected, testName, "argc/argv result did not contain the remaining arguments");
}

template <class Parser>
void check_char_span_remaining_args(Parser& parser, const std::vector<std::string>& expected, std::string_view testName) {
	auto result = parser.template getRemainingArgs<std::span<const char* const>>();
	std::vector<std::string> values;
	for (const char* arg : result) values.emplace_back(arg);
	check(values == expected, testName, "char span result did not contain the remaining arguments");
}

template <class Parser>
void check_string_view_span_remaining_args(Parser& parser, const std::vector<std::string>& expected, std::string_view testName) {
	auto result = parser.template getRemainingArgs<std::span<const std::string_view>>();
	std::vector<std::string> values;
	for (std::string_view arg : result) values.emplace_back(arg);
	check(values == expected, testName, "string_view span result did not contain the remaining arguments");
}

void test_short_options() {
	using Parser = GXGetOpt::OptionParser<
		GXGetOpt::ParserCFG<>,
		GXGetOpt::Option<'a', "alpha", "Enable alpha">,
		GXGetOpt::Option<'b', "beta", "Beta value", GXGetOpt::ArgumentRequirement::RequiredArgument, "value">,
		GXGetOpt::Option<'c', "color", "Optional color", GXGetOpt::ArgumentRequirement::OptionalArgument, "color">
	>;

	Parser parser;
	ArgumentVector args{"program", "-a", "-bcapsule", "-cblue"};
	parser.setInputSource(args.size(), args.data());
	std::vector<std::string> events;
	while (auto opt = parser.next()) {
		std::ostringstream line;
		line << opt.getShortOption();
		if (opt.hasArgument()) line << "=" << *opt.getArgument();
		events.push_back(line.str());
	}
	check(events == std::vector<std::string>({"97", "98=capsule", "99=blue"}),
		"short options: representative cluster and argument forms",
		"expected a, b=capsule, c=blue; got " + [&events] { std::string s; for (auto& e : events) s += e + " "; return s; }());

	Parser adversarial;
	ArgumentVector bad{"program", "-", "-x", "-b"};
	adversarial.setInputSource(bad.size(), bad.data());
	std::vector<std::string> badEvents;
	while (auto opt = adversarial.next()) {
		if (opt.isNonOptionArgument() && opt.hasArgument()) {
			badEvents.push_back("N=" + std::string(*opt.getArgument()));
		} else if (opt.isUnrecognizedOption()) {
			badEvents.push_back("U=" + std::string(opt.getParsedOptionString()));
		} else if (opt.isMissingRequiredArgument()) {
			badEvents.push_back("M=" + std::string(opt.getParsedOptionString()));
		} else {
			badEvents.push_back("O=" + std::to_string(opt.getShortOption()));
		}
	}
	check(badEvents == std::vector<std::string>({"N=-", "U=x", "M=b"}),
		"short options: adversarial prefixes and unknown/missing cases",
		"expected exactly non-option '-', then unknown x, then missing arg for b");

	Parser cluster;
	ArgumentVector clusterArgs{"program", "-ax"};
	cluster.setInputSource(clusterArgs.size(), clusterArgs.data());
	int clusterUnknown = 0;
	bool sawA = false;
	while (auto opt = cluster.next()) {
		if (opt.getShortOption() == 'a') sawA = true;
		if (opt.isUnrecognizedOption()) ++clusterUnknown;
	}
	check(sawA && clusterUnknown == 1,
		"short options: adversarial unknown character in a cluster");

	Parser clusterContinue;
	ArgumentVector clusterContinueArgs{"program", "-xay"};
	clusterContinue.setInputSource(clusterContinueArgs.size(), clusterContinueArgs.data());
	std::vector<std::string> clusterContinueEvents;
	while (auto opt = clusterContinue.next()) {
		if (opt.isUnrecognizedOption()) {
			clusterContinueEvents.push_back("U=" + std::string(opt.getParsedOptionString()));
		} else {
			clusterContinueEvents.push_back("O=" + std::to_string(opt.getShortOption()));
		}
	}
	check(clusterContinueEvents == std::vector<std::string>({"U=x", "O=97", "U=y"}),
		"short options: cluster continues after unrecognized short option",
		"expected unknown x, then option a, then unknown y from -xay");
}

void test_long_options() {
	using Parser = GXGetOpt::OptionParser<
		GXGetOpt::ParserCFG<>,
		GXGetOpt::Option<'a', "alpha", "Alpha">,
		GXGetOpt::Option<'b', "beta", "Beta", GXGetOpt::ArgumentRequirement::RequiredArgument, "value">,
		GXGetOpt::Option<'c', "color", "Color", GXGetOpt::ArgumentRequirement::OptionalArgument, "color">
	>;

	Parser parser;
	ArgumentVector args{"program", "--alp", "--beta=blue", "--color=red", "--color"};
	parser.setInputSource(args.size(), args.data());
	std::vector<std::string> events;
	while (auto opt = parser.next()) {
		std::ostringstream line;
		line << opt.getShortOption();
		if (opt.hasArgument()) line << "=" << *opt.getArgument();
		events.push_back(line.str());
	}
	check(events == std::vector<std::string>({"97", "98=blue", "99=red", "99"}),
		"long options: exact/abbreviated, required and optional forms",
		"unexpected event sequence");

	Parser adversarial;
	ArgumentVector bad{"program", "--", "--unknown", "--col=", "--bet", "--alpha=bogus", "--beta"};
	adversarial.setInputSource(bad.size(), bad.data());
	std::vector<std::string> badEvents;
	while (auto opt = adversarial.next()) {
		if (opt.isNonOptionArgument()) {
			badEvents.push_back("N=" + std::string(*opt.getArgument()));
		} else {
			badEvents.push_back(std::string("O=") + std::to_string(opt.getShortOption()));
		}
	}
	check(badEvents == std::vector<std::string>({
			"N=--unknown", "N=--col=", "N=--bet",
			"N=--alpha=bogus", "N=--beta"
		}),
		"long options: end-of-options marker makes following malformed strings non-options",
		"unexpected event sequence");

	using PrefixParser = GXGetOpt::OptionParser<
		GXGetOpt::ParserCFG<>,
		GXGetOpt::Option<'a', "alpha", "Alpha">,
		GXGetOpt::Option<'d', "alphabet", "Alphabet">
	>;

	PrefixParser prefixParser;
	ArgumentVector prefixArgs{"program", "--alpha", "--alph", "--alphabet"};
	prefixParser.setInputSource(prefixArgs.size(), prefixArgs.data());
	std::vector<std::string> prefixEvents;
	while (auto opt = prefixParser.next()) {
		if (opt.isUnrecognizedOption()) prefixEvents.push_back("unknown");
		else prefixEvents.push_back(std::string("option=") + std::to_string(opt.getShortOption()));
	}
	check(prefixEvents == std::vector<std::string>({"option=97", "unknown", "option=100"}),
		"long options: exact match wins over shared prefix",
		"--alpha and --alphabet must be exact matches, while --alph must be ambiguous");
}

void test_parsed_prefix_string() {
	using Parser = GXGetOpt::OptionParser<
		GXGetOpt::ParserCFG<"/", "//", true, "+", "no-">,
		GXGetOpt::Option<'a', "alpha", "Alpha">,
		GXGetOpt::Option<'b', "beta", "Beta">
	>;

	Parser parser;
	ArgumentVector args{"program", "/ababd", "//alpha", "+bad", "no-alpha", "//unknown", "operand"};
	parser.setInputSource(args.size(), args.data());
	std::vector<std::string> prefixes;
	bool prefixedViewsPointIntoInput = true;
	while (auto opt = parser.next()) {
		std::string_view prefix = opt.getParsedPrefixString();
		prefixes.emplace_back(prefix);
		if (!prefix.empty()) {
			bool pointsIntoInput = false;
			for (const std::string& input : args.storage) {
				pointsIntoInput |= prefix.data() == input.data();
			}
			prefixedViewsPointIntoInput &= pointsIntoInput;
		}
	}
	check(prefixes == std::vector<std::string>({"/", "/", "/", "/", "/", "//", "+", "+", "+", "no-", "//", ""}),
		"parsed prefix string: short, long, negated, unknown, and non-option inputs",
		"expected each result to preserve its exact prefix, or return an empty prefix when none was present");
	check(prefixedViewsPointIntoInput,
		"parsed prefix string: prefixed results are views into the original input");

	auto end = parser.next();
	check(end.isEndOfInput() && end.getParsedPrefixString().empty(),
		"parsed prefix string: end of input has no prefix");
}

void test_parsed_option_string() {
	using Parser = GXGetOpt::OptionParser<
		GXGetOpt::ParserCFG<>,
		GXGetOpt::Option<'a', "alpha", "Alpha">,
		GXGetOpt::Option<'b', "beta", "Beta">,
		GXGetOpt::Option<'c', "color", "Color">,
		GXGetOpt::Option<'d', "data", "Data", GXGetOpt::RequiredArgument, "value">,
		GXGetOpt::Option<200, "output", "Output", GXGetOpt::RequiredArgument, "file">
	>;

	Parser parser;
	ArgumentVector args{"program", "-abc", "-dVALUE", "--output=file", "operand", "-"};
	parser.setInputSource(args.size(), args.data());
	std::vector<std::string> optionStrings;
	bool optionViewsPointIntoInput = true;
	std::vector<const char*> expectedViewStarts{
		args.storage[1].data() + 1,
		args.storage[1].data() + 2,
		args.storage[1].data() + 3,
		args.storage[2].data() + 1,
		args.storage[3].data() + 2
	};
	std::size_t optionIndex = 0;
	while (auto opt = parser.next()) {
		std::string_view option = opt.getParsedOptionString();
		optionStrings.emplace_back(option);
		if (optionIndex < expectedViewStarts.size()) {
			optionViewsPointIntoInput &= option.data() == expectedViewStarts[optionIndex];
		}
		++optionIndex;
	}
	check(optionStrings == std::vector<std::string>({"a", "b", "c", "d", "output", "", ""}),
		"parsed option string: excludes prefixes, attached arguments, and other cluster options",
		"expected each option string alone, and empty strings for positional arguments");
	check(optionViewsPointIntoInput,
		"parsed option string: option strings are views into the original input");

	using PrefixOnlyParser = GXGetOpt::OptionParser<
		GXGetOpt::ParserCFG<"//", "!!">,
		GXGetOpt::Option<'a', "alpha", "Alpha">
	>;
	PrefixOnlyParser prefixOnlyParser;
	ArgumentVector prefixOnlyArgs{"program", "//"};
	prefixOnlyParser.setInputSource(prefixOnlyArgs.size(), prefixOnlyArgs.data());
	auto prefixOnly = prefixOnlyParser.next();
	check(prefixOnly.isUnrecognizedOption() && prefixOnly.getParsedOptionString().empty(),
		"parsed option string: prefix without an option has an empty option string");
}

void test_negation() {
	using Parser = GXGetOpt::OptionParser<
		GXGetOpt::ParserCFG<"/", "!", true, "+", "~">,
		GXGetOpt::Option<'a', "alpha", "Alpha">,
		GXGetOpt::Option<'b', "beta", "Beta", GXGetOpt::ArgumentRequirement::RequiredArgument, "value">
	>;

	Parser parser;
	ArgumentVector args{"program", "/a", "+a", "~alp", "!beta=blue", "/bgreen", "+bred"};
	parser.setInputSource(args.size(), args.data());
	std::vector<std::string> events;
	while (auto opt = parser.next()) {
		std::ostringstream line;
		line << opt.getShortOption();
		line << (opt.isNegated() ? "-neg" : "-pos");
		if (opt.hasArgument()) line << "=" << *opt.getArgument();
		events.push_back(line.str());
	}
	check(events.size() == 6
		&& events[0] == "97-pos" && events[1] == "97-neg"
		&& events[2] == "97-neg" && events[3] == "98-pos=blue"
		&& events[4] == "98-pos=green" && events[5] == "98-neg=red",
		"negation: normal and adversarial positive/negated prefixes",
		"unexpected event sequence");

	using GCCOuter = GXGetOpt::OptionParser<
		GXGetOpt::ParserCFG<>,
		GXGetOpt::Option<'W', "", "Warning control", GXGetOpt::ArgumentRequirement::RequiredArgument, "warning">
	>;

	GCCOuter warningParser;
	ArgumentVector warningArgs{"program", "-Wunused-variable", "-Wno-unused-variable"};
	warningParser.setInputSource(warningArgs.size(), warningArgs.data());

	using WarningName = GXGetOpt::OptionParser<
		GXGetOpt::ParserCFG<"+", "", true, "+-", "no-">,
		GXGetOpt::Option<1001, "unused-variable", "Unused variable warning">
	>;

	int warningNames = 0;
	int negatedWarningNames = 0;
	while (auto opt = warningParser.next()) {
		if (opt.getShortOption() != 'W' || !opt.hasArgument()) {
			check(false, "negation: GCC-style -W dispatch", "-W did not yield its required warning argument");
			continue;
		}

		std::string_view warningName = *opt.getArgument();
		std::array<std::string_view, 1> innerArgs{warningName};
		std::span<const std::string_view> innerSpan(innerArgs);
		WarningName nameParser;
		nameParser.setInputSource(innerSpan);
		while (auto inner = nameParser.next()) {
			if (inner.getShortOption() == 1001) {
				++warningNames;
				if (inner.isNegated()) ++negatedWarningNames;
			}
		}
	}
	check(warningNames == 2 && negatedWarningNames == 1,
		"negation: GCC-style -W dispatched to a null-prefix warning parser",
		"expected one positive and one negated warning name");
}

void test_disallowed_negation() {
	using Parser = GXGetOpt::OptionParser<
		GXGetOpt::ParserCFG<"-", "--", true, "+", "++">,
		GXGetOpt::Option<'x', "exclusive", "Cannot be negated", GXGetOpt::NoArgument, "arg", GXGetOpt::NotNegatable>
	>;

	Parser parser;
	ArgumentVector args{"program", "-x", "+x", "--exclusive", "++exclusive"};
	parser.setInputSource(args.size(), args.data());
	std::vector<std::string> events;
	while (auto opt = parser.next()) {
		std::string event = opt.isDisallowedNegation() ? "D" : "O";
		event += opt.isShortOption() ? "S" : "L";
		event += opt.isNegated() ? "N:" : "P:";
		event += opt.getParsedOptionString();
		events.push_back(std::move(event));
	}
	check(events == std::vector<std::string>({"OSP:x", "DSN:x", "OLP:exclusive", "DLN:exclusive"}),
		"negation: NotNegatable option rejects both negated forms",
		"ordinary prefixes should parse, while negated short/long prefixes should return DisallowedNegation");

	using RequiredParser = GXGetOpt::OptionParser<
		GXGetOpt::ParserCFG<"-", "--", true, "+", "++">,
		GXGetOpt::Option<'r', "required", "Required but not negatable", GXGetOpt::RequiredArgument, "value", GXGetOpt::NotNegatable>
	>;

	auto reports_missing_before_disallowed_negation = [](std::string_view token, std::string_view expectedName) {
		RequiredParser parser;
		std::array<std::string_view, 1> args{token};
		parser.setInputSource(std::span<const std::string_view>(args));
		auto opt = parser.next();
		return opt.isMissingRequiredArgument()
			&& !opt.isDisallowedNegation()
			&& opt.isNegated()
			&& opt.getParsedOptionString() == expectedName
			&& parser.next().isEndOfInput();
	};
	check(reports_missing_before_disallowed_negation("+r", "r")
		&& reports_missing_before_disallowed_negation("++required", "required"),
		"negation: missing required argument takes precedence over disallowed negation",
		"negated short/long required options without arguments must report MissingRequiredArgument first");
}

void test_non_option_arguments() {
	using Parser = GXGetOpt::OptionParser<
		GXGetOpt::ParserCFG<>,
		GXGetOpt::Option<'a', "alpha", "Alpha">,
		GXGetOpt::Option<'b', "beta", "Beta", GXGetOpt::ArgumentRequirement::RequiredArgument, "value">
	>;

	Parser parser;
	ArgumentVector args{"program", "first", "-a", "second", "--beta=blue", "-bgreen", "last"};
	parser.setInputSource(args.size(), args.data());
	std::vector<std::string> events;
	while (auto opt = parser.next()) {
		if (opt.isNonOptionArgument()) events.push_back("N=" + std::string(*opt.getArgument()));
		else events.push_back(std::string("O=") + std::to_string(opt.getShortOption())
			+ (opt.hasArgument() ? "=" + std::string(*opt.getArgument()) : ""));
	}
	check(events == std::vector<std::string>({"N=first", "O=97", "N=second", "O=98=blue", "O=98=green", "N=last"}),
		"non-option arguments: in-order representative parsing",
		"unexpected event sequence");

	Parser adversarial;
	ArgumentVector bad{"program", "", "-", "plain-with-dashes-", "--", "tail"};
	adversarial.setInputSource(bad.size(), bad.data());
	bool sawDash = false;
	bool sawTail = false;
	bool sawMarkerReported = false;
	while (auto opt = adversarial.next()) {
		if (opt.isNonOptionArgument()) {
			std::string arg(*opt.getArgument());
			if (arg == "plain-with-dashes-") sawDash = true;
			if (arg == "tail") sawTail = true;
		}
		if (opt.getParsedOptionString() == "--") sawMarkerReported = true;
	}
	check(sawDash,
		"non-option arguments: adversarial dash-containing strings",
		std::string("dash-containing=") + (sawDash ? "yes" : "no") + ", tail=" + (sawTail ? "yes" : "no"));
	check(sawTail && !sawMarkerReported,
		"non-option arguments: double-dash handling",
		"the marker should not be reported, and following arguments should be non-options");

	using EmptyPrefixParser = GXGetOpt::OptionParser<
		GXGetOpt::ParserCFG<"", "-">,
		GXGetOpt::Option<'a', "alpha", "Alpha">
	>;

	EmptyPrefixParser emptyPrefix;
	ArgumentVector edgeArgs{"program", "", "-", "a"};
	emptyPrefix.setInputSource(edgeArgs.size(), edgeArgs.data());
	std::vector<std::string> edgeEvents;
	while (auto opt = emptyPrefix.next()) {
		if (opt.isNonOptionArgument()) edgeEvents.push_back("N=" + std::string(*opt.getArgument()));
		else edgeEvents.push_back("O=" + std::to_string(opt.getShortOption()));
	}
	check(edgeEvents == std::vector<std::string>({"N=", "N=-", "O=97"}),
		"non-option arguments: empty string and '-' stay non-options even with empty short prefix",
		"expected empty and '-' as non-options, followed by short option a");
}

void test_end_of_options_edge_cases() {
	using Parser = GXGetOpt::OptionParser<
		GXGetOpt::ParserCFG<>,
		GXGetOpt::Option<'a', "alpha", "Alpha">
	>;

	ArgumentVector emptyAfterMarker{"program", "--", ""};
	Parser emptyParser;
	emptyParser.setInputSource(emptyAfterMarker.size(), emptyAfterMarker.data());
	auto emptyResult = emptyParser.next();
	check(emptyResult.isNonOptionArgument()
		&& emptyResult.hasArgument()
		&& *emptyResult.getArgument() == "",
		"end-of-options: empty argument after marker",
		"empty argument must be returned as a non-option, not as an unrecognized option");
	check(emptyParser.next().isEndOfInput(),
		"end-of-options: empty argument after marker terminates parsing");

	ArgumentVector finalMarker{"program", "--"};
	Parser markerParser;
	markerParser.setInputSource(finalMarker.size(), finalMarker.data());
	check(markerParser.next().isEndOfInput(),
		"end-of-options: marker is final argument",
		"parsing must end without reading past the input bounds");
	check(markerParser.next().isEndOfInput(),
		"end-of-options: repeated parse after final marker",
		"repeated calls must continue to return end-of-options");
}

void test_help_formatting() {
	using Parser = GXGetOpt::OptionParser<
		GXGetOpt::ParserCFG<>,
		GXGetOpt::Option<'h', "help", "Show all help information">,
		GXGetOpt::Option<'o', "output", "Write the result to a named file", GXGetOpt::ArgumentRequirement::RequiredArgument, "file">,
		GXGetOpt::Option<'p', "profile", "Choose a profile", GXGetOpt::ArgumentRequirement::OptionalArgument, "name">
	>;

	Parser parser;
	std::string help(parser.getHelpString());
	check(help.find("  -h, --help") != std::string::npos
		&& help.find("  -o, --output <file>") != std::string::npos
		&& help.find("  -p, --profile[=name]") != std::string::npos,
		"help formatting: representative labels and argument placeholders",
		"missing expected label");
	check(help.find("Show all help information") != std::string::npos
		&& help.find("Write the result") != std::string::npos,
		"help formatting: representative descriptions",
		"missing expected description");

	GXGetOpt::OptionView view{GXGetOpt::Option<'x', "extraordinary", "An intentionally unusually-long-description-for-wrapping",
		GXGetOpt::ArgumentRequirement::RequiredArgument, "argument">{}};
	auto lines = view.formatDescriptionLines(4, 20);
	check(!lines.empty() && lines.size() >= 2,
		"help formatting: adversarial narrow width and long unbroken word",
		"description did not produce wrapped lines");
	bool allWithin = true;
	for (std::string& line : lines) if (line.size() > 16) allWithin = false;
	check(allWithin,
		"help formatting: adversarial wrap width",
		"a formatted description line exceeded the requested width");
	GXGetOpt::OptionView spacingView{GXGetOpt::Option<'s', "", "abc xxxxxxxx">{}};
	auto spacingLines = spacingView.formatDescriptionLines(3, 10);
	check(spacingLines == std::vector<std::string>({"abc xx-", "xxxxxx"}),
		"help formatting: separator before a split long word",
		"a long word following text must be separated and remain within the requested width");

	using BoundaryOptionParser = GXGetOpt::OptionParser<
		GXGetOpt::ParserCFG<>,
		GXGetOpt::Option<'x', "", make_repeated_words<74, 76>('a', 'b')>
	>;
	const std::string optionHelp(BoundaryOptionParser::getHelpString());
	const std::string expectedOptionText = "  -x " + std::string(72, 'a')
		+ "-\n     aa " + std::string(69, 'b') + "-\n     " + std::string(7, 'b') + "\n";
	check(optionHelp == expectedOptionText,
		"help formatting: option long-word boundary",
		"option lines should respect the total-width limit and preserve a word separator");

	using NewlineDescriptionParser = GXGetOpt::OptionParser<
		GXGetOpt::ParserCFG<>,
		GXGetOpt::Option<'x', make_repeated_string<60>('l'), make_repeated_string<80>('d')>
	>;
	const std::string newlineDescriptionHelp(NewlineDescriptionParser::getHelpString());
	const std::string expectedNewlineDescription = "  -x, --" + std::string(60, 'l')
		+ "\n    " + std::string(73, 'd') + "-\n    " + std::string(7, 'd') + "\n";
	check(newlineDescriptionHelp == expectedNewlineDescription,
		"help formatting: wrapped option description on a separate label line",
		"first and continuation lines should use the same four-column indentation and fit 78 columns");

	using BoundaryHelpTextParser = GXGetOpt::OptionParser<
		GXGetOpt::ParserCFG<>,
		GXGetOpt::HelpText<make_repeated_text<77>('c')>
	>;
	const std::string helpText(BoundaryHelpTextParser::getHelpString());
	check(helpText == std::string(77, 'c') + "\nend\n",
		"help formatting: help-text word boundary",
		"a word that fits on a fresh line should wrap intact instead of splitting at one remaining column");

	constexpr std::string_view shortOptionHelp = ShortWordOptionParser::getHelpString();
	check(shortOptionHelp == "  -x Main\n",
		"help formatting: constexpr short option-description word",
		"short option descriptions should be emitted intact");

	constexpr std::string_view shortHelpText = ShortWordHelpTextParser::getHelpString();
	check(shortHelpText == "Main options:\n",
		"help formatting: constexpr short HelpText word",
		"short help text should be emitted intact");
	const std::string emptyDescriptionHelp(EmptyDescriptionParser::getHelpString());
	check(emptyDescriptionHelp == "  -z, --z \n",
		"help formatting: empty option description",
		"empty descriptions should print their label and newline without indexing an empty line list");

	check(view.generateHelpStringLabel("/", "!", '=') == "/x, !extraordinary <argument>",
		"help formatting: custom prefixes",
		"unexpected custom-prefix label");

	GXGetOpt::OptionView optionalLongView{GXGetOpt::Option<'p', "profile", "Profile",
		GXGetOpt::ArgumentRequirement::OptionalArgument, "name">{}};
	check(optionalLongView.generateHelpStringLabel("/", "!", ':') == "/p, !profile[:name]",
		"help formatting: custom long argument separator",
		"optional long-option label did not use configured separator");
}

void test_long_argument_separator() {
	using CustomSepParser = GXGetOpt::OptionParser<
		GXGetOpt::ParserCFG<"-", "--", false, "+", "++", ':'>,
		GXGetOpt::Option<'a', "alpha", "Alpha">,
		GXGetOpt::Option<'b', "beta", "Beta", GXGetOpt::ArgumentRequirement::RequiredArgument, "value">,
		GXGetOpt::Option<'c', "color", "Color", GXGetOpt::ArgumentRequirement::OptionalArgument, "color">
	>;

	CustomSepParser parser;
	ArgumentVector args{"program", "--alpha", "--beta:blue", "--be:amber", "--beta", "green", "--color:red", "--color:", "--color"};
	parser.setInputSource(args.size(), args.data());
	std::vector<std::string> events;
	while (auto opt = parser.next()) {
		std::ostringstream line;
		line << opt.getShortOption();
		if (opt.hasArgument()) line << "=" << *opt.getArgument();
		events.push_back(line.str());
	}
	check(events == std::vector<std::string>({"97", "98=blue", "98=amber", "98=green", "99=red", "99=", "99"}),
		"long separator: custom ':' attached and detached argument forms",
		"unexpected event sequence for custom long argument separator");

	CustomSepParser adversarial;
	ArgumentVector bad{"program", "--beta=cyan", "--alpha:bogus", "--color=violet", "--z:orange"};
	adversarial.setInputSource(bad.size(), bad.data());
	std::vector<std::string> badEvents;
	while (auto opt = adversarial.next()) {
		if (opt.isUnrecognizedOption()) badEvents.push_back("U=" + std::string(opt.getParsedOptionString()));
		else badEvents.push_back("O=" + std::to_string(opt.getShortOption()));
	}
	check(badEvents == std::vector<std::string>({"U=beta=cyan", "U=alpha:bogus", "U=color=violet", "U=z"}),
		"long separator: '=' no longer attaches when separator is ':'",
		"expected unrecognized events for wrong separator or invalid no-arg attachment");

	using NegatedParser = GXGetOpt::OptionParser<
		GXGetOpt::ParserCFG<"/", "!", true, "+", "~", ':'>,
		GXGetOpt::Option<'b', "beta", "Beta", GXGetOpt::ArgumentRequirement::RequiredArgument, "value">
	>;

	NegatedParser negated;
	ArgumentVector negatedArgs{"program", "~beta:blue", "+bgreen"};
	negated.setInputSource(negatedArgs.size(), negatedArgs.data());
	std::vector<std::string> negatedEvents;
	while (auto opt = negated.next()) {
		std::ostringstream line;
		line << opt.getShortOption() << (opt.isNegated() ? "-neg" : "-pos");
		if (opt.hasArgument()) line << "=" << *opt.getArgument();
		negatedEvents.push_back(line.str());
	}
	check(negatedEvents == std::vector<std::string>({"98-neg=blue", "98-neg=green"}),
		"long separator: custom separator composes with negated prefixes",
		"expected negated long and short forms to retain argument parsing semantics");
}

struct NormalizedEvent {
	GXGetOpt::ShortOpt code = 0;
	std::string arg;
	bool negated = false;
	bool hasArgument = false;
	bool isNonOption = false;
	bool isMissing = false;
	bool isUnknown = false;
};

bool normalizedEventsEqual(const NormalizedEvent& a, const NormalizedEvent& b) {
	bool codeEqual = a.code == b.code;
	if (a.isMissing || b.isMissing) codeEqual = a.isMissing && b.isMissing;
	if (a.isUnknown || b.isUnknown) codeEqual = a.isUnknown && b.isUnknown;
	return codeEqual
		&& a.arg == b.arg
		&& a.hasArgument == b.hasArgument
		&& a.isNonOption == b.isNonOption
		&& a.isMissing == b.isMissing
		&& a.isUnknown == b.isUnknown;
}

struct PosixlyCorrectGuard {
	bool hadOriginal = false;
	std::string original;

	PosixlyCorrectGuard() {
		if (const char* value = std::getenv("POSIXLY_CORRECT")) {
			hadOriginal = true;
			original = value;
		}
		setenv("POSIXLY_CORRECT", "1", 1);
	}

	~PosixlyCorrectGuard() {
		if (hadOriginal) setenv("POSIXLY_CORRECT", original.c_str(), 1);
		else unsetenv("POSIXLY_CORRECT");
	}

	PosixlyCorrectGuard(const PosixlyCorrectGuard&) = delete;
	PosixlyCorrectGuard& operator=(const PosixlyCorrectGuard&) = delete;
	PosixlyCorrectGuard(PosixlyCorrectGuard&&) = delete;
	PosixlyCorrectGuard& operator=(PosixlyCorrectGuard&&) = delete;
};

std::vector<NormalizedEvent> collect_gnu_events_with_nonoptions(
	const std::vector<std::string>& storage,
	const option* longOptions,
	const char* shortOptions
) {
	PosixlyCorrectGuard posixlyCorrect;
	std::vector<NormalizedEvent> events;
	std::size_t cursor = 1;

	while (cursor < storage.size()) {
		std::vector<std::string> tail{"program"};
		tail.insert(tail.end(), storage.begin() + static_cast<std::ptrdiff_t>(cursor), storage.end());
		ArgumentVector gnuArgs(tail);

		reset_getopt_state();
		bool finalCallAdvanced = false;
		for (;;) {
			int index = 0;
			int before = optind;
			int result = getopt_long(gnuArgs.size(), gnuArgs.data(), shortOptions, longOptions, &index);
			if (result == -1) {
				finalCallAdvanced = optind > before;
				break;
			}
			NormalizedEvent event{};
			event.code = static_cast<GXGetOpt::ShortOpt>(result);
			if (optarg) {
				event.arg = optarg;
				event.hasArgument = true;
			}
			event.isMissing = result == ':';
			event.isUnknown = result == '?';
			events.push_back(event);
		}

		const int consumed = optind - 1;
		const std::size_t nextCursor = cursor + static_cast<std::size_t>(consumed > 0 ? consumed : 0);
		if (consumed > 0 && finalCallAdvanced && nextCursor > 0 && storage[nextCursor - 1] == "--") {
			for (std::size_t i = nextCursor; i < storage.size(); ++i) {
				NormalizedEvent event{};
				event.code = GXGetOpt::Sentinel::NonOptionArgument;
				event.arg = storage[i];
				event.hasArgument = true;
				event.isNonOption = true;
				events.push_back(event);
			}
			break;
		}

		if (consumed <= 0) {
			NormalizedEvent event{};
			event.code = GXGetOpt::Sentinel::NonOptionArgument;
			event.arg = storage[cursor];
			event.hasArgument = true;
			event.isNonOption = true;
			events.push_back(event);
			++cursor;
		} else {
			cursor += static_cast<std::size_t>(consumed);
		}
	}

	return events;
}

void test_getopt_long_parity() {
	using GXParser = GXGetOpt::OptionParser<
		GXGetOpt::ParserCFG<>,
		GXGetOpt::Option<'a', "alpha", "Alpha">,
		GXGetOpt::Option<'b', "beta", "Beta", GXGetOpt::ArgumentRequirement::RequiredArgument, "value">,
		GXGetOpt::Option<'c', "color", "Color", GXGetOpt::ArgumentRequirement::OptionalArgument, "color">,
		GXGetOpt::Option<'d', "alphabet", "Alphabet">
	>;

	const option longOptions[] = {
		{"alpha", no_argument, nullptr, 'a'},
		{"alphabet", no_argument, nullptr, 'd'},
		{"beta", required_argument, nullptr, 'b'},
		{"color", optional_argument, nullptr, 'c'},
		{nullptr, 0, nullptr, 0}
	};

	std::vector<std::vector<std::string>> cases = {
		{"-a"}, {"-ab"}, {"-bFILE"}, {"-b", "FILE"}, {"-c"}, {"-cBLUE"},
		{"--alpha"}, {"--alphabet"}, {"--alph"}, {"--alp"}, {"--beta=BLUE"}, {"--beta", "BLUE"}, {"--color=RED"}, {"--color="},
		{"plain"}, {"plain", "-a"}, {"-a", "plain", "--beta=BLUE"},
		{"--", "-a"}, {"-a", "--", "-b"}, {"-b", "--", "non-option-argument", "-a"}
	};

	for (const auto& tokenCase : cases) {
		std::vector<std::string> storage{"program"};
		storage.insert(storage.end(), tokenCase.begin(), tokenCase.end());
		ArgumentVector gxArgs(storage);
		GXParser gx;
		gx.setInputSource(gxArgs.size(), gxArgs.data());
		std::vector<NormalizedEvent> gxEvents;
		while (auto opt = gx.next()) {
			NormalizedEvent event{};
			event.code = opt.getShortOption();
			if (opt.hasArgument()) {
				event.arg = std::string(*opt.getArgument());
				event.hasArgument = true;
			}
			event.negated = opt.isNegated();
			event.isNonOption = opt.isNonOptionArgument();
			event.isMissing = opt.isMissingRequiredArgument();
			event.isUnknown = opt.isUnrecognizedOption();
			gxEvents.push_back(event);
		}

		std::vector<NormalizedEvent> gnuEvents = collect_gnu_events_with_nonoptions(storage, longOptions, ":ab:c::");

		bool equal = gxEvents.size() == gnuEvents.size();
		if (equal) {
			for (std::size_t i = 0; i < gxEvents.size(); ++i) {
				if (!normalizedEventsEqual(gxEvents[i], gnuEvents[i])) {
					equal = false;
					break;
				}
			}
		}
		std::string label;
		for (std::size_t i = 0; i < tokenCase.size(); ++i) label += (i ? " " : "") + tokenCase[i];
		check(equal, "getopt_long parity: " + label,
			"GXGetOpt and getopt_long produced different events");
	}

	{
		ArgumentVector args{"program", "--", "plain", "-a"};
		GXParser gx;
		gx.setInputSource(args.size(), args.data());
		std::vector<std::string> gxPostMarkerArgs;
		bool gxParsedPostMarkerOption = false;
		while (auto opt = gx.next()) {
			if (opt.isNonOptionArgument()) {
				gxPostMarkerArgs.emplace_back(*opt.getArgument());
			} else {
				gxParsedPostMarkerOption = true;
			}
		}

		ArgumentVector gnuArgs{"program", "--", "plain", "-a"};
		reset_getopt_state();
		std::vector<int> gnuResults;
		for (;;) {
			int result = getopt_long(gnuArgs.size(), gnuArgs.data(), "a", longOptions, nullptr);
			if (result == -1) break;
			gnuResults.push_back(result);
		}

		check(gxPostMarkerArgs == std::vector<std::string>({"plain", "-a"})
			&& !gxParsedPostMarkerOption
			&& gnuResults.empty(),
			"getopt_long parity: adversarial end-of-options delimiter",
			"GXGetOpt exposed the wrong post-'--' arguments or getopt_long returned an option");
	}
}
void test_error_handling() {
	using Parser = GXGetOpt::OptionParser<
		GXGetOpt::ParserCFG<>,
		GXGetOpt::Option<'r', "required", "Required", GXGetOpt::ArgumentRequirement::RequiredArgument, "value">,
		GXGetOpt::Option<'o', "optional", "Optional", GXGetOpt::ArgumentRequirement::OptionalArgument, "value">
	>;

	Parser missingShort;
	ArgumentVector missingShortArgs{"program", "-r"};
	missingShort.setInputSource(missingShortArgs.size(), missingShortArgs.data());
	int missingShortCount = 0;
	while (auto opt = missingShort.next()) if (opt.isMissingRequiredArgument()) ++missingShortCount;

	Parser missingLong;
	ArgumentVector missingLongArgs{"program", "--required"};
	missingLong.setInputSource(missingLongArgs.size(), missingLongArgs.data());
	int missingLongCount = 0;
	while (auto opt = missingLong.next()) if (opt.isMissingRequiredArgument()) ++missingLongCount;

	check(missingShortCount == 1 && missingLongCount == 1,
		"error handling: missing short and long required arguments");

	Parser unknown;
	ArgumentVector unknownArgs{"program", "-z", "--nonesuch", "---", "-?"};
	unknown.setInputSource(unknownArgs.size(), unknownArgs.data());
	int unknownCount = 0;
	while (auto opt = unknown.next()) if (opt.isUnrecognizedOption()) ++unknownCount;
	check(unknownCount == 4, "error handling: adversarial unrecognized short/long/options",
		"unexpected number of unrecognized options");

	Parser badOptional;
	ArgumentVector optionalArgs{"program", "-o", "--optional", "--optional="};
	badOptional.setInputSource(optionalArgs.size(), optionalArgs.data());
	int optionalCount = 0;
	while (auto opt = badOptional.next()) {
		if (opt.getShortOption() == 'o') ++optionalCount;
	}
	check(optionalCount == 3, "error handling: optional arguments remain valid with and without values");
}

void test_input_source_types() {
	using Parser = GXGetOpt::OptionParser<
		GXGetOpt::ParserCFG<>,
		GXGetOpt::Option<'a', "alpha", "Alpha">,
		GXGetOpt::Option<'b', "beta", "Beta", GXGetOpt::ArgumentRequirement::RequiredArgument, "value">
	>;

	ArgumentVector argvArgs{"program", "-a", "--beta=value", "tail"};
	Parser argcParser;
	argcParser.setInputSource(argvArgs.size(), argvArgs.data());
	int argcEvents = 0;
	while (auto opt = argcParser.next()) ++argcEvents;
	check(argcEvents == 3, "input source: argc/argv pair", "expected a, beta, and non-option tail");

	std::array<const char*, 3> charPtrArgs{"program", "-a", "--beta=value"};
	std::span<const char*> charPtrSpan(charPtrArgs);
	Parser charPtrParser;
	charPtrParser.setInputSource(charPtrSpan);
	int charPtrFlagCount = 0;
	bool charPtrArgumentOk = false;
	while (auto opt = charPtrParser.next()) {
		if (opt.getShortOption() == 'a') ++charPtrFlagCount;
		if (opt.getShortOption() == 'b') charPtrArgumentOk = opt.hasArgument() && *opt.getArgument() == "value";
	}
	check(charPtrFlagCount == 1 && charPtrArgumentOk,
		"input source: span<const char*>", "-a and --beta=value were not both parsed");

	std::array<std::string_view, 3> stringViewArgs{"program", "-a", "--beta=value"};
	std::span<const std::string_view> stringViewSpan(stringViewArgs);
	Parser stringViewParser;
	stringViewParser.setInputSource(stringViewSpan);
	int stringViewFlagCount = 0;
	bool stringViewArgumentOk = false;
	while (auto opt = stringViewParser.next()) {
		if (opt.getShortOption() == 'a') ++stringViewFlagCount;
		if (opt.getShortOption() == 'b') stringViewArgumentOk = opt.hasArgument() && *opt.getArgument() == "value";
	}
	check(stringViewFlagCount == 1 && stringViewArgumentOk,
		"input source: span<const string_view>", "-a and --beta=value were not both parsed");
}

void test_remaining_args() {
	using Parser = GXGetOpt::OptionParser<
		GXGetOpt::ParserCFG<>,
		GXGetOpt::Option<'a', "alpha", "Alpha">
	>;

	// argc/argv input source
	{
		ArgumentVector unparsed{"program", "-a", "tail"};
		Parser none;
		none.setInputSource(unparsed.size(), unparsed.data());
		check_pair_remaining_args(none, {"-a", "tail"}, "remaining args: argc/argv, none parsed");
		check(throws_logic_error([&] { (void)none.getRemainingArgs<std::span<const char* const>>(); }),
			"remaining args: argc/argv rejects char span", "expected std::logic_error");
		check(throws_logic_error([&] { (void)none.getRemainingArgs<std::span<const std::string_view>>(); }),
			"remaining args: argc/argv rejects string_view span", "expected std::logic_error");

		ArgumentVector partial{"program", "-a", "tail"};
		Parser some;
		some.setInputSource(partial.size(), partial.data());
		(void)some.next();
		check_pair_remaining_args(some, {"tail"}, "remaining args: argc/argv, some parsed");

		ArgumentVector complete{"program", "-a"};
		Parser all;
		all.setInputSource(complete.size(), complete.data());
		(void)all.next();
		check_pair_remaining_args(all, {}, "remaining args: argc/argv, all parsed");

		Parser unset;
		check(throws_logic_error([&] { (void)unset.getRemainingArgs<std::pair<int, const char* const*>>(); }),
			"remaining args: unset source rejects argc/argv", "expected std::logic_error");
		check(throws_logic_error([&] { (void)unset.getRemainingArgs<std::span<const char* const>>(); }),
			"remaining args: unset source rejects char span", "expected std::logic_error");
		check(throws_logic_error([&] { (void)unset.getRemainingArgs<std::span<const std::string_view>>(); }),
			"remaining args: unset source rejects string_view span", "expected std::logic_error");
	}

	// span<const char*> input source
	{
		std::array<const char*, 2> unparsedArgs{"-a", "tail"};
		std::array<const char*, 2> partialArgs{"-a", "tail"};
		std::array<const char*, 1> completeArgs{"-a"};

		Parser none;
		none.setInputSource(std::span<const char*>(unparsedArgs));
		check_char_span_remaining_args(none, {"-a", "tail"}, "remaining args: char span, none parsed");
		check(throws_logic_error([&] { (void)none.getRemainingArgs<std::pair<int, const char* const*>>(); }),
			"remaining args: char span rejects argc/argv", "expected std::logic_error");
		check(throws_logic_error([&] { (void)none.getRemainingArgs<std::span<const std::string_view>>(); }),
			"remaining args: char span rejects string_view span", "expected std::logic_error");

		Parser some;
		some.setInputSource(std::span<const char*>(partialArgs));
		(void)some.next();
		check_char_span_remaining_args(some, {"tail"}, "remaining args: char span, some parsed");

		Parser all;
		all.setInputSource(std::span<const char*>(completeArgs));
		(void)all.next();
		check_char_span_remaining_args(all, {}, "remaining args: char span, all parsed");
	}

	// span<const string_view> input source
	{
		std::array<std::string_view, 2> unparsedArgs{"-a", "tail"};
		std::array<std::string_view, 2> partialArgs{"-a", "tail"};
		std::array<std::string_view, 1> completeArgs{"-a"};

		Parser none;
		none.setInputSource(std::span<const std::string_view>(unparsedArgs));
		check_string_view_span_remaining_args(none, {"-a", "tail"}, "remaining args: string_view span, none parsed");
		check(throws_logic_error([&] { (void)none.getRemainingArgs<std::pair<int, const char* const*>>(); }),
			"remaining args: string_view span rejects argc/argv", "expected std::logic_error");
		check(throws_logic_error([&] { (void)none.getRemainingArgs<std::span<const char* const>>(); }),
			"remaining args: string_view span rejects char span", "expected std::logic_error");

		Parser some;
		some.setInputSource(std::span<const std::string_view>(partialArgs));
		(void)some.next();
		check_string_view_span_remaining_args(some, {"tail"}, "remaining args: string_view span, some parsed");

		Parser all;
		all.setInputSource(std::span<const std::string_view>(completeArgs));
		(void)all.next();
		check_string_view_span_remaining_args(all, {}, "remaining args: string_view span, all parsed");
	}
}

} // namespace

int main() {
	auto run = [](std::string_view name, auto fn) {
		try {
			fn();
		} catch (const std::exception& error) {
			++failures;
			std::cerr << "FAIL: " << name << " - exception: " << error.what() << '\n';
		} catch (...) {
			++failures;
			std::cerr << "FAIL: " << name << " - unknown exception\n";
		}
	};

	run("short options", test_short_options);
	run("long options", test_long_options);
	run("parsed prefix string", test_parsed_prefix_string);
	run("parsed option string", test_parsed_option_string);
	run("negation", test_negation);
	run("disallowed negation", test_disallowed_negation);
	run("non-option arguments", test_non_option_arguments);
	run("end-of-options edge cases", test_end_of_options_edge_cases);
	run("help formatting", test_help_formatting);
	run("long argument separator", test_long_argument_separator);
	run("getopt_long parity", test_getopt_long_parity);
	run("error handling", test_error_handling);
	run("input sources", test_input_source_types);
	run("remaining args", test_remaining_args);

	std::cout << passed << " checks passed; " << failures << " checks failed.\n";
	return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
