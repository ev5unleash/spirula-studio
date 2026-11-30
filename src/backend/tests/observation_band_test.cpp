#include "app/EvalMetrics.h"
#include "data/Json.h"
#include "external/stb_image.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
void require(bool value, const char* what) { if (!value) throw std::runtime_error(what); }
void analytic() {
    constexpr int H = 160, W = 192;
    std::vector<uint8_t> gt(H*W*3), half(gt.size()), shifted(gt.size()), mask(H*W,255);
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
        const uint8_t value = (uint8_t)(2*((x*13+y*7+(x*y)%37)%128));
        for (int c = 0; c < 3; ++c) {
            gt[(y*W+x)*3+c] = value;
            half[(y*W+x)*3+c] = value/2;
        }
    }
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x)
        for (int c = 0; c < 3; ++c) shifted[(y*W+x)*3+c] = gt[(y*W+(x+5)%W)*3+c];
    auto identity = spirula::image_band_metrics(gt.data(),gt.data(),H,W,mask.data());
    auto attenuation = spirula::image_band_metrics(gt.data(),half.data(),H,W,mask.data());
    auto displacement = spirula::image_band_metrics(gt.data(),shifted.data(),H,W,mask.data());
    for (int b = 0; b < 4; ++b) {
        require(identity[b].valid && std::abs(identity[b].gain-1)<1e-10 &&
            identity[b].normalized_error == 0 && std::abs(identity[b].correlation-1)<1e-10,
            "identity band metric is not a perfect valid match");
        require(attenuation[b].valid && std::abs(attenuation[b].gain-.5)<1e-10 &&
            std::abs(attenuation[b].normalized_error-.25)<1e-10, "uniform attenuation is not measured at the specified gain");
        require(displacement[b].valid && displacement[b].normalized_error > 0 &&
            displacement[b].correlation < .9999, "displacement incorrectly passes as identity");
    }
    mask[(H/2)*W+W/2] = 0;
    auto eroded = spirula::image_band_metrics(gt.data(),gt.data(),H,W,mask.data());
    require(eroded[0].support == H*W-65*65, "whole-image mask erosion is not a 65px square");
    eroded = spirula::image_band_metrics(gt.data(),gt.data(),H,W,mask.data(),33);
    require(eroded[0].support == H*W-33*33, "region mask erosion is not a 33px square");
    std::fill(mask.begin(),mask.end(),0);
    auto empty = spirula::image_band_metrics(gt.data(),gt.data(),H,W,mask.data());
    std::fill(half.begin(),half.end(),127);
    auto constant = spirula::image_band_metrics(gt.data(),half.data(),H,W);
    auto zero_gt = spirula::image_band_metrics(half.data(),gt.data(),H,W);
    for (int b = 0; b < 4; ++b)
        require(!empty[b].valid && !constant[b].valid && !zero_gt[b].valid,
                "empty or degenerate band was marked valid");
    // libpng truncates pure green's BT.601 gray to 149, not round(149.685)=150.
    std::vector<uint8_t> green(gt.size(),0), gray(gt.size());
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
        const bool stripe = ((x/11+y/17)&1) != 0;
        green[(y*W+x)*3+1] = stripe ? 255 : 0;
        for (int c = 0; c < 3; ++c) gray[(y*W+x)*3+c] = stripe ? 149 : 0;
    }
    const auto colored = spirula::image_band_metrics(green.data(),gray.data(),H,W);
    for (const auto& band : colored)
        require(band.valid && std::abs(band.gain-1)<1e-10 && band.normalized_error==0,
                "PNG grayscale conversion drifted from the o1/libpng convention");
    // Radius exceeds image height: reflect101 must fold repeatedly, not index outside.
    const auto thin = spirula::image_band_metrics(gt.data(),gt.data(),1,2000);
    for (const auto& band : thin) require(band.valid && band.normalized_error==0, "thin-image reflect101 failed");
}

const JsonValue& field(const JsonValue& value, const std::string& key) {
    const auto* found = value.find(key);
    if (!found) throw std::runtime_error("Missing stored reference field: " + key);
    return *found;
}

void stored_pair(char** argv) {
    auto load = [](const char* path, int channels, int& W, int& H) {
        int C = 0;
        std::unique_ptr<stbi_uc, void(*)(void*)> pixels(stbi_load(path,&W,&H,&C,channels),stbi_image_free);
        if (!pixels) throw std::runtime_error(std::string("Cannot decode stored PNG: ")+path);
        return std::vector<uint8_t>(pixels.get(),pixels.get()+(size_t)W*H*channels);
    };
    int W=0,H=0,pW=0,pH=0,mW=0,mH=0;
    const auto gt = load(argv[2],3,W,H), prediction = load(argv[3],3,pW,pH);
    const auto mask = load(argv[4],1,mW,mH);
    require(W==pW && H==pH && W==mW && H==mH,"stored pair shape mismatch");
    const auto reference = json_parse_file(argv[5]);
    const auto& expected = field(field(field(field(reference,"views"),argv[6]),argv[7]),"bands");
    const auto actual = spirula::image_band_metrics(gt.data(),prediction.data(),H,W,mask.data());
    int low=1;
    for (const auto& band : actual) {
        const auto& saved = field(expected,std::to_string(low)+"-"+std::to_string(low*2));
        require(band.valid,"stored pair has an invalid band");
        require(std::abs(band.gain-field(saved,"gain").as_double())<2e-4 &&
                std::abs(band.correlation-field(saved,"corr").as_double())<2e-4,
                "native bands disagree with stored o1.py specification output");
        low *= 2;
    }
}
}

int main(int argc, char** argv) {
    try {
        if (argc == 1) analytic();
        else if (argc == 8 && std::string(argv[1]) == "--stored-pair") stored_pair(argv);
        else throw std::runtime_error("usage: observation_band_test [--stored-pair gt.png pred.png mask.png scores.json view arm]");
    } catch (const std::exception& e) { std::fprintf(stderr,"%s\n",e.what()); return 1; }
    std::puts("observation_band_test passed");
}
