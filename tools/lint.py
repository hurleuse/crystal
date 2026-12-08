"""Repository rules as checks: python tools/lint.py [paths]. --rules lists them, --self-test runs their examples."""

import argparse
import bisect
import os
import pathlib
import re
import subprocess
import sys
import typing

ROOT = pathlib.Path(__file__).resolve().parent.parent
GAME_HEADER = "src/game/game.hpp"
SOURCE = re.compile(r"(libs|games)/.*\.(cpp|hpp)$")
TEXT_SUFFIXES = {".md", ".txt", ".h", ".hpp", ".cpp", ".py", ".cmake", ".json", ".gsc", ".lua", ".rc", ".in", ".yml"}
SAMPLE = "libs/gui/src/sample.cpp"
ALLOWANCE = re.compile(r"//\s*allow\s+([\w-]+)\s*:(.*)")


class Finding(typing.NamedTuple):
    path: str
    line: int
    rule: str
    message: str


class Source(typing.NamedTuple):
    path: str
    raw: list[str]
    code: list[str]
    comments: list[tuple[int, str]]


class Rule(typing.NamedTuple):
    name: str
    summary: str
    check: typing.Callable
    bad: tuple[str, ...]
    good: tuple[str, ...]
    path: str


RULES: dict[str, Rule] = {}
REPOSITORY_RULES: dict[str, Rule] = {}


def rule(name, summary, bad=(), good=(), registry=RULES, path=SAMPLE):
    def register(check):
        registry[name] = Rule(name, summary, check, tuple(bad), tuple(good), path)

        return check

    return register


def mask(text):
    """The text with comments and literal contents blanked, and the comments as (line, text)."""
    code = []
    comments = []
    index = 0
    line = 1
    size = len(text)

    def blank(chunk):
        return "".join(character if character == "\n" else " " for character in chunk)

    while index < size:
        character = text[index]
        pair = text[index:index + 2]

        if pair == "//":
            end = text.find("\n", index)
            end = size if end < 0 else end
            comments.append((line, text[index:end]))
            code.append(blank(text[index:end]))
            index = end
        elif pair == "/*":
            end = text.find("*/", index + 2)
            end = size if end < 0 else end + 2
            comments.append((line, text[index:end]))
            code.append(blank(text[index:end]))
            line += text.count("\n", index, end)
            index = end
        elif character == '"' and (raw := re.search(r'R$', text[max(0, index - 1):index])):
            delimiter = text[index + 1:text.index("(", index)]
            end = text.index(")" + delimiter + '"', index) + len(delimiter) + 2
            code.append('"' + blank(text[index + 1:end - 1]) + '"')
            line += text.count("\n", index, end)
            index = end
        elif character == '"' or (character == "'" and not (index and text[index - 1].isalnum())):
            end = index + 1
            while end < size and text[end] != character and text[end] != "\n":
                end += 2 if text[end] == "\\" else 1
            end = min(end + 1, size)
            code.append(character + blank(text[index + 1:end - 1]) + character)
            index = end
        else:
            code.append(character)
            line += character == "\n"
            index += 1

    return "".join(code), comments


def read_source(path, text):
    code, comments = mask(text)

    return Source(path, text.split("\n"), code.split("\n"), comments)


def previous_code_line(source, index):
    index -= 1
    while index >= 0 and source.raw[index].strip() and not source.code[index].strip():
        index -= 1

    return index


def brackets(code):
    """Every (open line, open column, close line, close column, kind) of a matched (), [] or {}."""
    stack = []
    closers = {")": "(", "]": "[", "}": "{"}

    for line, text in enumerate(code):
        for column, character in enumerate(text):
            if character in "([{":
                stack.append((line, column, character))
            elif character in closers and stack and stack[-1][2] == closers[character]:
                yield (*stack.pop()[:2], line, column, closers[character])


@rule(
    "indent",
    "Indent with four spaces per level, never tabs, and leave no trailing whitespace.",
    bad=("void f() {\n  g();\n}", "void f() {\n\tg();\n}", "void f();  "),
    good=("void f() {\n    g();\n}",),
)
def indent(source):
    for index, text in enumerate(source.raw):
        leading = len(text) - len(text.lstrip(" "))
        if "\t" in text or leading % 4 or text != text.rstrip():
            yield index + 1, "four spaces per level, no tabs, no trailing whitespace"


@rule(
    "blank-lines",
    "Separate logical groups with a single empty line; never two.",
    bad=("int a;\n\n\nint b;",),
    good=("int a;\n\nint b;",),
)
def blank_lines(source):
    for index in range(1, len(source.raw) - 1):
        if not source.raw[index].strip() and not source.raw[index - 1].strip():
            yield index + 1, "one empty line separates groups, not two"


