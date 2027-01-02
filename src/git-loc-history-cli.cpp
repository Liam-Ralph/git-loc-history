/*
Copyright (C) 2026 Liam Ralph
https://github.com/liam-ralph

This program, including this file, is licensed under the
MIT/Expat License. See LICENSE or this project's source
for more information.
Project Source: https://github.com/liam-ralph/git-loc-history

Git LoC History - An application for viewing a git repo's lines of
code across its history.
*/


// Includes

#include "definitions.hpp"

#include <lochistory.hpp>

#include <array>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <getopt.h>
#include <iomanip>
#include <iostream>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <sys/ioctl.h>
#include <unistd.h>
#include <unordered_map>
#include <vector>
using namespace std;


// Global Variables

long start;


// Functions

/**
 * Check if item in vector.
 * 
 * Just uses find(), used to check string or char against multiple values.
 * 
 * @param target The value to search for.
 * @param values The vector to search.
 * @return Whether the target is present in the vector.
 */
template<typename T>
bool is_in(T target, vector<T> values) {
    return find(values.begin(), values.end(), target) != values.end();
}

/**
 * Format elapsed time since program start.
 * 
 * @return Elapsed time in format "12.34s".
 */
string format_time() {
    ostringstream ss;
    ss << fixed << setprecision(2) << double(Definitions::get_time_ms() - start) / 1000 << "s";
    return ss.str();
}

/**
 * Update the printed progress bar and timer.
 * 
 * @param progress Current progress 0-100.
 */
void on_progress(int progress) {

    // Get Progress Bar Width

    static int columns = []() {
        struct winsize w;
        ioctl(STDOUT_FILENO, TIOCGWINSZ, &w);
        return min(int(w.ws_col), 50);
    }();

    // Calculate Additional Filled Bars

    int bars = int(round(double(progress) / 100 * columns));

    // Print New Progress Bar and Elapsed Time

    string text = "\033[3A\033[2K\r" + format_time() + "\033[2B\033[2K\r";
    for (int i = 0; i < columns; i++) {
        if (i < bars) text += "█";
        else text += "░";
    }
    cout << text << endl;
    flush(cout);

}

/**
 * Update the printed section title and timer.
 * 
 * @param section Current section.
 */
void on_section_change(string section) {
    cout << "\033[3A\033[2K" + format_time() + "\033[1B\033[2K\r" + section;
    flush(cout);
}


// Main Function

/**
 * Main function.
 */
