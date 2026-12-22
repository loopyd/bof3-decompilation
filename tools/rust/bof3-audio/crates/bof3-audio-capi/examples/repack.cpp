#include "bof3audio.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace fs = std::filesystem;
using Bytes = std::vector<uint8_t>;

static bof3audio_bytes view(std::string_view text)
{
    return {reinterpret_cast<const uint8_t *>(text.data()), text.size()};
}

static bof3audio_buffer allocate(Bytes &storage, size_t size)
{
    storage.resize(size);
    return {storage.data(), storage.size(), 0};
}

static void check(bof3audio_result result)
{
    if (result.status != BOF3AUDIO_OK) throw std::runtime_error(result.message);
}

int main(int argc, char **argv) try
{
    if (argc != 4) {
        std::cerr << "usage: " << argv[0] << " REQUEST_JSON EXPORT_DIRECTORY NEW_DIRECTORY\n";
        return 2;
    }
    if (bof3audio_v1_abi_version() != BOF3AUDIO_ABI_VERSION) return 1;
    const fs::path root(argv[2]);
    std::map<std::string, Bytes> members;
    for (const auto &entry : fs::recursive_directory_iterator(root)) {
        if (entry.is_symlink()) throw std::runtime_error("unexpected symlink in export");
        if (entry.is_directory()) continue;
        if (!entry.is_regular_file()) throw std::runtime_error("expected regular file");
        std::ifstream file(entry.path(), std::ios::binary);
        if (!file) throw std::runtime_error("unreadable member");
        auto name = entry.path().lexically_relative(root).generic_string();
        members[name] = Bytes{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
    }
    std::vector<bof3audio_source> sources;
    for (const auto &[name, bytes] : members) {
        sources.push_back({view(name), {bytes.data(), bytes.size()}});
    }
    const bof3audio_input input{{sources.data(), sources.size()}, view(argv[1]), {}};
    bof3audio_output output{};
    bof3audio_buffer error{};
    auto query = bof3audio_v1_repack(input, &output, &error);
    if (query.status != BOF3AUDIO_OK && error.size) {
        Bytes detail;
        error = allocate(detail, error.size);
        const auto retry = bof3audio_v1_repack(input, &output, &error);
        if (retry.status == query.status && error.size == detail.size()) {
            std::cerr.write(reinterpret_cast<const char *>(detail.data()),
                            static_cast<std::streamsize>(detail.size())) << '\n';
            return static_cast<int>(query.status);
        }
    }
    check(query);
    std::vector<bof3audio_file> files(output.count);
    output.files = files.data();
    output.capacity = files.size();
    check(bof3audio_v1_repack(input, &output, nullptr));
    std::vector<Bytes> names(output.count), payloads(output.count);
    Bytes report;
    output.report_json = allocate(report, output.report_json.size);
    for (size_t i = 0; i < output.count; ++i) {
        files[i].name = allocate(names[i], files[i].name.size);
        files[i].bytes = allocate(payloads[i], files[i].bytes.size);
    }
    check(bof3audio_v1_repack(input, &output, nullptr));

    const fs::path destination(argv[3]);
    if (!fs::create_directory(destination)) throw std::runtime_error("use a new output directory");
    for (size_t i = 0; i < output.count; ++i) {
        auto path = destination / std::string(names[i].begin(), names[i].end());
        fs::create_directories(path.parent_path());
        std::ofstream file(path, std::ios::binary);
        file.write(reinterpret_cast<const char *>(payloads[i].data()),
                   static_cast<std::streamsize>(files[i].bytes.size));
        file.close();
        if (!file) throw std::runtime_error("cannot write rebuilt member");
    }
    std::cout.write(reinterpret_cast<const char *>(report.data()),
                    static_cast<std::streamsize>(output.report_json.size));
    return std::cout.flush() ? 0 : 1;
}
catch (const std::exception &error)
{
    std::cerr << error.what() << '\n';
    return 1;
}