@rule(
    "return-spacing",
    "A return is preceded by an empty line unless it is the first statement of its block.",
    bad=("int f() {\n    g();\n    return 1;\n}",),
    good=("int f() {\n    g();\n\n    return 1;\n}", "int f() {\n    return 1;\n}", "int f(int x) {\n    switch (x) {\n    case 1:\n        return 2;\n    }\n}"),
)
def return_spacing(source):
    for index, text in enumerate(source.code):
        if re.match(r"\s*(co_)?return\b", text):
            before = previous_code_line(source, index)
            above = source.code[before].rstrip() if before >= 0 else ""
            if source.raw[index - 1].strip() and above and not above.endswith(("{", ":")):
                yield index + 1, "put an empty line before this return"


@rule(
    "brace-placement",
    "Opening braces stay on the line of what they open; a brace on its own line is a bare scope block.",
    bad=("void f()\n{\n}", "struct A\n{\n};"),
    good=("void f() {\n    {\n        const std::scoped_lock _{mutex};\n    }\n}", "const std::array rows{\n    Row{\n        .a = 1,\n    },\n    {\n        .a = 2,\n    },\n};"),
)
def brace_placement(source):
    for index, text in enumerate(source.code):
        if text.strip() == "{":
            before = previous_code_line(source, index)
            above = source.code[before].rstrip() if before >= 0 else ""
            if above and not above.endswith((";", "{", "}", ":", ",", "(", "=")):
                yield index + 1, "move this brace up to the line it opens"


@rule(
    "type-on-the-left",
    "Initialize with the type on the left (T x{};); auto is for types that come from the expression.",
    bad=("auto pen = ImVec2{1.0f, 2.0f};", "const auto options = SomeOptions{};"),
    good=("ImVec2 pen{1.0f, 2.0f};", "const auto total = first + second;", "auto rows = std::vector{1, 2} | to_rows;"),
)
def type_on_the_left(source):
    for index, text in enumerate(source.code):
        if re.search(r"\bauto\s+\w+\s*=\s*[A-Z][\w:]*(<[^;=]*>)?\{[^;]*\}\s*;", text):
            yield index + 1, "write the type on the left: T name{...};"


@rule(
    "leading-return-type",
    "Functions lead with their return type; a trailing one is for lambdas and for types that depend on the parameters.",
    bad=("auto f(int x) -> int {\n    return x;\n}",),
    good=("int f(int x) {\n    return x;\n}", "auto add(auto a, auto b) -> decltype(a + b) {\n    return a + b;\n}", "auto g = [](int x) -> int {\n    return x;\n};"),
)
def leading_return_type(source):
    joined = "\n".join(source.code)
    for match in re.finditer(r"\bauto\s+[\w:]+\s*\(([^;{}]*)\)\s*(?:const\s*)?(?:noexcept\s*)?->([^;{]*)", joined):
        if "decltype" not in match.group(2):
            yield joined.count("\n", 0, match.start()) + 1, "lead with the return type"


@rule(
    "designators",
    "A designated initializer list with more than one designator gets one per line, with a trailing comma.",
    bad=("const Options options{.something = 1uz, .another = 2uz};",),
    good=("const Options options{\n    .something = 1uz,\n    .another = 2uz,\n};", "const Options options{.something = 1uz};"),
)
def designators(source):
    for index, text in enumerate(source.code):
        if re.search(r"[{,]\s*\.\w+\s*=[^;]*,\s*\.\w+\s*=", text):
            yield index + 1, "one designator per line, each with a trailing comma"


@rule(
    "list-wrapping",
    "A parameter, argument or initializer list that does not fit on one line gets one element per line, with the closing bracket on its own line.",
    bad=("void f(int a,\n       int b);", "void f(\n    int a, int b,\n    int c\n);", "void f(\n    int a,\n    int b);"),
    good=("void f(\n    int a,\n    int b\n);", "run(first, [] {\n    work();\n});", "if (a\n    and b) {\n}", "void f(\n    std::array<int, 8>& digest,\n    int b\n);"),
)
def list_wrapping(source):
    code = source.code
    pairs = sorted(pair for pair in brackets(code) if pair[4] != "{" and pair[0] != pair[2])
    commas = {}

    stack = []
    closers = {")": "(", "]": "[", "}": "{"}
    for line, text in enumerate(code):
        for column, character in enumerate(text):
            before = text[column - 1] if column else " "
            after = text[column + 1] if column + 1 < len(text) else " "
            if character in "([{":
                stack.append([line, column, 0])
            elif character in closers and stack:
                stack.pop()
            elif character == "<" and stack and (before.isalnum() or before in "_:") and after not in " =<":
                stack[-1][2] += 1
            elif character == ">" and stack and stack[-1][2] and before != "-":
                stack[-1][2] -= 1
            elif character == "," and stack and not stack[-1][2]:
                commas.setdefault(tuple(stack[-1][:2]), []).append((line, text[column + 1:].strip() == ""))

    for open_line, open_column, close_line, close_column, _ in pairs:
        opened_at_end = code[open_line][open_column + 1:].strip() == ""
        closed_at_start = code[close_line][:close_column].strip() == ""
        own = commas.get((open_line, open_column), [])
        lines = [line for line, _ in own]

        if opened_at_end:
            if not closed_at_start:
                yield close_line + 1, "the closing bracket of a wrapped list goes on its own line"
            elif own and (not all(at_end for _, at_end in own) or len(set(lines)) != len(lines)):
                yield open_line + 1, "a wrapped list has one element per line"
        elif any(at_end for _, at_end in own):
            yield open_line + 1, "break after the opening bracket and give each element its own line"


