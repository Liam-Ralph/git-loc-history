#pragma once
#ifndef WORKER_HPP
#define WORKER_HPP


// Includes

#include <lochistory.hpp>

#include <QObject>

#include <filesystem>
#include <string>
#include <vector>


// Worker Class

class Worker : public QObject {

    Q_OBJECT

    // Constructor

    public:
        Worker(QObject *parent = nullptr);

    // Signals

    signals:
        void warning(std::string, std::string);
        void got_commits(std::vector<Commit>);

    // Slots

    public slots:
        void get_commits(
            std::string git_repo_path, std::vector<std::filesystem::path> excluded_paths,
            const bool cloning, const std::string branch,
            const std::filesystem::path cache_path, const bool cache_results, const bool cache_repo,
            std::function<void(int)> on_progress,
            std::function<void(std::string)> on_section_change,
            const long start
        );

};


#endif
