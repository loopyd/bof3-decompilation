#include "bof3textures.h"

#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

using Bytes = std::vector<uint8_t>;

static bof3textures_bytes view(const Bytes &value)
{
    return {value.data(), value.size()};
}

static bof3textures_bytes view(std::string_view text)
{
    return {reinterpret_cast<const uint8_t *>(text.data()), text.size()};
}

static void check(bof3textures_result result)
{
    if (result.status != BOF3TEXTURES_OK) {
        throw std::runtime_error(result.message);
    }
}

static Bytes read_bytes(std::istream &stream)
{
    Bytes bytes{std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>()};
    if (!stream || bytes.empty()) {
        throw std::runtime_error("empty or unreadable input");
    }
    return bytes;
}

static bof3textures_buffer output(Bytes &bytes, size_t size)
{
    bytes.resize(size);
    return {bytes.data(), bytes.size(), 0};
}

int main(int argc, char **argv) try
{
    if (argc != 4 && argc != 6) {
        std::cerr << "usage: " << argv[0]
                  << " NAME REQUEST_JSON target|image|companion|archive|report [IMAGE COMPANION] < SOURCE\n";
        return 1;
    }
    const auto input = read_bytes(std::cin);
    const bof3textures_source source{view(argv[1]), view(input)};
    const bof3textures_sources sources{&source, 1};
    const auto request = view(argv[2]);

    Bytes target, image, companion, result, report;
    bof3textures_buffer id{}, png{}, metadata{}, verification{};
    check(bof3textures_v1_resolve(sources, request, &id));
    id = output(target, id.size);
    check(bof3textures_v1_resolve(sources, request, &id));
    check(bof3textures_v1_export(sources, request, &png, &metadata));
    png = output(image, png.size);
    metadata = output(companion, metadata.size);
    check(bof3textures_v1_export(sources, request, &png, &metadata));
    if (argc == 6) {
        std::ifstream image_file(argv[4], std::ios::binary);
        std::ifstream companion_file(argv[5], std::ios::binary);
        image = read_bytes(image_file);
        auto imported = read_bytes(companion_file);
        if (imported != companion) {
            throw std::runtime_error("companion differs from the requested export");
        }
        companion = std::move(imported);
    }

    size_t count = 0;
    auto invalid = bof3textures_v1_repack(view(image), view("bad"), nullptr, 0, &count);
    if (invalid.status != BOF3TEXTURES_INVALID_INPUT || !invalid.message_size) {
        throw std::runtime_error("unexpected malformed metadata result");
    }
    const auto query = bof3textures_v1_repack(view(image), view(companion), nullptr, 0, &count);
    if (query.status == BOF3TEXTURES_EDIT_CONFLICT) {
        bof3textures_buffer detail{};
        check(bof3textures_v1_conflicts(view(image), view(companion), &detail));
        Bytes message;
        detail = output(message, detail.size);
        check(bof3textures_v1_conflicts(view(image), view(companion), &detail));
        std::cerr.write(reinterpret_cast<const char *>(message.data()),
                        static_cast<std::streamsize>(detail.size)) << '\n';
        return 1;
    }
    check(query);
    if (count != 1) {
        throw std::runtime_error("expected one reconstructed archive");
    }
    bof3textures_archive archive{};
    check(bof3textures_v1_repack(view(image), view(companion), &archive, 1, &count));
    archive.bytes = output(result, archive.bytes.size);
    check(bof3textures_v1_repack(view(image), view(companion), &archive, 1, &count));
    if (std::string_view(archive.name) != argv[1] || result.size() != input.size() ||
        (argc == 4 && result != input)) {
        throw std::runtime_error("archive did not round trip");
    }

    const bof3textures_source rebuilt{view(archive.name), view(result)};
    const bof3textures_sources archives{&rebuilt, 1};
    check(bof3textures_v1_verify(view(image), view(companion), archives, &verification));
    verification = output(report, verification.size);
    check(bof3textures_v1_verify(view(image), view(companion), archives, &verification));

    const std::string_view mode(argv[3]);
    const Bytes *selected = nullptr;
    if (mode == "target") selected = &target;
    if (mode == "image") selected = &image;
    if (mode == "companion") selected = &companion;
    if (mode == "archive") selected = &result;
    if (mode == "report") selected = &report;
    if (!selected) {
        throw std::runtime_error("unknown output");
    }
    std::cout.write(reinterpret_cast<const char *>(selected->data()),
                    static_cast<std::streamsize>(selected->size()));
    return std::cout.flush() ? 0 : 1;
}
catch (const std::exception &error)
{
    std::cerr << error.what() << '\n';
    return 1;
}