@rule(
    "naming",
    "Types, concepts and template parameters are PascalCase; functions, variables, namespaces and enumerators are snake_case.",
    bad=("struct some_options {};", "namespace Tools {}", "template<typename value>\nvoid f();", "const auto someTotal = 1;", "enum class Fate {\n    Keep,\n};", "void doWork() {\n}"),
    good=("struct SomeOptions {};", "namespace tools {}", "template<typename Value, auto Install>\nvoid f();", "const auto some_total = 1;", "enum class Fate {\n    keep,\n    drop = 2,\n};", "struct Imports {\n    static HWND CreateWindowExA() {\n    }\n};", "struct [[nodiscard]] Row {\n    constexpr Row() {}\n    constexpr operator View() const {}\n};"),
)
def naming(source):
    joined = "\n".join(source.code)
    line_of = lambda position: joined.count("\n", 0, position) + 1
    type_attributes = r"(?:(?:alignas\([^)]*\)|\[\[[^\]]*\]\])\s*)*"
    types = set(re.findall(r"\b(?:struct|class|union)\s+" + type_attributes + r"([A-Za-z_]\w*)", joined))

    for match in re.finditer(r"\b(struct|class|union|concept|enum(?:\s+class)?)\s+" + type_attributes + r"([a-z_]\w*)\s*(?:final\s*)?[:{=;]", joined):
        if match.group(2) not in ("std", "glz") and not joined[match.end() - 1:match.end() + 1] == "::":
            yield line_of(match.start()), f"{match.group(2)} is a type: PascalCase"

    for match in re.finditer(r"\bnamespace\s+([\w:]*[A-Z][\w:]*)\s*\{", joined):
        yield line_of(match.start()), f"{match.group(1)} is a namespace: snake_case"

    for match in re.finditer(r"\btemplate\s*<", joined):
        depth = 1
        end = match.end()
        while end < len(joined) and depth:
            depth += {"<": 1, ">": -1}.get(joined[end], 0)
            end += 1
        parameters = re.split(r",(?![^<(]*[>)])", joined[match.end():end - 1])
        for parameter in parameters:
            declared = re.match(r"^\s*(?:typename|class|auto|[\w:]+(?:<.*>)?)\s*(?:\.\.\.)?\s*&?\s*([A-Za-z_]\w*)\s*(?:=.*)?$", parameter, re.S)
            if declared and declared.group(1)[0].islower() and declared.group(1) not in ("typename", "class", "auto"):
                yield line_of(match.start()), f"{declared.group(1)} is a template parameter: PascalCase"

    for match in re.finditer(r"\b(?:auto|bool|int|float|double|char|std::\w+(?:<[^;=(){}]*>)?)\s*(?:const\s*)?[&*]*\s+([a-z]+[A-Z]\w*)\s*(?:=|\{|;)", joined):
        yield line_of(match.start()), f"{match.group(1)} is a variable: snake_case"

    for match in re.finditer(r"\benum\s+(?:class\s+)?\w+[^;{]*\{([^}]*)\}", joined):
        for enumerator in re.finditer(r"(?:^|,|\{)\s*([A-Za-z_]\w*)\s*(?==|,|$)", match.group(1), re.M):
            if re.search(r"[A-Z]", enumerator.group(1)):
                yield line_of(match.start(1) + enumerator.start(1)), f"{enumerator.group(1)} is an enumerator: snake_case"

    imports = [(found.start(), brace_end(joined, found.end() - 1)) for found in re.finditer(r"\bstruct\s+Imports\s*\{", joined)]
    definition = r"^(?![ \t]*(?:struct|class|union|template|requires|using|if|for|while|switch)\b)[ \t]*(?:\[\[[^\]]*\]\][ \t]*)?(?:(?:static|constexpr|consteval|inline|virtual|explicit|friend)[ \t]+)*(?:[\w:<>,*&]+[ \t]+)+[*&]*([A-Za-z_]\w*)[ \t]*\((?!\*)[^;{}]*\)[^;{}]*\{"
    for match in re.finditer(definition, joined, re.M):
        name = match.group(1)
        if re.search(r"\boperator\s+$", joined[match.start():match.start(1)]):
            continue

        inside_imports = any(start < match.start() < end for start, end in imports)
        if re.search(r"[A-Z]", name) and name not in types and not inside_imports and not re.match(r"\s*(return|new|else|co_return)\b", match.group(0)):
            yield line_of(match.start(1)), f"{name} is a function: snake_case"


def brace_end(text, opening):
    depth = 0
    for position in range(opening, len(text)):
        depth += {"{": 1, "}": -1}.get(text[position], 0)
        if not depth:
            return position

    return len(text)


