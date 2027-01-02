// Includes

#include "definitions.hpp"

#include <array>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>
using namespace std;


// Definitions

#define RELEASE_PATHS false // true for packaged applications
#define RECENT_PATHS_MAX 10
#define RECENT_BRANCHES_MAX 10
#define DEFAULT_CONFIG_PATH "/usr/share/git-loc-history/defaults.conf"


// Definitions Class Functions

/**
 * Get the number of milliseconds since epoch.
 * 
 * @return Milliseconds since epoch.
 */
long Definitions::get_time_ms() {
    return chrono::duration_cast<chrono::milliseconds>(
            chrono::system_clock::now().time_since_epoch()
        ).count();
}

/**
 * Get the path of the program's logo.
 * 
 * @return Path, absolute if RELEASE_PATHS, otherwise relative to build.
 */
string Definitions::get_path_logo() {
    static string result = RELEASE_PATHS ?
        "/usr/share/icons/hicolor/scalable/apps/git-loc-history.svg" : "../logo.svg";
    return result;
}

/**
 * Get the path of the program's documentation.
 * 
 * @return Path, absolute if RELEASE_PATHS, otherwise relative to build.
 */
string Definitions::get_path_doc() {
    static string result = RELEASE_PATHS ? "/usr/share/doc/git-loc-history" : "..";
    return result;
}

/**
 * Get the path of the program's license.
 * 
 * @return Path, absolute if RELEASE_PATHS, otherwise relative to build.
 */
string Definitions::get_path_license() {
    static string result = RELEASE_PATHS ? "/usr/share/licenses/git-loc-history/LICENSE" : "../LICENSE";
    return result;
}

/**
 * Get the path of the program's README.md.
 * 
 * @return Path, absolute if RELEASE_PATHS, otherwise relative to build.
 */
string Definitions::get_path_readme() {
    static string result = get_path_doc() + "/README.md";
    return result;
}

/**
 * Get the program version, read from the README.md.
 * 
 * @return Version, in form "x.y.z"
 */
string Definitions::get_version() {
    static string version = []() {
        const string readme_path = get_path_readme();
        ifstream file(readme_path);
        if (!file.is_open()) {
            cerr << "Error opening file " << readme_path << "." << endl;
            return string("-1");
        }
        string line;
        for (int i = 0; i < 3; i++) getline(file, line);
        file.close();
        return line.substr(12);
    }();
    return version;
}

/**
 * Get the path of the program's config file.
 * 
 * Uses XDG_CONFIG_HOME
 * 
 * @return Path, absolute if RELEASE_PATHS, otherwise relative to build.
 */
string Definitions::get_path_config() {
    static string config_path = []() {
        if (!RELEASE_PATHS) return string("../src/defaults.conf");
        char *xdg_config_home = getenv("XDG_CONFIG_HOME");
        if (xdg_config_home == nullptr) {
            char *home = getenv("HOME");
            if (home == nullptr)
                return string("~/.config/git-loc-history.conf");
            else
                return string(home) + "/.config/git-loc-history.conf";
        }
        return string(xdg_config_home) + "/git-loc-history.conf";
    }();
    return config_path;
}

/**
 * Get the current user config.
 * 
 * strings "true"/"false" represent booleans true/false.
 * 
 * @return An unordered_map, with a key for each setting found.
 */
