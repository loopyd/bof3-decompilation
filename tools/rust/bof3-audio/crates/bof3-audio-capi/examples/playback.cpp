#include "bof3audio.h"

#include <algorithm>
#include <array>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string_view>
#include <vector>

static void check(bof3audio_result result, bof3audio_status expected = BOF3AUDIO_OK)
{
    if (result.status != expected) {
        throw std::runtime_error("status " + std::to_string(result.status) + " " + result.message);
    }
}

static void require(bool ok)
{
    if (!ok) throw std::runtime_error("PCM or decoder position mismatch");
}

static bof3audio_bytes view(std::string_view text)
{
    return {reinterpret_cast<const uint8_t *>(text.data()), text.size()};
}

struct Close {
    void operator()(bof3audio_decoder *session) const
    {
        if (bof3audio_v1_decoder_release(session).status != BOF3AUDIO_OK) std::terminate();
    }
};
using Decoder = std::unique_ptr<bof3audio_decoder, Close>;

static std::array<Decoder, 2> open_pair(int argc, char **argv)
{
    std::vector<std::vector<uint8_t>> bytes;
    std::vector<bof3audio_source> sources;
    for (int i = 2; i < argc; ++i) {
        std::ifstream file(argv[i], std::ios::binary | std::ios::ate);
        const auto size = file.tellg();
        if (size <= 0) throw std::runtime_error("missing or empty input");
        auto &data = bytes.emplace_back(static_cast<size_t>(size));
        file.seekg(0);
        if (!file.read(reinterpret_cast<char *>(data.data()), size)) {
            throw std::runtime_error("failed to read input");
        }
        sources.push_back({view(argv[i]), {data.data(), data.size()}});
    }
    const bof3audio_input input{{sources.data(), sources.size()}, view(argv[1]), {}};
    std::array<Decoder, 2> pair;
    for (auto &decoder : pair) {
        bof3audio_decoder *handle = nullptr;
        check(bof3audio_v1_decoder_open(input, &handle, nullptr));
        decoder.reset(handle);
    }
    return pair;
}

static bof3audio_position position(bof3audio_decoder *decoder)
{
    bof3audio_position value{};
    check(bof3audio_v1_decoder_position(decoder, &value));
    return value;
}

int main(int argc, char **argv) try
{
    if (argc != 3 && argc != 4) {
        std::cerr << "usage: " << argv[0] << " REQUEST_JSON SOURCE [SECOND_SOURCE] > PCM16\n";
        return 2;
    }
    require(bof3audio_v1_abi_version() == BOF3AUDIO_ABI_VERSION);
    auto pair = open_pair(argc, argv);
    auto *first = pair[0].get();
    auto *second = pair[1].get();
    bof3audio_format format{};
    check(bof3audio_v1_decoder_format(first, &format));
    require(format.channels == 2 && format.order == BOF3AUDIO_LEFT_RIGHT && format.sample_rate > 0);
    std::array<int16_t, 2 * 4093> buffer;
    buffer.fill(-1324);
    bof3audio_block block{};
    check(bof3audio_v1_decoder_read(first, 441, nullptr, 0, &block));
    require(block.required_frames == 441 && block.frames == 0);
    check(bof3audio_v1_decoder_read(first, 441, buffer.data(), 440, &block),
          BOF3AUDIO_INSUFFICIENT_CAPACITY);
    require(block.required_frames == 441 && position(first).frame == 0);
    check(bof3audio_v1_decoder_read(first, UINT64_MAX, nullptr, 0, &block), BOF3AUDIO_INVALID_INPUT);
    check(bof3audio_v1_decoder_read(first, 1, buffer.data(), UINT64_MAX, &block), BOF3AUDIO_INVALID_INPUT);
    check(bof3audio_v1_decoder_read(first, 1, nullptr, 1, &block), BOF3AUDIO_INVALID_INPUT);
    check(bof3audio_v1_decoder_read(first, 1, reinterpret_cast<int16_t *>(&block), 1, &block),
          BOF3AUDIO_INVALID_INPUT);
    require(std::all_of(buffer.begin(), buffer.end(), [](int16_t i) { return i == -1324; }));
    std::vector<int16_t> pcm;
    for (uint64_t request = 441;; request = 4093) {
        buffer.fill(-1324);
        check(bof3audio_v1_decoder_read(first, request, buffer.data(), request, &block));
        require(block.frames <= request && (block.end || block.frames == request));
        auto last = buffer.begin() + 2 * block.frames;
        require(std::all_of(last, buffer.end(), [](int16_t i) { return i == -1324; }));
        pcm.insert(pcm.end(), buffer.begin(), last);
        if (block.end) break;
    }
    const auto end = position(first);
    require(end.end_known && end.end_frame == end.frame && end.frame == pcm.size() / 2 && end.frame > 1);
    check(bof3audio_v1_decoder_read(first, 1, buffer.data(), 1, &block));
    require(block.end && block.frames == 0);
    for (uint64_t frame : std::array<uint64_t, 3>{end.frame / 2, end.frame - 1, 1}) {
        check(bof3audio_v1_decoder_seek(first, frame));
        require(position(first).frame == frame);
        check(bof3audio_v1_decoder_read(first, 97, buffer.data(), 97, &block));
        require(block.frames == std::min<uint64_t>(end.frame - frame, 97));
        require(std::equal(buffer.begin(), buffer.begin() + 2 * block.frames, pcm.begin() + 2 * frame));
    }
    check(bof3audio_v1_decoder_restart(first));
    require(position(first).frame == 0);
    check(bof3audio_v1_decoder_seek(first, UINT64_MAX), BOF3AUDIO_INVALID_SEEK);
    require(position(first).frame == 0);
    bof3audio_buffer detail{};
    check(bof3audio_v1_decoder_error(first, &detail));
    std::vector<uint8_t> error(detail.size);
    detail = {error.data(), error.size(), 0};
    check(bof3audio_v1_decoder_error(first, &detail));
    require(!error.empty() && error.front() == '{');
    pair[0].reset();
    require(position(second).frame == 0);
    check(bof3audio_v1_decoder_read(second, 4093, buffer.data(), 4093, &block));
    require(block.frames == std::min<uint64_t>(end.frame, 4093));
    require(std::equal(buffer.begin(), buffer.begin() + 2 * block.frames, pcm.begin()));
    std::cout.write(reinterpret_cast<const char *>(pcm.data()),
                    static_cast<std::streamsize>(pcm.size() * sizeof(int16_t)));
    return std::cout.flush() ? 0 : 1;
}
catch (const std::exception &error)
{
    std::cerr << error.what() << '\n';
    return 1;
}