@rule(
    "modern-facilities",
    "Use the modern facility: using over typedef, concepts over enable_if, nullptr over NULL, lambdas over std::bind, std::ranges algorithms over iterator pairs, constants and reflection over macros.",
    bad=("typedef int Count;", "template<typename T, std::enable_if_t<true, int> = 0>\nvoid f();", "void* p = NULL;", "std::sort(values.begin(), values.end());", "#define COUNT 3", "auto g = std::bind(f, 1);"),
    good=("using Count = int;", "std::ranges::sort(values);", "lines.erase(lines.begin(), lines.end() - 3);", "#include <vector>", "#pragma once"),
)
def modern_facilities(source):
    patterns = {
        r"\btypedef\b": "using, not typedef",
        r"\benable_if(_t)?\b": "a concept or requires clause, not enable_if",
        r"\bNULL\b": "nullptr, not NULL",
        r"\bstd::bind\s*\(": "a lambda, not std::bind",
        r"\bstd::\w+\(\s*([\w.>-]+?)(?:\.|->)c?begin\(\)\s*,\s*\1(?:\.|->)c?end\(\)": "the std::ranges algorithm, not an iterator pair",
        r"^\s*#\s*define\b": "a constant, a function or reflection, not a macro",
    }
    for index, text in enumerate(source.code):
        for pattern, message in patterns.items():
            if re.search(pattern, text):
                yield index + 1, message


@rule(
    "source-location",
    "std::source_location is not passed along: the stack trace of a panic names the callers.",
    bad=("void f(std::source_location where = std::source_location::current());",),
    good=("void f();",),
)
def source_location(source):
    for index, text in enumerate(source.code):
        if "source_location" in text:
            yield index + 1, "do not thread std::source_location through callers"


@rule(
    "gui-backends",
    "The gui library reaches a graphics API only through gui::Backend: nothing in libs/gui outside backends/ and host/ includes a Direct3D, DXGI or imgui_impl header.",
    bad=("#include <d3d11.h>", "#include <imgui_impl_dx11.h>"),
    good=("#include <imgui.h>",),
)
def gui_backends(source):
    if source.path.startswith("libs/gui/") and not re.match(r"libs/gui/(backends|host)/", source.path):
        for index, text in enumerate(source.raw):
            if re.match(r"\s*#\s*include\s*[<\"](d3d|dxgi|imgui_impl_)", text):
                yield index + 1, "a graphics API header belongs to a backend under libs/gui/backends"


@rule(
    "crash-only",
    "This is crash-only software: an unexpected condition panics, it is not caught and recovered from.",
    bad=("void f() {\n    try {\n        g();\n    } catch (...) {\n    }\n}",),
    good=("void f() {\n    checked(g());\n}",),
)
def crash_only(source):
    for index, text in enumerate(source.code):
        if re.search(r"\b(try|catch)\b", text):
            yield index + 1, "do not catch: let it abort (panic, checked)"


@rule(
    "node-containers",
    "Prefer flat, fixed-capacity or directly indexed storage over node-based containers (std::unordered_*, std::list, std::forward_list, std::multimap, std::multiset).",
    bad=(
        "std::unordered_map<int, int> table{};",
        "std::unordered_set<int> seen{};",
        "std::unordered_multimap<int, int> table{};",
        "std::list<int> items{};",
        "std::forward_list<int> items{};",
        "std::multimap<int, int> table{};",
        "std::pmr::list<int> items{};",
    ),
    good=("std::array<int, 16> table{};", "std::inplace_vector<int, 16> items{};", "std::vector<int> values{};", "std::map<std::string, int, std::less<>> config{};"),
)
def node_containers(source):
    for index, text in enumerate(source.code):
        if found := re.search(r"\bstd::(?:pmr::)?(?:unordered_(?:multi)?(?:map|set)|multi(?:map|set)|(?:forward_)?list)\b", text):
            yield index + 1, f"{found.group(0)} allocates per node: use flat, fixed-capacity or directly indexed storage"


@rule(
    "raw-mutex",
    "Synchronization primitives live in libs/core: elsewhere keep state single-threaded, cross threads with scheduler::Queue, Mailbox, config::Live or std::atomic, or wrap genuinely shared mutable state coarsely in Guarded<T>.",
    bad=("std::mutex mutex{};", "std::shared_mutex lock{};", "std::shared_timed_mutex lock{};", "std::recursive_mutex guard{};"),
    good=("Guarded<State> shared{};", "std::atomic<bool> ready{false};", "const std::scoped_lock _{keys::bindings_lock};"),
)
def raw_mutex(source):
    if not source.path.startswith("libs/core/"):
        for index, text in enumerate(source.code):
            if found := re.search(r"\bstd::(?:(?:shared|recursive)_)?(?:timed_)?mutex\b", text):
                yield index + 1, f"do not add {found.group(0)} outside libs/core: own state on one thread, use scheduler::Queue/Mailbox/atomic, or wrap shared state in Guarded<T>"


