// amalgamator_stl_single_include.cpp
// Standalone amalgamator implemented with the C++ STL.
// Ensures each file is inlined only once by tracking canonical paths.

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <optional>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

// ----------------------------- Utilities -----------------------------------

static std::string readFileToString(const fs::path& p)
{
    std::ifstream in(p, std::ios::binary);
    if (!in) return {};
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

static bool writeFileAtomic(const fs::path& target, const std::string& content)
{
    try
    {
        fs::path tmp = target;
        tmp += ".tmp";
        {
            std::ofstream out(tmp, std::ios::binary);
            if (!out) return false;
            out << content;
        }
        fs::rename(tmp, target);
        return true;
    }
    catch (...)
    {
        return false;
    }
}

static std::vector<std::string> splitLines(const std::string& s)
{
    std::vector<std::string> lines;
    std::string line;
    std::istringstream in(s);
    while (std::getline(in, line))
        lines.push_back(line);
    return lines;
}

static inline std::string trimStart(const std::string& s)
{
    size_t i = 0;
    while (i < s.size() && std::isspace(static_cast<unsigned char>(s[i]))) ++i;
    return s.substr(i);
}

static inline std::string trimEnd(const std::string& s)
{
    if (s.empty()) return s;
    size_t i = s.size();
    while (i > 0 && std::isspace(static_cast<unsigned char>(s[i-1]))) --i;
    return s.substr(0, i);
}

static inline std::string trim(const std::string& s) { return trimEnd(trimStart(s)); }

static inline std::string removeChars(const std::string& s, const std::string& chars)
{
    std::string out;
    out.reserve(s.size());
    for (char c : s)
        if (chars.find(c) == std::string::npos)
            out.push_back(c);
    return out;
}

static std::string toLower(const std::string& s)
{
    std::string r = s;
    std::transform(r.begin(), r.end(), r.begin(), [](unsigned char c){ return std::tolower(c); });
    return r;
}

static std::regex wildcardToRegex(const std::string& wildcard)
{
    std::string pattern;
    bool first = true;
    std::string token;
    for (size_t i = 0; i <= wildcard.size(); ++i)
    {
        if (i == wildcard.size() || wildcard[i] == ';' || wildcard[i] == ',')
        {
            token = trim(token);
            if (!token.empty())
            {
                std::string p;
                for (char c : token)
                {
                    if (c == '*') p += ".*";
                    else if (c == '?') p += ".";
                    else if (std::string(".^$+()[]{}|\\").find(c) != std::string::npos)
                    {
                        p += '\\';
                        p += c;
                    }
                    else p += c;
                }
                if (!first) pattern += "|";
                pattern += "(" + p + ")";
                first = false;
            }
            token.clear();
        }
        else token.push_back(wildcard[i]);
    }
    if (pattern.empty()) pattern = ".*";
    return std::regex(pattern, std::regex::icase);
}

static bool matchesWildcardRegex(const std::regex& rx, const std::string& filename)
{
    return std::regex_match(filename, rx);
}

static uint64_t calculateStreamHashCode(std::istream& in)
{
    const size_t bufferSize = 4096;
    std::vector<uint8_t> buffer(bufferSize);
    uint64_t t = 0;
    while (in)
    {
        in.read(reinterpret_cast<char*>(buffer.data()), bufferSize);
        std::streamsize num = in.gcount();
        if (num <= 0) break;
        for (std::streamsize i = 0; i < num; ++i)
            t = t * 65599 + buffer[i];
    }
    return t;
}

static uint64_t calculateFileHashCode(const fs::path& p)
{
    std::ifstream in(p, std::ios::binary);
    if (!in) return 0;
    return calculateStreamHashCode(in);
}

// Normalize path to canonical string; fall back to absolute if canonical fails.
static std::string canonicalString(const fs::path& p)
{
    try
    {
        return fs::canonical(p).string();
    }
    catch (...)
    {
        try { return fs::absolute(p).lexically_normal().string(); }
        catch (...) { return p.string(); }
    }
}

// ----------------------------- Amalgamator ---------------------------------

class Amalgamator
{
public:
    explicit Amalgamator(std::string toolName)
        : m_name(std::move(toolName)),
          m_verbose(false),
          m_checkSystemIncludes(false),
          m_wildcardsPattern(wildcardToRegex("*.cpp;*.c;*.h;*.mm;*.m"))
    {}

    const std::string& name() const { return m_name; }

    void setCheckSystemIncludes(bool v) { m_checkSystemIncludes = v; }
    void setWildcards(const std::string& wildcards)
    {
        m_wildcards = wildcards;
        m_wildcardsPattern = wildcardToRegex(wildcards);
    }
    void setTemplate(const std::string& fileName) { m_templateFile = fs::current_path() / fileName; }
    void setTarget(const std::string& fileName) { m_targetFile = fs::current_path() / fileName; }
    void setVerbose() { m_verbose = true; }
    void addDirectoryToSearch(const std::string& dir) { m_directoriesToSearch.insert(fs::path(dir)); }
    void addPreventReinclude(const std::string& id) { m_preventReincludes.insert(id); }
    void addForceReinclude(const std::string& id) { m_forceReincludes.insert(id); }
    void addDefine(const std::string& name, const std::string& value) { m_macrosDefined[name] = value; }

    bool process()
    {
        if (!fs::exists(m_templateFile) || !fs::is_regular_file(m_templateFile))
        {
            std::cout << name() << " The template file doesn't exist!\n\n";
            return true;
        }

        std::cout << "  Building: " << m_targetFile << "...\n";

        std::string outContent;
        if (!parseFile(m_targetFile.parent_path(),
                       m_targetFile,
                       outContent,
                       m_templateFile,
                       m_alreadyIncludedFiles,
                       m_includesToIgnore,
                       m_wildcards,
                       0,
                       false))
        {
            return true;
        }

        uint64_t oldHash = 0;
        if (fs::exists(m_targetFile))
            oldHash = calculateFileHashCode(m_targetFile);

        fs::path tmp = m_targetFile;
        tmp += ".tmp";
        if (!writeFileAtomic(tmp, outContent))
        {
            std::cout << "  \n!! ERROR - couldn't write to the target file: " << tmp << "\n\n";
            return true;
        }

        uint64_t newHash = calculateFileHashCode(tmp);
        if (oldHash == newHash)
        {
            std::cout << "   -- No need to write - new file is identical\n";
            fs::remove(tmp);
            return false;
        }

        try
        {
            fs::rename(tmp, m_targetFile);
        }
        catch (...)
        {
            std::cout << "  \n!! ERROR - couldn't write to the target file: " << m_targetFile << "\n\n";
            return true;
        }

        return false;
    }

private:
    struct ParsedInclude
    {
        bool isIncludeLine = false;
        bool preventReinclude = false;
        bool forceReinclude = false;
        std::string lineUpToEndOfInclude;
        std::string lineAfterInclude;
        std::string filename;
    };

    ParsedInclude parseInclude(const std::string& line, const std::string& trimmed)
    {
        ParsedInclude p;
        if (trimmed.empty()) return p;
        if (trimmed[0] != '#') return p;

        std::string removed = removeChars(trimmed, " \t");
        if (removed.rfind("#include\"", 0) == 0)
        {
            auto first = line.find('"');
            auto last = line.find('"', first + 1);
            if (first != std::string::npos && last != std::string::npos && last > first)
            {
                p.isIncludeLine = true;
                p.filename = line.substr(first + 1, last - first - 1);
                p.lineUpToEndOfInclude = line.substr(0, last + 1);
                p.lineAfterInclude = (last + 1 < line.size()) ? line.substr(last + 1) : std::string{};
            }
        }
        else if (removed.rfind("#include<", 0) == 0 && m_checkSystemIncludes)
        {
            auto first = line.find('<');
            auto last = line.find('>', first + 1);
            if (first != std::string::npos && last != std::string::npos && last > first)
            {
                p.isIncludeLine = true;
                p.filename = line.substr(first + 1, last - first - 1);
                p.lineUpToEndOfInclude = line.substr(0, last + 1);
                p.lineAfterInclude = (last + 1 < line.size()) ? line.substr(last + 1) : std::string{};
            }
        }
        else if (removed.rfind("#include", 0) == 0)
        {
            std::string name = trim(line.substr(line.find("#include") + 8));
            auto it = m_macrosDefined.find(name);
            if (it != m_macrosDefined.end())
            {
                std::string value = it->second;
                if (!value.empty() && value.front() == '"' && value.back() == '"')
                {
                    p.isIncludeLine = true;
                    p.filename = value.substr(1, value.size() - 2);
                    p.lineUpToEndOfInclude = line;
                    p.lineAfterInclude = std::string{};
                }
                else if (!value.empty() && value.front() == '<' && value.back() == '>' && m_checkSystemIncludes)
                {
                    p.isIncludeLine = true;
                    p.filename = value.substr(1, value.size() - 2);
                    p.lineUpToEndOfInclude = line;
                    p.lineAfterInclude = std::string{};
                }
            }
            p.preventReinclude = p.isIncludeLine && (m_preventReincludes.count(name) > 0);
            p.forceReinclude = p.isIncludeLine && (m_forceReincludes.count(name) > 0);
        }

        return p;
    }

    static bool canFileBeReincluded(const fs::path& f)
    {
        std::string content = readFileToString(f);
        if (content.empty()) return true;

        size_t pos = 0;
        while (pos < content.size())
        {
            while (pos < content.size() && std::isspace(static_cast<unsigned char>(content[pos]))) ++pos;
            if (pos + 1 < content.size() && content[pos] == '/' && content[pos+1] == '/')
            {
                pos = content.find('\n', pos);
                if (pos == std::string::npos) return true;
                ++pos;
                continue;
            }
            else if (pos + 1 < content.size() && content[pos] == '/' && content[pos+1] == '*')
            {
                pos = content.find("*/", pos+2);
                if (pos == std::string::npos) return true;
                pos += 2;
                continue;
            }
            break;
        }

        std::vector<std::string> lines;
        std::istringstream in(content.substr(pos));
        std::string line;
        while (std::getline(in, line) && lines.size() < 2)
        {
            std::string t = trim(removeChars(line, "\r\n"));
            if (!t.empty()) lines.push_back(removeChars(t, " \t"));
        }

        if (lines.size() < 2) return true;
        auto replaceFirst = [](std::string s, const std::string& a, const std::string& b){
            size_t p = s.find(a);
            if (p != std::string::npos) s.replace(p, a.size(), b);
            return s;
        };
        if (replaceFirst(lines[0], "#ifndef", "#define") == lines[1]) return false;
        return true;
    }

    fs::path findInclude(const fs::path& siblingFile, const std::string& filename)
    {
        fs::path candidate = siblingFile.parent_path() / filename;
        if (fs::exists(candidate) && fs::is_regular_file(candidate)) return candidate;
        for (const auto& d : m_directoriesToSearch)
        {
            fs::path c = d / filename;
            if (fs::exists(c) && fs::is_regular_file(c)) return c;
        }
        return {};
    }

    bool parseFile(const fs::path& rootFolder,
                   const fs::path& newTargetFile,
                   std::string& destContent,
                   const fs::path& file,
                   std::set<std::string>& alreadyIncludedFiles,
                   const std::set<std::string>& includesToIgnore,
                   const std::string& wildcards,
                   int level,
                   bool stripCommentBlocks)
    {
        if (!fs::exists(file) || !fs::is_regular_file(file))
        {
            std::cout << "  !! ERROR - file doesn't exist: " << file << "\n";
            return false;
        }

        std::string fileText = readFileToString(file);
        auto lines = splitLines(fileText);
        if (lines.empty())
        {
            std::cout << "  !! ERROR - input file was empty: " << file << "\n";
            return false;
        }

        if (m_verbose)
        {
            if (level == 0) std::cout << "  Processing \"" << file.filename().string() << "\"\n";
            else std::cout << "  Inlining " << std::string(level - 1, ' ') << "\"" << file.filename().string() << "\"\n";
        }

        bool lastLineWasBlank = true;
        std::regex wildcardRx = m_wildcardsPattern;

        for (size_t i = 0; i < lines.size(); ++i)
        {
            std::string line = lines[i];
            std::string trimmed = trimStart(line);

            if ((level != 0) && trimmed.rfind("//================================================================", 0) == 0)
                line.clear();

            ParsedInclude parsed = parseInclude(line, trimmed);

            if (parsed.isIncludeLine)
            {
                fs::path targetFile = findInclude(file, parsed.filename);
                if (!targetFile.empty() && fs::exists(targetFile))
                {
                    // Normalize to canonical path for inclusion tracking
                    std::string canonicalTarget = canonicalString(targetFile);

                    std::string filenameForMatch = parsed.filename;
                    std::replace(filenameForMatch.begin(), filenameForMatch.end(), '\\', '/');

                    bool matchesWildcard = matchesWildcardRegex(wildcardRx, filenameForMatch);
                    bool ignoredByName = includesToIgnore.find(targetFile.filename().string()) != includesToIgnore.end();

                    if (matchesWildcard && !ignoredByName)
                    {
                        // Decide whether to inline: check canonical path against alreadyIncludedFiles
                        bool alreadyIncluded = (alreadyIncludedFiles.find(canonicalTarget) != alreadyIncludedFiles.end());
                        bool hasForce = parsed.forceReinclude || (m_forceReincludes.count(parsed.filename) > 0) || (m_forceReincludes.count(targetFile.filename().string()) > 0);
                        bool hasPrevent = parsed.preventReinclude || (m_preventReincludes.count(parsed.filename) > 0) || (m_preventReincludes.count(targetFile.filename().string()) > 0);

                        // If prevent flag present, mark as included so future includes are skipped
                        if (hasPrevent)
                            alreadyIncludedFiles.insert(canonicalTarget);

                        // If already included and not forced, skip inlining
                        if (alreadyIncluded && !hasForce)
                        {
                            line.clear();
                        }
                        else
                        {
                            // If not forced, and file has include guards, mark as included to prevent reinclusion
                            if (!hasForce)
                            {
                                if (!hasPrevent && !canFileBeReincluded(targetFile))
                                    alreadyIncludedFiles.insert(canonicalTarget);
                                else if (hasPrevent)
                                    alreadyIncludedFiles.insert(canonicalTarget);
                                else
                                    alreadyIncludedFiles.insert(canonicalTarget);
                            }

                            destContent += "\n/*** Start of inlined file: " + targetFile.filename().string() + " ***/\n\n";

                            if (!parseFile(rootFolder, newTargetFile, destContent, targetFile, alreadyIncludedFiles, includesToIgnore, wildcards, level + 1, stripCommentBlocks))
                                return false;

                            destContent += "/*** End of inlined file: " + targetFile.filename().string() + " ***/\n\n";

                            line.clear();
                        }
                    }
                    else
                    {
                        // rewrite include to relative path from newTargetFile parent
                        fs::path rel;
                        try { rel = fs::relative(targetFile, newTargetFile.parent_path()); }
                        catch (...) { rel = targetFile; }
                        std::string rels = rel.generic_string();
                        std::string upTo = parsed.lineUpToEndOfInclude;
                        auto firstQuote = upTo.find('"');
                        auto lastQuote = upTo.rfind('"');
                        if (firstQuote != std::string::npos && lastQuote != std::string::npos && lastQuote > firstQuote)
                        {
                            std::string newLine = upTo.substr(0, firstQuote + 1) + rels + upTo.substr(lastQuote);
                            newLine += parsed.lineAfterInclude;
                            line = newLine;
                        }
                    }
                }
            }

            // strip comment blocks heuristics
            if ((stripCommentBlocks || i == 0) && trimStart(line).rfind("/*", 0) == 0 && (i > 10 || level != 0))
            {
                size_t originalI = i;
                std::string originalLine = line;
                for (;;)
                {
                    auto end = line.find("*/");
                    if (end != std::string::npos)
                    {
                        line = line.substr(end + 2);
                        if (i + 1 < lines.size() && lines[i+1].find("assert") != std::string::npos)
                        {
                            i = originalI;
                            line = originalLine;
                        }
                        break;
                    }
                    if (++i >= lines.size()) break;
                    line = lines[i];
                }
                line = trimEnd(line);
                if (line.empty()) continue;
            }

            // turn initial spaces into tabs (4 spaces -> tab)
            size_t numInitialSpaces = 0;
            while (numInitialSpaces < line.size() && line[numInitialSpaces] == ' ') ++numInitialSpaces;
            if (numInitialSpaces > 0)
            {
                size_t tabSize = 4;
                size_t numTabs = numInitialSpaces / tabSize;
                std::string newLine;
                newLine.append(numTabs, '\t');
                newLine += line.substr(numTabs * tabSize);
                line.swap(newLine);
            }

            line = trimEnd(line);

            if (!line.empty() || !lastLineWasBlank)
            {
                destContent += line;
                destContent += '\n';
            }
            lastLineWasBlank = line.empty();
        }

        return true;
    }

private:
    std::string m_name;
    bool m_verbose;
    bool m_checkSystemIncludes;
    std::map<std::string, std::string> m_macrosDefined;
    std::string m_wildcards;
    std::regex m_wildcardsPattern;
    std::set<std::string> m_forceReincludes;
    std::set<std::string> m_preventReincludes;
    std::set<fs::path> m_directoriesToSearch;
    std::set<std::string> m_alreadyIncludedFiles; // stores canonical paths
    std::set<std::string> m_includesToIgnore;

    fs::path m_templateFile;
    fs::path m_targetFile;
};

// ----------------------------- Helper findAllFilesIncludedIn ----------------

static void findAllFilesIncludedIn(const fs::path& hppTemplate, std::set<std::string>& alreadyIncludedFiles)
{
    std::string content = readFileToString(hppTemplate);
    auto lines = splitLines(content);
    for (const auto& line : lines)
    {
        std::string compact = removeChars(line, " \t");
        if (compact.rfind("#include\"", 0) == 0)
        {
            auto first = line.find('"');
            auto last = line.find('"', first + 1);
            if (first != std::string::npos && last != std::string::npos && last > first)
            {
                std::string filename = line.substr(first + 1, last - first - 1);
                fs::path target = hppTemplate.parent_path() / filename;
                if (fs::exists(target))
                {
                    std::string canonicalTarget = canonicalString(target);
                    if (alreadyIncludedFiles.insert(canonicalTarget).second)
                    {
                        if (toLower(target.filename().string()).find("juce_") != std::string::npos)
                            findAllFilesIncludedIn(target, alreadyIncludedFiles);
                    }
                }
            }
        }
    }
}

// ----------------------------- main ---------------------------------------

int main(int argc, char* argv[])
{
    bool error = false;
    bool usage = true;
    std::string name = (argc > 0) ? argv[0] : "amalgamator";

    Amalgamator amalgamator(name);
    bool gotCheckSystem = false;
    bool gotWildcards = false;
    bool gotTemplate = false;
    bool gotTarget = false;

    for (int i = 1; i < argc; ++i)
    {
        std::string option = argv[i];
        std::string value;
        if (i + 1 < argc) value = argv[i+1];

        if (option == "-i")
        {
            ++i;
            if (i < argc) amalgamator.addDirectoryToSearch(value);
            else { std::cout << name << ": Missing parameter for -i\n"; error = true; break; }
        }
        else if (option == "-f")
        {
            ++i;
            if (i < argc) amalgamator.addForceReinclude(value);
            else { std::cout << name << ": Missing parameter for -f\n"; error = true; break; }
        }
        else if (option == "-p")
        {
            ++i;
            if (i < argc) amalgamator.addPreventReinclude(value);
            else { std::cout << name << ": Missing parameter for -p\n"; error = true; break; }
        }
        else if (option == "-d")
        {
            ++i;
            if (i < argc)
            {
                auto pos = value.find('=');
                if (pos != std::string::npos)
                {
                    std::string n = value.substr(0, pos);
                    std::string v = value.substr(pos + 1);
                    amalgamator.addDefine(n, v);
                }
                else
                {
                    std::cout << name << ": Incorrect syntax for -d\n";
                }
            }
            else { std::cout << name << ": Missing parameter for -d\n"; error = true; break; }
        }
        else if (option == "-w")
        {
            ++i;
            if (i < argc)
            {
                if (!gotWildcards) amalgamator.setWildcards(value);
                else { std::cout << name << ": Duplicate option -w\n"; error = true; break; }
            }
            else { std::cout << name << ": Missing parameter for -w\n"; error = true; break; }
        }
        else if (option == "-s")
        {
            if (!gotCheckSystem) { amalgamator.setCheckSystemIncludes(true); gotCheckSystem = true; }
            else { std::cout << name << ": Duplicate option -s\n"; error = true; break; }
        }
        else if (option == "-v")
        {
            amalgamator.setVerbose();
        }
        else if (!option.empty() && option[0] == '-')
        {
            std::cout << name << ": Unknown option \"" << option << "\"\n";
            error = true;
            break;
        }
        else
        {
            if (!gotTemplate) { amalgamator.setTemplate(option); gotTemplate = true; }
            else if (!gotTarget) { amalgamator.setTarget(option); gotTarget = true; }
            else { std::cout << name << ": Too many arguments\n"; error = true; break; }
        }
    }

    if (gotTemplate && gotTarget)
    {
        usage = false;
        error = amalgamator.process();
    }
    else
    {
        if (argc > 1) std::cout << name << " Too few arguments\n";
        error = true;
    }

    if (error && usage)
    {
        std::cout << "\n  NAME\n\n   " << name << " - produce an amalgamation of C/C++ source files.\n\n";
        std::cout << "  SYNOPSIS\n\n   " << name << " [-s] [-w {wildcards}] [-f {file|macro}]... [-p {file|macro}]... [-d {name}={file}]... [-i {dir}]... {inputFile} {outputFile}\n\n";
        std::cout << "  DESCRIPTION\n\n   Produces an amalgamation of {inputFile} by replacing #include statements with the contents of the file they refer to. This replacement will only occur if the file was located in the same directory, or one of the additional include paths added with the -i option.\n\n";
        std::cout << "   Files included in angle brackets (system includes) are only inlined if the -s option is specified.\n\n";
        std::cout << "   If an #include line contains a macro instead of a string literal, the list of definitions provided through the -d option is consulted to convert the macro into a string.\n\n";
        std::cout << "   A file will only be inlined once, with subsequent #include lines for the same file silently ignored, unless the -f option is specified for the file.\n\n";
        std::cout << "  OPTIONS\n\n    -s                Process #include lines containing angle brackets (system includes).\n\n    -w {wildcards}    Specify a comma/semicolon separated list of file name patterns to match when deciding to inline. Default: *.cpp;*.c;*.h;*.mm;*.m\n\n    -f {file|macro}   Force reinclusion of the specified file or macro on all appearances in #include lines.\n\n    -p {file|macro}   Prevent reinclusion of the specified file or macro on subsequent appearances in #include lines.\n\n    -d {name}={file}  Use {file} for macro {name} if it appears in an #include line.\n\n    -i {dir}          Additionally look in the specified directory for files when processing #include lines.\n\n    -v                Verbose output mode\n\n";
    }

    return error ? 1 : 0;
}

