// The AV1 parser reads no byte past the record or packet it was given.

#include "video/CodecDecoder.h"
#include "video/tests/BitWriter.h"

using namespace bits;

namespace {

// Sequence header OBU payload, reduced still picture form.
Bytes sequence(uint32_t width, uint32_t height) {
    Writer w;
    w.u(3, 0).u(1, 1).u(1, 1).u(5, 0).u(4, 15).u(4, 15).u(16, width - 1).u(16, height - 1);
    w.zeros(3).zeros(3).zeros(3).u(1, 0).u(2, 0).u(1, 0).u(1, 0);
    w.u(8, 0x80);
    return w.out;
}

Bytes obu(uint8_t type, const Bytes& body) {
    return Bytes{uint8_t(type << 3 | 2), uint8_t(body.size())} + body;
}

// Sequence header with the extension bit and no size field: two header bytes.
constexpr uint8_t kShortObu = 0x0C;
const Bytes kRecord = {0x81, 0, 0, 0};

struct Decoder {
    std::unique_ptr<video::CodecDecoder> d = video::make_codec_decoder(video::Codec::AV1);
    std::vector<uint8_t> stream;
    std::vector<uint32_t> offsets;
    video::PictureInfo info;
    std::string error;

    bool decode(const Bytes& packet) {
        return d->decodeFrame(packet.data(), packet.size(), 0, stream, offsets, info, error);
    }
};

}  // namespace

int main(int argc, char** argv) {
    if (argc > 2) only = argv[2];

    // In both short cases a sequence header sits where an overrun would read it.
    run("record ends inside an OBU header", [] {
        Decoder dec;
        video::TrackInfo t;
        t.codec = video::Codec::AV1;
        t.codec_config = kRecord + Bytes{kShortObu, 0} + sequence(640, 480);
        t.codec_config.resize(kRecord.size() + 1);
        const bool ok = dec.d->init(t, dec.error);
        check("record ends inside an OBU header",
              !ok && dec.error.find("no sequence header") != std::string::npos,
              ok ? "read past the record" : dec.error);
    });

    run("packet ends inside an OBU header", [] {
        Decoder dec;
        video::TrackInfo t;
        t.codec = video::Codec::AV1;
        t.codec_config = kRecord + obu(1, sequence(320, 240));
        const bool ok = dec.d->init(t, dec.error) && dec.d->format().width == 320;
        dec.decode(obu(15, sequence(640, 480)));   // padding
        dec.decode({kShortObu});
        check("packet ends inside an OBU header", ok && dec.d->format().width == 320,
              dec.error + " width " + std::to_string(dec.d->format().width));
    });
    return failures ? 1 : 0;
}