@rule(
    "pack-tests",
    "Test one value against several with one_of(value, candidates...) and flags with any_set, not chains of ==.",
    bad=("if (state == ready || state == firing) {\n}", "if (a.kind == Kind::one or a.kind == Kind::two) {\n}"),
    good=("if (one_of(state, ready, firing)) {\n}", "if (a == 1 or b == 1) {\n}"),
)
def pack_tests(source):
    for index, text in enumerate(source.code):
        if re.search(r"(?<![\w.>])([\w.:>\-\[\]()*]+?)\s*==\s*[\w:.]+\s*(?:\|\||\bor\b)\s*\1\s*==", text):
            yield index + 1, "use one_of(value, candidates...)"


@rule(
    "settings-view",
    "settings<Parts...>() and view<Parts...>() own their snapshot: bind it whole (const auto& [part] = settings<Part>();) or use * and -> within one full-expression; a reference into it dangles.",
    bad=("const auto& self = *settings<Settings::Self>();", "const auto& name = settings<Settings::Self>()->name;", "auto* self = &*settings<Settings::Self>();", "const auto& style = *live.view<Style>();"),
    good=("const auto& [self] = settings<Settings::Self>();", "const auto pad = settings<Game::Dvars>()->pad_packets;", "return *settings<Settings::Killstreaks>();", "const auto& [style] = live.view<Style>();"),
)
def settings_view(source):
    for index, text in enumerate(source.code):
        if re.search(r"[&*]\s*\w+\s*=\s*&?\s*\*?\s*(?:[\w.]|->)*\b(?:settings|view)<.*>\(\)\s*(->|;)", text) and not re.search(r"&\s*\[", text):
            yield index + 1, "this reference outlives the settings view it points into"


COMMENT_PATTERNS = {
    r"^(//+|/\*+)\s*([-=*#~_]{3,}|(step|phase|part)\s+\d|region\b|endregion\b)": "no section headers or banners",
    r"^(///|//!|/\*\*)|[@\\](param|return|returns|brief)\b": "no docstring headers",
    r"\b(changed|updated|refactored|switched|renamed|rewrote|rewritten|fixed)\s+(to|from|so|because|this|it)\b|\bnow\s+(uses?|calls?|returns?|handles?)\b|\bno longer\b|\bpreviously\b|\bthis is safe because\b|\b(TODO|FIXME|XXX|HACK)\b": "no narration of the edit: say it in the commit message",
}


@rule(
    "comments",
    "The default is no comment. One is justified only by what the code cannot say: an external constraint, a deliberate deviation, or a reference that saves a research session. Never banners, docstrings or narration of an edit.",
    bad=("// --- setup ---\nint a;", "/// Returns the total.\nint total();", "// Step 3: cleanup\nint a;", "int a; // changed to fix the overflow", "int a; // now uses the cache", "// TODO: handle akimbo\nint a;"),
    good=("// PM_Weapon lerps the ADS fraction before its state machine fires.\nint a;",),
)
def comments(source):
    for line, text in source.comments:
        for pattern, message in COMMENT_PATTERNS.items():
            if re.search(pattern, text.strip(), re.I):
                yield line, message


@rule(
    "mod-layers",
    "A mod's layers point one way: src/game is the game alone and includes neither the settings nor a component, and src/settings.hpp includes no component.",
    bad=('#include "components/menu.hpp"', '#include "settings.hpp"'),
    good=('#include "game/structs/shared.hpp"',),
    path="games/sample/src/game/sample.hpp",
)
def mod_layers(source):
    above = {"game": r"(components/|settings\.hpp)", "settings.hpp": r"components/"}
    layer = re.match(r"games/[^/]+/src/(game(?=/)|settings\.hpp$)", source.path)
    if layer:
        for index, text in enumerate(source.raw):
            if re.match(rf'\s*#\s*include\s*"{above[layer.group(1)]}', text):
                yield index + 1, "a layer includes nothing above it: game, then settings.hpp, then components"


@rule(
    "allowances",
    "A file that has to break a rule says which one and why in a comment, // allow <rule>: <reason>, and the rule is not checked in that file.",
    bad=("// allow crashing: it is fine\nint a;", "// allow crash-only:\nint a;"),
    good=("// allow crash-only: the script compiler reports a bad script by throwing\nint a;",),
)
def allowances(source):
    for line, text in source.comments:
        if found := ALLOWANCE.match(text):
            if found.group(1) not in RULES:
                yield line, f"{found.group(1)} is not a rule"
            elif not found.group(2).strip():
                yield line, "say why the rule does not hold here"


def cpp_findings(path, text):
    source = read_source(path, text)
    allowed = {found.group(1) for _, comment in source.comments if (found := ALLOWANCE.match(comment))} - {"allowances"}
    for checked in RULES.values():
        if checked.name not in allowed:
            for line, message in checked.check(source):
                yield Finding(path, line, checked.name, message)


def git(*arguments):
    return subprocess.run(["git", *arguments], cwd=ROOT, capture_output=True, text=True, encoding="utf-8", errors="replace", check=True).stdout


def tracked(*patterns):
    listed = git("ls-files", "-z", "--cached", "--others", "--exclude-standard", "--", *patterns).split("\0")

    return sorted({name for name in listed if name and (ROOT / name).is_file()})