int main(int argc, char *argv[]) {

    // Get Settings

    unordered_map<string, string> settings_map = Definitions::get_config();

    // Parse Args

    // Argument-Editable Variables

    string git_repo_path; // Path (filesystem or url) passed by user
    vector<filesystem::path> excluded_paths;
    string branch = (settings_map["default_branch_main"].compare("true") == 0) ? "main" : "master";
    bool show_progress = false;
    bool cache_result = false;
    bool cache_repo = true;
    bool show_warnings = true;

    // Flag Definitions

    struct option flag_options[] {
        {"exclude", required_argument, 0, 'x'},
        {"exclude-from", required_argument, 0, 'X'},
        {"branch", required_argument, 0, 'b'},
        {"progress", no_argument, 0, 'p'},
        {"cache-result", no_argument, 0, 'c'},
        {"no-cache-repo", no_argument, 0, 'r'},
        {"no-warnings", no_argument, 0, 'w'},
        {"show-setting", required_argument, 0, 'S'},
        {"set-warnings", required_argument, 0, 'W'},
        {"set-caching", required_argument, 0, 'C'},
        {"set-default-branch-main", required_argument, 0, 'M'},
        {"view-cache", no_argument, 0, 'V'},
        {"clear-cache", no_argument, 0, 'R'},
        {"version", no_argument, 0, 'v'},
        {"help", no_argument, 0, 'h'}
    };

    int option_index = 0;
    int opt;

    while (
        (opt = getopt_long(argc, argv, "x:X:b:pcrwS:W:C:M:VRvh", flag_options, &option_index)) != -1
    ) {
        switch (opt) {
            case 'x':
                // Add Optarg to Excluded Paths
                excluded_paths.push_back(filesystem::path(optarg));
                break;
            case 'X': {
                // Add Every Line in File Optarg to Excluded Paths
                string abs_arg = optarg;
                if (abs_arg[0] == '/' || abs_arg[0] == '~')
                    abs_arg = filesystem::current_path().string() + abs_arg;
                ifstream file(abs_arg);
                if (!file.is_open()) {
                    cerr << "Error opening file " << optarg << "." << endl;
                    if (abs_arg.compare(optarg) != 0)
                        cerr << "Used " << abs_arg << " for " << optarg << "." << endl;
                    return 1;
                }
                string line;
                while (getline(file, line))
                    excluded_paths.push_back(filesystem::path(line));
                file.close();
                break;
            }
            case 'b':
                // Set Branch
                branch = optarg;
                break;
            case 'p':
                // Enable Progress Tracking
                show_progress = true;
                break;
            case 'c':
                // Cache This Result
                cache_result = true;
                break;
            case 'r':
                // Disable Repo Caching
                cache_repo = false;
                break;
            case 'w':
                // Disable Warnings
                show_warnings = false;
                break;
            case 'S':
                // Show Optarg Setting
                if (settings_map.find(optarg) != settings_map.end()) {
                    cout << optarg << "=" << settings_map[optarg] << endl;
                    return 0;
                }
                cout << "Setting " << optarg << " not found." << endl;
                return 1;
            case 'C':
                // Set Results Caching Setting
                if (is_in(string(optarg), {"true", "True", "1"})) {
                    Definitions::set_config("cache_results", "true");
                } else if (is_in(string(optarg), {"false", "False", "0"})) {
                    Definitions::set_config("cache_results", "false");
                } else {
                    cerr << "Invalid value for cache_results: " << optarg << endl;
                    return 1;
                }
                return 0;
            case 'W':
                // Set Show Warnings Setting
                if (is_in(string(optarg), {"true", "True", "1"})) {
                    Definitions::set_config("show_warnings", "true");
                } else if (is_in(string(optarg), {"false", "False", "0"})) {
                    Definitions::set_config("show_warnings", "false");
                } else {
                    cerr << "Invalid value for show_warnings: " << optarg << endl;
                    return 1;
                }
                return 0;
            case 'M':
                // Set Default Branch Main Setting
                if (is_in(string(optarg), {"true", "True", "1"})) {
                    Definitions::set_config("default_branch_main", "true");
                } else if (is_in(string(optarg), {"false", "False", "0"})) {
                    Definitions::set_config("default_branch_main", "false");
                } else {
                    cerr << "Invalid value for default_branch_main: " << optarg << endl;
                    return 1;
                }
                return 0;
            case 'V':
                // Display Cache Size
                cout << "Cache Size: " << Definitions::get_cache_size() << endl;
                return 0;
            case 'R':
                // Remove Cache
                filesystem::remove_all(Definitions::get_path_cache());
                cout << "Cache cleared." << endl;
                return 0;
            case 'v':
                // Display Program Version
                cout << Definitions::get_version() << endl;
                return 0;
            case 'h':
                // Display Program Help
                cout <<
                    "Usage:\n"
                    "git-loc-history-cli <git_repo_path>\n"
                    "    [-x <path>] [-X <file>] [-b <branch>] [-p] [-c] [-y]\n"
                    "OR git-loc-history-cli [one of -S, -W, -C, -V, -R, -v, -h]\n\n"

                    "Display a git repo's lines of code across its history.\n\n"

                    "\t-x, --exclude=<path>         Exclude <path> from results.\n"
                    "\t-X, --exclude-from=<file>    Exclude all paths in <file> from results.\n"
                    "\t-b, --branch=<branch>        Branch of git repo to checkout.\n"
                    "\t-p, --progress               Show progress bar.\n"
                    "\t-c, --cache-results          Cache results, overrides cache_results.\n"
                    "\t-r, --no-cache-repo          Disable repo caching.\n"
                    "\t-y, --yes                    "
                        "Skip all confirmations, overrides show_warnings.\n"

                    "\t-S, --show-setting=<setting> Show the value of <setting> and exit.\n"
                    "\t-C, --set-caching=<value>    "
                        "Set cache_results to <value> (0/false or 1/true) and exit.\n"
                    "\t-W, --set-warnings=<value>   "
                        "Set show_warnings to <value> (0/false or 1/true) and exit.\n"
                    "\t-M, --set-default-branch-main=<value>   "
                        "Set default-branch-main to <value> (0/false or 1/true) and exit.\n"
                    "\t-V, --view-cache             Display cache size and exit.\n"
                    "\t-R, --clear-cache            Clear cache and exit.\n\n"

                    "\t-v, --version                Print version and exit.\n"
                    "\t-h, --help                   Display this help and exit.\n\n"

                    "<git_repo_path> must be a url or a path to a local folder.\n"
                    "<path>s are not absolute by default\n"
                    "(e.g. foo will exclude /foo and /bar/foo).\n"
                    "Absolute paths (e.g. /foo) are relative to repository path."
                << endl;
                return 0;
            case '?':
                // Display Program Usage
                cout <<
                    "Usage:\n"
                    "git-loc-history-cli <git_repo_path>\n"
                    "    [-x <path>] [-X <file>] [-b <branch>] [-p] [-c] [-y] [-r]\n"
                    "OR git-loc-history-cli [one of -S, -C, -W, -M, -V, -R, -v, -h]"
                << endl;
                return 1;
        }
    }

    // Get Git Repository Path

    git_repo_path = argv[optind];
    const bool cloning = git_repo_path.substr(0, 4).compare("http") == 0;

    // Show Local Path Warning

    if (settings_map["show_warnings"].compare("true") == 0 && show_warnings && !cloning) {

        cout <<
            "While there are no known issues,\n"
            "it is recommended to use a fresh clone or to create a backup first.\n"
            "Continue [Y/n]: ";
        flush(cout);

        if (settings_map["warn_local_path"].compare("true") == 0)
            Definitions::set_config("warn_local_path", "false");

        char response;
        cin >> response;
        if (!is_in(response, {'y', 'Y'})) return 0;

    }

    // Create LoC History

    start = Definitions::get_time_ms();

    optional<LoCHistory> loc_history_opt;

    // Clear Terminal

    if (show_progress) {
        system("clear");
        cout << "\n\n\n";
        flush(cout);
    }

    // Run Creation Function

    bool cache_results = cache_result || (settings_map["cache_results"].compare("true") == 0);
    try {
        loc_history_opt = (show_progress) ?
            create_loc_history(
                git_repo_path, excluded_paths, cloning, branch,
                Definitions::get_path_cache(), cache_results, cache_repo,
                on_progress, on_section_change
            ) :
            create_loc_history(
                git_repo_path, excluded_paths, cloning, branch,
                Definitions::get_path_cache(), cache_results, cache_repo,
                nullptr, nullptr
            );
    } catch (const runtime_error &e) {
        cerr << e.what() << endl;
        return 1;
    }

    LoCHistory &loc_history = *loc_history_opt;

    string elapsed_time = format_time() + " ";

    // Create Graph

    // Get Terminal Dimensions

    struct winsize w;
    ioctl(STDOUT_FILENO, TIOCGWINSZ, &w);
    int width = int(w.ws_col);
    int height = int(w.ws_row) - 6;

    // Define Language Text Colors

    unordered_map<Language, string> language_colors = {
        {python, "27"}, {java, "124"}, {html, "208"}, {css, "129"},
        {javascript, "11"}, {typescript, "39"}, {c, "81"}, {cpp, "39"}, {c_sharp, "55"},
        {go, "51"}, {rust, "202"}, {shell, "248"}
    };

    // Create Graph Bars

    size_t max_lines = 0;
    for (const Commit &commit : loc_history.commits)
        if (commit.lines > max_lines)
            max_lines = commit.lines;

    vector<vector<string>> graph_bars(loc_history.commits.size(), vector<string>());
    array<string, 7> block_chars = {"▁", "▂", "▃", "▄", "▅", "▆", "▇"};

    for (size_t i = 0; i < loc_history.commits.size(); i++) {

        // Get Commit and Bar

        const Commit &commit = loc_history.commits[i];
        vector<string> &graph_bar = graph_bars[i];

        // Create Bar Heights

        map<reference_wrapper<const Language>, int> bar_heights;
        for (auto &[lang, lines] : commit.lines_list)
            bar_heights.emplace(lang, int(round(double(lines) / max_lines * height * 8)));
        const map<reference_wrapper<const Language>, int> bar_heights_const = bar_heights;

        // Create Each Block of Bar

        for (int ii = 0; ii < height; ii++) {

            // Get Parts of Block

            map<reference_wrapper<const Language>, int> block_parts;
            int iii = 0;
            for (auto &[lang, lines] : bar_heights) {
                if (lines == 0) continue;
                int part = min(lines, 8 - iii);
                lines -= part;
                iii += part;
                block_parts.emplace(lang, part);
                if (iii == 8) break;
            }

            // Create Block

            if (block_parts.size() == 0) break;

            const map<reference_wrapper<const Language>, int>::iterator first_block_part =
                block_parts.begin();

            if (block_parts.size() == 1) {

                // Block Has One Color

                if (first_block_part->second == 8)
                    // Full Block of One Color
                    graph_bar.push_back(
                        "\033[48;5;" + language_colors[first_block_part->first] + "m "
                    );

                else {
                    // Partial Block of One Color, Top of Bar
                    graph_bar.push_back(
                        "\033[m\033[38;5;" + language_colors[first_block_part->first] + "m" +
                        block_chars[first_block_part->second - 1]
                    );
                    break;
                }

            } else if (block_parts.size() == 2) {
                // Block Has Two Colors
                graph_bar.push_back(
                    "\033[38;5;" + language_colors[first_block_part->first] + "m" +
                    "\033[48;5;" + language_colors[block_parts.rbegin()->first] + "m" +
                    block_chars[first_block_part->second - 1]
                );

            } else {

                // Block Has Three or More Colors
                // A character can only have two colors, foreground and background

                // Get Largest Two Block Parts

                map<reference_wrapper<const Language>, int>::iterator largest = block_parts.begin();
                map<reference_wrapper<const Language>, int>::iterator largest2 =
                    next(block_parts.begin());
                bool largest_first = true;
                if (largest->second < largest2->second) {
                    largest = next(block_parts.begin());
                    largest2 = block_parts.begin();
                    largest_first = false;
                }
                for (
                    map<reference_wrapper<const Language>, int>::iterator block_part =
                        next(block_parts.begin(), 2);
                    block_part != block_parts.end(); block_part++
                ) {
                    if (block_part->second <= largest2->second) continue;
                    if (block_part->second > largest->second) {
                        largest2 = largest;
                        largest = block_part;
                        largest_first = true;
                    } else if (block_part->second > largest2->second) {
                        largest2 = block_part;
                        largest_first = false;
                    }
                }

                // Get First (Bottom) and Second Block Part Languages


                const Language &first_lang = (largest_first) ? largest->first : largest2->first;
                const Language &second_lang = (largest_first) ? largest2->first : largest->first;

                // Create Block

                int first_og_lines = bar_heights_const.at(first_lang);
                int total_og_lines = first_og_lines + bar_heights_const.at(second_lang);
                int first_char = int(round(double(first_og_lines) / (total_og_lines) * 8));

                if (first_char < 8)
                    graph_bar.push_back(
                        "\033[38;5;" + language_colors[first_lang] + "m" +
                        "\033[48;5;" + language_colors[second_lang] + "m" +
                        block_chars[first_char - 1]
                    );
                else
                    graph_bar.push_back(
                        "\033[48;5;" + language_colors[first_lang] + "m "
                    );

            }

        }

    }

    // Truncate Git Repo Path if Needed

    if (git_repo_path.length() > width - elapsed_time.length())
        git_repo_path = git_repo_path.substr(
            git_repo_path.length() - width + elapsed_time.length() + 3
        ) + "...";

    // Get Most Recent Commit Statistics

    const Commit &last_commit = loc_history.commits.back();
    string last_commit_line = "Last Commit: " + to_string(last_commit.lines) + " LoC";
    for (auto &[lang, lines] : last_commit.lines_list) {
        ostringstream ss;
        ss << fixed << setprecision(1) << double(lines) / last_commit.lines * 100;
        last_commit_line +=
            ", " + lang.get().name + ": " + to_string(lines) + " LoC (" + ss.str() + "%)";
    }
    if (last_commit_line.length() > width)
        last_commit_line = last_commit_line.substr(0, width - 3) + "...";

    // Create Graph Legend

    string legend = "";
    for (const Language &lang : loc_history.project_languages)
        legend += "\033[48;5;" + language_colors[lang] + "m" + lang.name + "\033[m ";

    // Print Graph

    if (graph_bars.size() > width) {
    // Graph cannot fit on screen, graph is dynamic

        // Print Graph

        int pos = 0;

        while (true) {

            // Print Output

            system("clear");
            cout <<
                elapsed_time << git_repo_path << "\n" <<
                last_commit_line << "\n" <<
                legend << "\n";
            for (int i = height - 1; i >= 0; i--) {
                for (int ii = width + pos - 1; ii >= pos; ii--) {
                    int index = graph_bars.size() - 1 - ii;
                    if (graph_bars[index].size() > i)
                        cout << graph_bars[index][i];
                    else cout << "\033[m ";
                }
                cout << "\033[m\n";
            }
            cout <<
                "l/< and r/>: Move window. L and R: Move window to end. q: Quit program." << endl;

            // Capture Input

            string commands;
            cin >> commands;
            for (const char &command : commands) {
                if (is_in(command, {'l', '<'})) {
                    if (pos < graph_bars.size() - width - 1) pos++;
                } else if (command == 'L') {
                    pos = graph_bars.size() - width - 1;
                } else if (is_in(command, {'r', '>'})) {
                    if (pos > 0) pos--;
                } else if (command == 'R') {
                    pos = 0;
                } else if (is_in(command, {'q', 'Q'}))
                    return 0;
            }

        }

    } else {
    // Graph fits on screen, graph is static

        // Print Graph
        system("clear");
        cout <<
            elapsed_time << git_repo_path << "\n" <<
            last_commit_line << "\n" <<
            legend << "\n";
        for (int i = height - 1; i >= 0; i--) {
            for (const vector<string> &graph_bar : graph_bars) {
                if (graph_bar.size() > i)
                    cout << graph_bar[i];
                else cout << "\033[m ";
            }
            cout << "\033[m\n";
        }
        flush(cout);

    }

    return 0;

}
