#include <iostream>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <regex>
#include <sstream>
#include <string>
#include <vector>

int main()
{
    std::cout << "Hello World!" << std::endl;
    return 0;
}

using namespace std;
using filesystem::path;

path operator""_p(const char* data, std::size_t sz) {
    return path(data, data + sz);
}

void PrintIncludeError(const path& include_file, const path& current_file, int line_num) {
    cout << "unknown include file " << include_file.string()
    << " at file " << current_file.string()
    << " at line " << line_num << endl;
}

bool PreprocessStream(ifstream& in, ostream& out, const path& in_file, const vector<path>& include_directories) {
    static regex include_quoted{R"/(\s*#\s*include\s*"([^"]*)"\s*)/"};
    static regex include_angled{R"/(\s*#\s*include\s*<([^>]*)>\s*)/"};

    std::string line;
    int line_num = 0;

    while (std::getline(in, line)) {
        ++line_num;
        smatch m1, m2;
        if (std::regex_match(line, m1, include_quoted)) {
            path relative_path = string(m1[1]);
            path subfile = in_file.parent_path() / relative_path;

            if (!filesystem::exists(subfile)) {
                bool found = false;
                for (const auto& dir : include_directories) {
                    path candidate = dir / relative_path;
                    if (filesystem::exists(candidate)) {
                        subfile = candidate;
                        found = true;
                        break;
                    }
                }
                if (!found) {
                    PrintIncludeError(relative_path, in_file, line_num);
                    return false;
                }
            }

            ifstream sub_in(subfile);
            if (!sub_in) {
                cerr << "Не удалось открыть файл " << subfile << endl;
                return false;
            }

            if (!PreprocessStream(sub_in, out, subfile, include_directories)) {
                return false;
            }
        } else if (std::regex_match(line, m2, include_angled)) {
            path relative_path = string(m2[1]);
            path subfile;
            bool found = false;

            for (const auto& dir : include_directories) {
                path candidate = dir / relative_path;
                if (filesystem::exists(candidate)) {
                    subfile = candidate;
                    found = true;
                    break;
                }
            }

            if (!found) {
                PrintIncludeError(relative_path, in_file, line_num);
                return false;
            }

            ifstream sub_in(subfile);
            if (!sub_in) {
                cerr << "Не удалось открыть файл " << subfile << endl;
                return false;
            }

            if (!PreprocessStream(sub_in, out, subfile, include_directories)) {
                return false;
            }
        } else {
            out << line << '\n';
        }
    }
    return true;
}

bool Preprocess(const path& in_file, const path& out_file, const vector<path>& include_directories) {
    ifstream in(in_file);
    if (!in) {
        cerr << "Не удалось открыть файл " << in_file << endl;
        return false;
    }

    ofstream out(out_file);
    if (!out) {
        cerr << "Не удалось открыть файл " << out_file << endl;
        return false;
    }

    return PreprocessStream(in, out, in_file, include_directories);
}