def identity_patterns(environment):
    words = {environment.get(name, "") for name in ("USERNAME", "USER", "LOGNAME", "COMPUTERNAME", "HOSTNAME", "USERDOMAIN")}
    home = environment.get("USERPROFILE") or environment.get("HOME") or ""
    words.add(pathlib.PurePath(home.replace("\\", "/")).name)
    named = [rf"(?<![\w$]){re.escape(word)}(?![\w$])" for word in words if len(word) >= 3 and not environment.get("CI")]

    folders = [
        r"[A-Za-z]:[\\/]+(?:Users|Documents and Settings)[\\/]+\w",
        r"(?<![\w.])/(?:home|Users)/\w",
        *named,
    ]
    network = [
        r"\\\\[\w.-]+\\[\w$.-]+\\",
        r"(?<![\w.])(?:192\.168|10\.\d{1,3}|172\.(?:1[6-9]|2\d|3[01]))\.\d{1,3}\.\d{1,3}(?![\w.])",
        r"(?<![\w:-])(?:[0-9A-Fa-f]{2}[:-]){5}[0-9A-Fa-f]{2}(?![\w:-])",
    ]

    return re.compile("|".join(folders)), re.compile("|".join(folders + network))


@rule(
    "machine-identity",
    "Nothing that identifies a machine goes into the repository: no user folders, user or host names, or network addresses (the game's own strings in a dump aside). Refer to things by repo-relative path or by role (the game folder).",
    bad=("C:\\Users\\someone\\game", "/home/someone/game", "the server at 192.168.1.20", "\\\\nas\\share\\dump"),
    good=("the game folder", "build/bin/iw6/crystal.exe", "version 10.0.26300", "0x140000000"),
    registry=REPOSITORY_RULES,
)
def machine_identity(files, environment=os.environ):
    in_dumps, elsewhere = identity_patterns(environment)
    for path, text in files:
        if path == "tools/lint.py":
            continue
        pattern = in_dumps if path.startswith("re_reference/") and not path.endswith(".md") else elsewhere
        for index, line in enumerate(text.split("\n")):
            if found := pattern.search(line):
                yield Finding(path, index + 1, "machine-identity", f"{found.group(0)!r} identifies a machine or its user")


def markdown_targets(text):
    for match in re.finditer(r"\]\(([^)#\s]+)(?:#[^)]*)?\)", text):
        if "://" not in match.group(1):
            yield text.count("\n", 0, match.start()) + 1, match.group(1), True
    for match in re.finditer(r"`((?:libs|games|tools|docs|cmake|re_reference)/[\w./-]+)`", text):
        yield text.count("\n", 0, match.start()) + 1, match.group(1), False


@rule(
    "doc-paths",
    "Every link and repository path a document names exists.",
    registry=REPOSITORY_RULES,
)
def doc_paths(files):
    for path, text in files:
        if path.endswith(".md"):
            for line, target, relative in markdown_targets(text):
                base = (ROOT / path).parent if relative else ROOT
                if not (base / target).exists() and not list(base.glob(target + "*")):
                    yield Finding(path, line, "doc-paths", f"{target} does not exist")


def squash(name):
    return name.replace("_", "").lower()


def game_symbols(header):
    """name -> (address, is a function) for every Symbol declared with one address."""
    declared = r"Symbol<((?:[^{};]|\n)*?)>\s*(\w+)\s*\{\s*(0x[0-9A-Fa-f]+)\s*\}"

    return {name: (int(address, 16), "(" in target) for target, name, address in re.findall(declared, header)}


def games():
    """game -> (its header of game symbols, its reference dump), for every game that has both"""
    names = sorted(path.name for path in (ROOT / "games").iterdir() if (path / GAME_HEADER).is_file())
    dumps = {name: ROOT / "re_reference" / name / "ship" for name in names}

    return {name: (f"games/{name}/{GAME_HEADER}", dump) for name, dump in dumps.items() if (dump / "func_index.txt").is_file()}


def dump_index(dump):
    """(start, end, kind, name) of every function chunk in a dump's func_index.txt, whose lines are <line>:; FUNC|TAIL <start> <end> <name>."""
    with open(dump / "func_index.txt", encoding="utf-8") as file:
        rows = [line.rstrip("\n").split(":", 1)[1].split(" ", 4) for line in file]

    return sorted((int(start, 16), int(end, 16), kind, name) for _, kind, start, end, name in rows)


