// The H.264 parser stays inside its own tables whatever the parameter sets say.

#include "video/CodecDecoder.h"
#include "video/tests/BitWriter.h"

using namespace bits;

namespace {

Bytes sps(uint32_t id, uint32_t width_mbs, uint32_t height_mbs, uint32_t poc_cycle = 0) {
    Writer w;
    w.u(8, 66).u(8, 0).u(8, 30).ue(id).ue(0);          // profile, level, id, frame_num bits
    if (poc_cycle) {
        w.ue(1).u(1, 0).ue(0).ue(0).ue(poc_cycle);     // POC type 1
        for (uint32_t i = 0; i < poc_cycle && i < 256; ++i) w.ue(0);
    } else {
        w.ue(0).ue(0);                                 // POC type 0
    }
    w.ue(1).u(1, 0).ue(width_mbs - 1).ue(height_mbs - 1);
    w.u(1, 1).u(1, 1).u(1, 0).u(1, 0);                 // frames only, 8x8, no crop, no VUI
    return w.nal({0x67});
}

Bytes pps(uint32_t id, uint32_t sps_id) {
    Writer w;
    w.ue(id).ue(sps_id).u(1, 0).u(1, 0).ue(0).ue(0).ue(0).u(1, 0).u(2, 0);
    w.ue(0).ue(0).ue(0).u(1, 0).u(1, 0).u(1, 0);
    return w.nal({0x68});
}

Bytes idr(uint32_t pps_id) {
    Writer w;
    w.ue(0).ue(7).ue(pps_id).u(4, 0).ue(0).u(4, 0).u(1, 0).u(1, 0);
    return w.nal({0x65});
}

video::TrackInfo track(const std::vector<Bytes>& spss, const std::vector<Bytes>& ppss) {
    Bytes cfg = {1, 66, 0, 30, 0xFF, uint8_t(0xE0 | spss.size())};
    for (const Bytes& s : spss) cfg = cfg + sized16(s);
    cfg.push_back(uint8_t(ppss.size()));
    for (const Bytes& p : ppss) cfg = cfg + sized16(p);
    video::TrackInfo t;
    t.codec = video::Codec::H264;
    t.codec_config = cfg;
    return t;
}

struct Decoder {
    std::unique_ptr<video::CodecDecoder> d = video::make_codec_decoder(video::Codec::H264);
    std::vector<uint8_t> stream;
    std::vector<uint32_t> offsets;
    video::PictureInfo info;
    std::string error;

    bool decode(const Bytes& au) {
        return d->decodeFrame(au.data(), au.size(), 4, stream, offsets, info, error);
    }
};

}  // namespace

int main(int argc, char** argv) {
    if (argc > 2) only = argv[2];
    const Bytes base = sps(0, 20, 15);

    run("parameter set replaced after the slice", [&] {
        Decoder dec;
        const bool ok = dec.d->init(track({base}, {pps(0, 0)}), dec.error) &&
                        dec.decode(sample(idr(0)) + sample(sps(0, 20, 15)));
        if (ok) dec.d->commitFrame();
        check("parameter set replaced after the slice", ok, dec.error);
    });

    for (uint32_t cycle : {256u, 0x10000000u}) {
        run("POC cycle too long", [&] {
            Decoder dec;
            const bool ok = dec.d->init(track({sps(0, 20, 15, cycle)}, {pps(0, 0)}), dec.error);
            check("POC cycle too long",
                  !ok && dec.error.find("POC cycle") != std::string::npos,
                  ok ? "accepted" : dec.error);
        });
    }

    run("unused extra SPS", [&] {
        Decoder dec;
        const bool ok = dec.d->init(track({sps(1, 20, 15), sps(0, 40, 30)}, {pps(0, 1)}),
                                    dec.error) &&
                        dec.d->format().width == 320 && dec.decode(sample(idr(0)));
        check("unused extra SPS", ok && dec.d->format().width == 320,
              dec.error + " width " + std::to_string(dec.d->format().width));
    });

    run("format follows the slice's SPS", [&] {
        Decoder dec;
        const bool ok =
            dec.d->init(track({base, sps(1, 40, 30)}, {pps(0, 0), pps(1, 1)}), dec.error) &&
            dec.d->format().width == 320 && dec.decode(sample(idr(1)));
        check("format follows the slice's SPS", ok && dec.d->format().width == 640,
              dec.error + " width " + std::to_string(dec.d->format().width));
    });
    return failures ? 1 : 0;
}