unordered_map<string, string> Definitions::get_config() {

    // Find Config File

    const string config_path = get_path_config();
    ifstream file(config_path);
    if (!file.is_open() && RELEASE_PATHS) {
        // Create User Config File
        filesystem::copy_file(DEFAULT_CONFIG_PATH, config_path);
        file.close();
        file.open(config_path);
    }
    if (!file.is_open()) {
        cerr << "Error opening file " << config_path << "." << endl;
        return unordered_map<string, string>();
    }

    // Read Config File

    unordered_map<string, string> config_map;
    string line;
    while (getline(file, line)) {
        if (line.length() > 0 && line[1] != '#') {
            size_t equal_pos = line.find('=');
            config_map.emplace(line.substr(0, equal_pos), line.substr(equal_pos + 1));
        }
    }

    // Check New Settings

    if (!config_map.contains("default_branch_main")) {
        ifstream default_config_file(DEFAULT_CONFIG_PATH);
        if (!file.is_open()) {
            cerr << "Error opening file " << DEFAULT_CONFIG_PATH << "." << endl;
            set_config("default_branch_main", "true");
            config_map.emplace("default_branch_main", "true");
            return config_map;
        }
        string line;
        while (getline(file, line)) {
            if (line.starts_with("default_branch_main")) {
                size_t equal_pos = line.find('=');
                config_map.emplace("default_branch_main", line.substr(equal_pos + 1));
                break;
            }
        }
        if (!config_map.contains("default_branch_main")) {
            set_config("default_branch_main", "true");
            config_map.emplace("default_branch_main", "true");
        }
        default_config_file.close();
    }

    return config_map;

}

/**
 * Set an option in the user's config file.
 * 
 * @param setting The name of the setting to be changed.
 * @param value The value to set. true/false is "true"/"false".
 * @return An error code. 1=failed to read config file, 2=failed to write config file.
 */
int Definitions::set_config(string setting, string value) {

    // Get Config File

    const string config_path = get_path_config();
    ifstream ifile(config_path);
    if (!ifile.is_open() && RELEASE_PATHS) {
        // Create User Config File
        filesystem::copy_file(DEFAULT_CONFIG_PATH, config_path);
        ifile.close();
        ifile.open(config_path);
    }
    if (!ifile.is_open()) {
        cerr << "Error opening file " << config_path << " (read)." << endl;
        return 1;
    }

    // Read File and Change Setting

    bool found = false;
    string lines = "";
    string line;
    while (getline(ifile, line)) {
        if (line.starts_with(setting)) {
            lines += setting + "=" + value + "\n";
            found = true;
        } else {
            lines += line + "\n";
        }
    }
    if (!found)
        lines += setting + "=" + value + "\n";
    ifile.close();

    // Write Config File

    ofstream ofile(config_path);
    if (!ofile.is_open()) {
        cerr << "Error opening file " << config_path << " (write)." << endl;
        return 2;
    }
    ofile << lines;

    return 0;

}

/**
 * Get the path of the project's cache file.
 * 
 * @return Path, absolute if RELEASE_PATHS, otherwise relative to build.
 */
string Definitions::get_path_cache() {
    static string cache_path = []() {
        if (!RELEASE_PATHS) return string("../cache");
        char *xdg_cache_home = getenv("XDG_CACHE_HOME");
        char *home = getenv("HOME");
        if (xdg_cache_home == nullptr) {
            if (home == nullptr)
                return string("~/.cache/git-loc-history");
            else
                return string(home) + "/.cache/git-loc-history";
        }
        return string(xdg_cache_home) + "/git-loc-history";
    }();
    return cache_path;
}

/**
 * Get the current cache size, formatted to a string.
 * 
 * @return Current cache size. (e.g. "1.2kiB").
 */
string Definitions::get_cache_size() {

    // Get Cache Path

    if (!filesystem::exists(get_path_cache()))
        return "0B";

    // Get Cache Size in Bytes

    long total_bytes = 0;
    std::error_code ec;

    for (
        filesystem::recursive_directory_iterator it(
            Definitions::get_path_cache(), filesystem::directory_options::skip_permission_denied, ec
        ), end;
        it != end; it.increment(ec)
    ) {
        if (ec) { ec.clear(); continue; }
        if (!it->is_directory(ec) && !it->is_symlink(ec))
            total_bytes += it->file_size(ec);
        ec.clear();
    }

    // Format Size as String

    const array<string, 7> suffixes = {"B", "kiB", "MiB", "GiB", "TiB", "PiB", "EiB"};
    int exp = 0;
    while (total_bytes >= pow(1024, exp + 1)) exp++;
    stringstream ss;
    ss <<
        fixed << setprecision(1) <<
        round(float(total_bytes) / pow(1024, exp) * 10) / 10 << suffixes[exp];

    return ss.str();

}