@rule(
    "game-symbols",
    "A Symbol of function type in a game's src/game/game.hpp is the entry of a function in that game's ship dump, and a Symbol of data is not code.",
    registry=REPOSITORY_RULES,
)
def game_symbol_addresses(files):
    texts = dict(files)

    for game, (path, dump) in games().items():
        if path in texts:
            text = texts[path]
            index = dump_index(dump)
            starts = [row[0] for row in index]
            functions = {start for start, _, kind, _ in index if kind == "FUNC"}

            for name, (address, is_function) in game_symbols(text).items():
                line = text.count("\n", 0, text.index(name + "{")) + 1 if name + "{" in text else 1
                row = index[max(bisect.bisect_right(starts, address) - 1, 0)]
                in_code = row[2] in ("FUNC", "TAIL") and row[0] <= address < row[1]
                if is_function and address not in functions:
                    yield Finding(path, line, "game-symbols", f"{name}: {address:#x} is not the entry of a function in {game}/ship (python tools/asm_slice.py {game} -l {address:X})")
                elif not is_function and in_code:
                    yield Finding(path, line, "game-symbols", f"{name}: {address:#x} is data in game.hpp but lies in the function {row[3]}")


@rule(
    "doc-addresses",
    "A function a document under games/<game> gives an entry address for has that address in the game's src/game/game.hpp.",
    registry=REPOSITORY_RULES,
)
def doc_addresses(files):
    texts = dict(files)
    pair = r"`([A-Za-z_]\w*)`\s*\(`(0x[0-9A-Fa-f]{9})`"

    for game, (header, dump) in games().items():
        symbols = {squash(name): (name, address) for name, (address, _) in game_symbols(texts.get(header, "")).items()}
        entries = {start: name for start, _, kind, name in dump_index(dump) if kind == "FUNC"}

        for path, text in files:
            if path.endswith(".md") and path.startswith(f"games/{game}/"):
                for match in re.finditer(pair, text):
                    known = symbols.get(squash(match.group(1)))
                    if known and known[1] != int(match.group(2), 16) and int(match.group(2), 16) in entries:
                        line = text.count("\n", 0, match.start()) + 1
                        yield Finding(path, line, "doc-addresses", f"{match.group(1)} is {match.group(2)} here and {known[1]:#x} as {known[0]} in {header}")


MEMBER_ASSIGNMENT = re.compile(r"^\s*[\w.>\-\[\]():*]*?(?:\.|->)(\w+)\s*=\s*([^=].*);\s*$")
REPEATED_GROUP = 3


def assignment_groups(code):
    """Every window of REPEATED_GROUP consecutive member assignments as (line, the members and values assigned)."""
    run = []
    for index, text in enumerate([*code, ""]):
        if found := MEMBER_ASSIGNMENT.match(text):
            run.append((index + 1, (found.group(1), re.sub(r"\w+::|\s+", "", found.group(2)))))
        else:
            for start in range(len(run) - REPEATED_GROUP + 1):
                window = run[start:start + REPEATED_GROUP]
                yield window[0][0], tuple(assigned for _, assigned in window)
            run = []


@rule(
    "repeated-assignments",
    "Three or more member assignments that already exist elsewhere are one function, shared by both places.",
    bad=("void a(Hand& hand) {\n    hand.state = State::ready;\n    hand.time = 0;\n    hand.delay = 0;\n}\n\nvoid b(Hand& other) {\n    other.state = ready;\n    other.time = 0;\n    other.delay = 0;\n}",),
    good=("void ready(Hand& hand) {\n    hand.state = State::ready;\n    hand.time = 0;\n    hand.delay = 0;\n}\n\nvoid b(Hand& other) {\n    ready(other);\n}",),
    registry=REPOSITORY_RULES,
)
def repeated_assignments(files):
    first = {}
    for path, text in files:
        if SOURCE.match(path):
            for line, group in assignment_groups(read_source(path, text).code):
                seen = first.setdefault(group, (path, line))
                if seen != (path, line) and (seen[0] != path or line - seen[1] >= REPEATED_GROUP):
                    members = ", ".join(member for member, _ in group)
                    yield Finding(path, line, "repeated-assignments", f"{members} are assigned the same way at {seen[0]}:{seen[1]}: share one function")


@rule(
    "module-tests",
    "Every library and mod (a folder whose CMakeLists.txt calls crystal_library or crystal_mod, or makes a crystal:: target by hand) has tests of its own in its tests folder; libs/testing is what runs them.",
    registry=REPOSITORY_RULES,
)
def module_tests(files):
    names = [path for path, _ in files]
    built = r"^\s*(crystal_(library|mod)\(|add_library\(crystal::)"
    modules = sorted(path.rsplit("/", 1)[0] for path, text in files if re.fullmatch(r"(libs|games)/.+/CMakeLists\.txt", path) and re.search(built, text, re.M))
    for module in modules:
        if module != "libs/testing" and not any(re.fullmatch(rf"{re.escape(module)}/tests/[^/]+\.cpp", name) for name in names):
            yield Finding(f"{module}/CMakeLists.txt", 1, "module-tests", "no tests/*.cpp: add a suite (crystal_tests builds a library's, crystal_mod a mod's)")


@rule(
    "one-branch",
    "One agent or human works here at a time: no branches besides main and no extra worktrees.",
    registry=REPOSITORY_RULES,
)
def one_branch(files):
    branches = [name for name in git("branch", "--format=%(refname:short)").split("\n") if name and not name.startswith("(")]
    worktrees = [line for line in git("worktree", "list", "--porcelain").split("\n") if line.startswith("worktree ")]
    for name in branches:
        if name != "main":
            yield Finding(".", 1, "one-branch", f"branch {name}: work on main")
    for extra in worktrees[1:]:
        yield Finding(".", 1, "one-branch", f"{extra}: work in the one checkout")


