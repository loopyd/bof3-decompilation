#include "bof3text.h"

#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

using Bytes = std::vector<uint8_t>;

static bof3text_bytes view(std::string_view text)
{
    return {reinterpret_cast<const uint8_t *>(text.data()), text.size()};
}

static bof3text_bytes view(const Bytes &bytes)
{
    return {bytes.data(), bytes.size()};
}

static Bytes read_bytes(std::istream &stream)
{
    Bytes bytes{std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>()};
    if (!stream || bytes.empty()) throw std::runtime_error("empty or unreadable input");
    return bytes;
}

static Bytes collect(decltype(&bof3text_v1_repack) operation, bof3text_input input)
{
    bof3text_buffer output{}, error{};
    const auto query = operation(input, &output, &error);
    if (query.status != BOF3TEXT_OK) {
        if (error.size) {
            Bytes details(error.size);
            error = {details.data(), details.size(), 0};
            const auto retry = operation(input, &output, &error);
            if (retry.status == query.status && error.size == details.size()) {
                throw std::runtime_error(std::string(details.begin(), details.end()));
            }
        }
        throw std::runtime_error(query.message);
    }
    Bytes bytes(output.size);
    output = {bytes.data(), bytes.size(), 0};
    const auto result = operation(input, &output, nullptr);
    if (result.status != BOF3TEXT_OK) throw std::runtime_error(result.message);
    return bytes;
}

int main(int argc, char **argv) try
{
    if ((argc != 4 && argc != 5) || (argc == 5 && std::string_view(argv[4]) != "report")) {
        std::cerr << "usage: " << argv[0] << " NAME REQUEST_JSON DOCUMENT [report] < ORIGINAL\n";
        return 1;
    }
    if (bof3text_v1_abi_version() != BOF3TEXT_ABI_VERSION) return 1;
    const auto original = read_bytes(std::cin);
    std::ifstream file(argv[3], std::ios::binary);
    const auto document = read_bytes(file);
    const bof3text_source source{view(argv[1]), view(original)};
    bof3text_input input{{&source, 1}, view(argv[2]), view(document), {}};
    const auto rebuilt = collect(bof3text_v1_repack, input);
    input.rebuilt = view(rebuilt);
    const auto report = collect(bof3text_v1_verify, input);
    const auto &output = argc == 5 ? report : rebuilt;
    std::cout.write(reinterpret_cast<const char *>(output.data()),
                    static_cast<std::streamsize>(output.size()));
    return std::cout.flush() ? 0 : 1;
}
catch (const std::exception &error)
{
    std::cerr << error.what() << '\n';
    return 1;
}