/**
 * Get the path of the project's cached results.
 * 
 * @return Path, get_path_cache() + "/cached-results".
 */
string Definitions::get_path_cached_results() {
    static string result = get_path_cache() + "/cached-results";
    return result;
}

/**
 * Get the maximum number of saved recent paths.
 * 
 * For use outside of Definitions, use RECENT_PATHS_MAX inside.
 * 
 * @return RECENT_PATHS_MAX.
 */
int Definitions::get_recent_paths_max() {
    return RECENT_PATHS_MAX;
}

/**
 * Get the path of the project's cached recent paths.
 * 
 * @return Path, get_path_cache() + "/recent-paths".
 */
string Definitions::get_path_recent_paths() {
    static string result = get_path_cache() + "/recent-paths";
    return result;
}

/**
 * Load recent paths from cache file.
 * 
 * @returns Recent paths.
 */
vector<string> Definitions::get_recent_paths() {
    
    // Get Cache Path

    const filesystem::path path_recent_paths = get_path_recent_paths();
    if (!filesystem::exists(path_recent_paths))
        return {};

    // Read Cached Paths

    ifstream file(path_recent_paths);
    if (!file.is_open()) {
        cerr << "Error opening file " << path_recent_paths << "." << endl;
        return {};
    }

    vector<string> recent_paths = {};
    string line;
    for (int i = 0; i < RECENT_PATHS_MAX; i++) {
        if (!getline(file, line)) break;
        recent_paths.push_back(line);
    }

    return recent_paths;

}

/**
 * Set recent paths in cache file to recent_paths.
 * 
 * @param recent_paths a vector of all paths to write to the cache file.
 */
void Definitions::set_recent_paths(vector<string> recent_paths) {

    const string cache_path = get_path_cache();
    if (!filesystem::exists(cache_path))
        filesystem::create_directory(cache_path);

    const string recent_paths_path = get_path_recent_paths();

    ofstream file(recent_paths_path);
    if (!file.is_open()) {
        cerr << "Error opening file " << recent_paths_path << "." << endl;
        return;
    }
    for (string s : recent_paths)
        file << s << "\n";

}

/**
 * Get the maximum number of saved recent branches.
 * 
 * For use outside of Definitions, use RECENT_BRANCHES inside.
 * 
 * @return RECENT_BRANCHES.
 */
int Definitions::get_recent_branches_max() {
    return RECENT_BRANCHES_MAX;
}

/**
 * Get the path of the project's cached recent branches.
 * 
 * @return Path, get_path_cache() + "/recent-branches".
 */
string Definitions::get_path_recent_branches() {
    static string result = get_path_cache() + "/recent-branches";
    return result;
}

/**
 * Load recent branches from cache file.
 * 
 * @returns Recent branches.
 */
vector<string> Definitions::get_recent_branches() {
    
    // Get Cache Path

    const filesystem::path path_recent_branches = get_path_recent_branches();
    if (!filesystem::exists(path_recent_branches))
        return {};

    // Read Cached Branches

    ifstream file(path_recent_branches);
    if (!file.is_open()) {
        cerr << "Error opening file " << path_recent_branches << "." << endl;
        return {};
    }

    vector<string> recent_branches = {};
    string line;
    for (int i = 0; i < RECENT_BRANCHES_MAX; i++) {
        if (!getline(file, line)) break;
        recent_branches.push_back(line);
    }

    return recent_branches;

}

/**
 * Set recent branches in cache file to recent_branches.
 * 
 * @param recent_branches a vector of all branches to write to the cache file.
 */
void Definitions::set_recent_branches(vector<string> recent_branches) {

    const string cache_path = get_path_cache();
    if (!filesystem::exists(cache_path))
        filesystem::create_directory(cache_path);

    const string recent_branches_path = get_path_recent_branches();

    ofstream file(recent_branches_path);
    if (!file.is_open()) {
        cerr << "Error opening file " << recent_branches_path << "." << endl;
        return;
    }
    for (string s : recent_branches)
        file << s << "\n";

}