def read(path):
    try:
        return (ROOT / path).read_text(encoding="utf-8")
    except (UnicodeDecodeError, FileNotFoundError):
        return None


def lint(paths):
    names = [name for name in tracked(*paths) if pathlib.PurePath(name).suffix in TEXT_SUFFIXES]
    files = [(name, text) for name in names if (text := read(name)) is not None]
    findings = []

    for path, text in files:
        if SOURCE.match(path):
            findings.extend(cpp_findings(path, text))
    for checked in REPOSITORY_RULES.values():
        findings.extend(checked.check(files))

    return sorted(set(findings))


def self_test():
    failures = []
    for checked in RULES.values():
        for sample, expected in [(text, True) for text in checked.bad] + [(text, False) for text in checked.good]:
            found = any(True for _ in checked.check(read_source(checked.path, sample)))
            if found != expected:
                failures.append(f"{checked.name}: {'missed' if expected else 'flagged'} {sample!r}")
    for sample, expected in [(text, True) for text in REPOSITORY_RULES["machine-identity"].bad] + [(text, False) for text in REPOSITORY_RULES["machine-identity"].good]:
        if bool(list(machine_identity([("sample.md", sample)], {}))) != expected:
            failures.append(f"machine-identity: {'missed' if expected else 'flagged'} {sample!r}")
    repeated = REPOSITORY_RULES["repeated-assignments"]
    for sample, expected in [(text, True) for text in repeated.bad] + [(text, False) for text in repeated.good]:
        if bool(list(repeated_assignments([("libs/sample.cpp", sample)]))) != expected:
            failures.append(f"repeated-assignments: {'missed' if expected else 'flagged'} {sample!r}")
    if not list(machine_identity([("sample.md", "built by someone-pc")], {"COMPUTERNAME": "someone-pc"})):
        failures.append("machine-identity: missed the host name")
    allowed = "// allow crash-only: the library reports by throwing\n" + RULES["crash-only"].bad[0]
    if any(found.rule == "crash-only" for found in cpp_findings(SAMPLE, allowed)):
        failures.append("allowances: crash-only was checked in a file that allows it")
    untested = [
        ("libs/sample/CMakeLists.txt", "crystal_library(sample)\n"),
        ("libs/sample/nested/CMakeLists.txt", "crystal_library(\n    nested\n)\n"),
        ("libs/sample/tests/sample.cpp", ""),
        ("libs/made/CMakeLists.txt", "add_library(crystal_made INTERFACE)\nadd_library(crystal::made ALIAS crystal_made)\n"),
    ]
    if [found.path for found in module_tests(untested)] != ["libs/made/CMakeLists.txt", "libs/sample/nested/CMakeLists.txt"]:
        failures.append("module-tests: a nested library and one made by hand need tests of their own, and only they lacked them")
    if not any(found.rule == "mod-layers" for found in cpp_findings("games/sample/src/settings.hpp", '#include "components/menu.hpp"\n')):
        failures.append("mod-layers: the settings included a component and it passed")
    if any(found.rule == "mod-layers" for found in cpp_findings("games/sample/src/components/sample.cpp", '#include "settings.hpp"\n')):
        failures.append("mod-layers: a component may include the settings")
    if any(found.rule == "raw-mutex" for found in cpp_findings("libs/core/include/core/sample.hpp", "std::mutex mutex{};\n")):
        failures.append("raw-mutex: libs/core may implement primitives with std::mutex")

    return failures


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("paths", nargs="*", help="limit the check to these tracked paths")
    parser.add_argument("--rules", action="store_true", help="print every rule with an example of what it rejects and accepts")
    parser.add_argument("--self-test", action="store_true", help="check that every rule rejects and accepts its own examples")
    arguments = parser.parse_args()

    if arguments.rules:
        for checked in (*RULES.values(), *REPOSITORY_RULES.values()):
            print(f"{checked.name}: {checked.summary}")
            for label, samples in (("no", checked.bad), ("yes", checked.good)):
                for sample in samples[:1]:
                    print("".join(f"    {label:>3} | {line}\n" for line in sample.split("\n")), end="")
            print()

        return 0

    if arguments.self_test:
        failures = self_test()
        print("\n".join(failures) if failures else f"{len(RULES) + len(REPOSITORY_RULES)} rules hold on their examples")

        return 1 if failures else 0

    findings = lint(arguments.paths)
    for found in findings:
        summary = (RULES | REPOSITORY_RULES)[found.rule].summary
        print(f"{found.path}:{found.line}: [{found.rule}] {found.message}\n    rule: {summary}")
    if findings:
        print(f"\n{len(findings)} findings. python tools/lint.py --rules shows every rule with examples.")

    return 1 if findings else 0


if __name__ == "__main__":
    sys.exit(main())
