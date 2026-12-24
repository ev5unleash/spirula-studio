// The H.265 parser stays inside its own tables whatever the parameter sets say.

#include "video/CodecDecoder.h"
#include "video/tests/BitWriter.h"

using namespace bits;

namespace {

void ptl(Writer& w, int max_sub) {
    w.u(2, 0).u(1, 0).u(5, 1).zeros(32).zeros(4).zeros(44).u(8, 90);
    if (max_sub > 0) w.zeros(16);   // no sub-layer profile or level, padded to eight
}

Bytes vps(int max_sub) {
    Writer w;
    w.u(4, 0).u(2, 3).u(6, 0).u(3, max_sub).u(1, 1).u(16, 0xFFFF);
    ptl(w, max_sub);
    w.u(1, 0).ue(4).ue(0).ue(0).u(1, 0);
    return w.nal({32 << 1, 1});
}

struct SpsOpts {
    uint32_t id = 0, width = 320, height = 240;
    int      max_sub = 0;
    uint32_t long_term = 0;   // num_long_term_ref_pics_sps
    uint32_t cpb_cnt = 0;     // non-zero adds VUI timing with HRD parameters
};

Bytes sps(const SpsOpts& o = {}) {
    Writer w;
    w.u(4, 0).u(3, o.max_sub).u(1, 1);
    ptl(w, o.max_sub);
    w.ue(o.id).ue(1).ue(o.width).ue(o.height).u(1, 0).ue(0).ue(0).ue(4);
    w.u(1, 0).ue(4).ue(0).ue(0);                       // DPB of the top sub-layer
    w.ue(0).ue(3).ue(0).ue(3).ue(0).ue(0).zeros(4).ue(0);
    w.u(1, o.long_term ? 1 : 0);
    if (o.long_term) {
        w.ue(o.long_term);
        for (uint32_t i = 0; i < o.long_term && i < 32; ++i) w.u(8, i).u(1, 1);
    }
    w.zeros(2).u(1, o.cpb_cnt ? 1 : 0);
    if (o.cpb_cnt) {
        w.zeros(8).u(1, 1).u(32, 1).u(32, 30).u(1, 0).u(1, 1);
        w.u(1, 1).u(1, 0).u(1, 0).zeros(4 + 4 + 15);   // NAL HRD only
        w.u(1, 1).ue(0).ue(o.cpb_cnt - 1);
        for (uint32_t i = 0; i < o.cpb_cnt && i < 33; ++i) w.ue(0).ue(0).u(1, 0);
        w.u(1, 0);
    }
    w.u(1, 0);
    return w.nal({33 << 1, 1});
}

Bytes pps(uint32_t sps_id, uint32_t id = 0) {
    Writer w;
    w.ue(id).ue(sps_id).zeros(7).ue(0).ue(0).ue(0).zeros(3).ue(0).ue(0).zeros(10).ue(0).zeros(2);
    return w.nal({34 << 1, 1});
}

Bytes idr(uint32_t pps_id = 0) {
    Writer w;
    w.u(1, 1).u(1, 0).ue(pps_id).ue(2);
    return w.nal({19 << 1, 1});
}

// A trailing picture whose one long-term entry is number `lt_idx` of the SPS's three.
Bytes trail_lt(uint32_t lt_idx) {
    Writer w;
    w.u(1, 1).ue(0).ue(2).u(8, 1).u(1, 0).ue(0).ue(0).ue(1).ue(0).u(2, lt_idx).u(1, 0);
    return w.nal({1 << 1, 1});
}

video::TrackInfo track(const std::vector<Bytes>& nals) {
    Bytes cfg(22, 0);
    cfg.push_back(uint8_t(nals.size()));
    for (const Bytes& n : nals) cfg = cfg + Bytes{uint8_t((n[0] >> 1) & 0x3f), 0, 1} + sized16(n);
    video::TrackInfo t;
    t.codec = video::Codec::H265;
    t.codec_config = cfg;
    return t;
}

struct Decoder {
    std::unique_ptr<video::CodecDecoder> d = video::make_codec_decoder(video::Codec::H265);
    std::vector<uint8_t> stream;
    std::vector<uint32_t> offsets;
    video::PictureInfo info;
    std::string error;

    bool decode(const Bytes& au) {
        return d->decodeFrame(au.data(), au.size(), 4, stream, offsets, info, error);
    }
};

void rejected(const char* name, const std::vector<Bytes>& nals, const char* want) {
    run(name, [&] {
        Decoder dec;
        const bool ok = dec.d->init(track(nals), dec.error);
        check(name, !ok && dec.error.find(want) != std::string::npos, ok ? "accepted" : dec.error);
    });
}

}  // namespace

int main(int argc, char** argv) {
    if (argc > 2) only = argv[2];

    run("valid stream", [] {
        Decoder dec;
        SpsOpts o;
        o.long_term = 3;
        o.cpb_cnt = 32;
        bool ok = dec.d->init(track({vps(0), sps(o), pps(0)}), dec.error) &&
                  dec.decode(sample(idr()));
        if (ok) dec.d->commitFrame();
        ok = ok && dec.decode(sample(trail_lt(2)));
        check("valid stream", ok, dec.error);
    });

    SpsOpts lt;
    lt.long_term = 33;
    rejected("33 long-term pictures", {sps(lt)}, "long-term");

    run("long-term index past the SPS list", [] {
        Decoder dec;
        SpsOpts o;
        o.long_term = 3;
        bool ok = dec.d->init(track({sps(o), pps(0)}), dec.error) && dec.decode(sample(idr()));
        if (ok) dec.d->commitFrame();
        const bool accepted = ok && dec.decode(sample(trail_lt(3)));
        check("long-term index past the SPS list",
              ok && !accepted && dec.error.find("long-term") != std::string::npos,
              accepted ? "accepted" : dec.error);
    });

    SpsOpts sub;
    sub.max_sub = 7;
    rejected("8 sub-layers in the SPS", {sps(sub)}, "sub-layers");
    rejected("8 sub-layers in the VPS", {vps(7), sps()}, "sub-layers");

    SpsOpts big;   // id 0, twice the size of the set beside it
    big.width = 640;
    big.height = 480;
    SpsOpts one;
    one.id = 1;

    run("unused extra SPS", [&] {
        Decoder dec;
        const bool ok = dec.d->init(track({sps(one), sps(big), pps(1)}), dec.error) &&
                        dec.d->format().width == 320 && dec.decode(sample(idr()));
        check("unused extra SPS", ok && dec.d->format().width == 320,
              dec.error + " width " + std::to_string(dec.d->format().width));
    });

    run("format follows the slice's SPS", [&] {
        Decoder dec;
        const bool ok =
            dec.d->init(track({sps(big), sps(one), pps(1), pps(0, 1)}), dec.error) &&
            dec.d->format().width == 320 && dec.decode(sample(idr(1)));
        check("format follows the slice's SPS", ok && dec.d->format().width == 640,
              dec.error + " width " + std::to_string(dec.d->format().width));
    });

    SpsOpts hrd;
    hrd.cpb_cnt = 0xFFFFFFFFu;
    rejected("HRD with 4e9 buffers", {sps(hrd)}, "HRD");

    run("late PPS names a missing SPS", [] {
        Decoder dec;
        const bool ok = dec.d->init(track({sps(), pps(0)}), dec.error) &&
                        dec.decode(sample(idr()) + sample(pps(5)));
        check("late PPS names a missing SPS",
              !ok && dec.error.find("unknown SPS") != std::string::npos,
              ok ? "accepted" : dec.error);
    });
    return failures ? 1 : 0;
}
