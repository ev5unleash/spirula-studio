#pragma once

#include "data/DatasetParser.h"
#include "data/JsonWrite.h"
#include "i18n/catalog/Data.h"
#include <algorithm>
#include <set>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace ckpt {

inline std::string canonical_json(const JsonValue& value) {
    JsonWriter w;
    json_write(w, value);
    return w.str();
}

inline std::string dataset_identity(const ParsedDataset& ds, const PostSplitCameras& post) {
    if (ds.image_keys.size() != (size_t)ds.num_cameras ||
        ds.camera_ids.size() != ds.image_keys.size() ||
        ds.source_groups.size() != ds.image_keys.size())
        throw std::runtime_error("Checkpoint identity: incomplete physical-image catalog");
    if (post.physical_indices.size() != post.post_faces.size() ||
        post.post_widths.size() != post.post_faces.size() ||
        post.post_heights.size() != post.post_faces.size())
        throw std::runtime_error("Checkpoint identity: incomplete split-face descriptors");
    // FNV-1a over exact, typed calibration bytes; independent of dataset location.
    uint64_t hash = 14695981039346656037ull;
    auto bytes = [&](const auto& values) {
        const auto* p = reinterpret_cast<const unsigned char*>(values.data());
        for (size_t i = 0; i < values.size() * sizeof(values[0]); ++i) {
            hash ^= p[i]; hash *= 1099511628211ull;
        }
    };
    bytes(ds.camera_ids); bytes(ds.widths); bytes(ds.heights);
    bytes(ds.camera_models); bytes(ds.camera_distortions);
    bytes(ds.c2w); bytes(ds.intrins); bytes(ds.dist_coeffs);
    bytes(ds.exif_quarter_turns);
    for (const auto& source : ds.redistort) {
        const std::array<int32_t, 1> model{source.source_model};
        bytes(model);
        const std::array<float, 16> params = [&] {
            std::array<float, 16> p{};
            std::copy_n(source.params, 16, p.begin());
            return p;
        }();
        bytes(params);
    }
    bytes(post.viewmats); bytes(post.intrins); bytes(post.dist_coeffs);
    bytes(post.face_axes); bytes(post.post_models); bytes(post.post_distortions);
    std::ostringstream hex;
    hex << std::hex << std::setw(16) << std::setfill('0') << hash;
    JsonWriter w;
    w.object().field("version", 1).field("calibration_hash", hex.str());
    w.key("images").array();
    for (size_t i = 0; i < ds.image_keys.size(); ++i)
        w.object().field("key", ds.image_keys[i]).field("camera_id", ds.camera_ids[i])
            .field("source_group", ds.source_groups[i]).end();
    w.end().key("faces").array();
    for (size_t i = 0; i < post.post_faces.size(); ++i)
        w.object().field("physical", post.physical_indices[i]).field("face", post.post_faces[i])
            .field("width", post.post_widths[i]).field("height", post.post_heights[i]).end();
    w.end().end();
    return w.str();
}

// Validate before restoring any bytes. Only archives without correction tensors
// may omit metadata and start newly enabled corrections from initialized values.
inline void validate_dataset_identity(const JsonValue& state, const std::string& expected,
                                      const std::string& corrections,
                                      const std::set<std::string>& members = {}) {
    const bool has_corrections = std::any_of(members.begin(), members.end(), [](const auto& name) {
        return name.rfind("eng.blur.", 0) == 0 || name.rfind("eng.pose.", 0) == 0;
    });
    if (has_corrections) {
        for (const char* field : {"dataset_identity", "corrections"})
            if (!state.find(field))
                throw std::runtime_error(spirula::i18n::format(
                    spirula::i18n::msg::data::checkpoint_metadata_missing, {field}));
    }
    if (const auto* saved = state.find("dataset_identity")) {
        if (expected.empty() || canonical_json(*saved) != canonical_json(json_parse(expected)))
            throw std::runtime_error(spirula::i18n::msg::data::checkpoint_identity_mismatch.get());
    }
    if (const auto* saved = state.find("corrections")) {
        if (canonical_json(*saved) != canonical_json(json_parse(corrections)))
            throw std::runtime_error(spirula::i18n::msg::data::checkpoint_corrections_mismatch.get());
    }
}

inline void validate_correction_payloads(const JsonValue& state,
                                         const std::set<std::string>& members) {
    const auto* corrections = state.find("corrections");
    const auto* full = state.find("full_resume");
    if (!corrections || !full || !(full->as_bool() || full->as_int() != 0)) return;
    const auto* buffers = corrections->find("buffers");
    if (!buffers) return;
    if (!buffers->is_array())
        throw std::runtime_error(spirula::i18n::msg::data::checkpoint_buffers_invalid.get());
    for (const auto& buffer : buffers->arr) {
        if (buffer.type != JsonValue::Type::String || buffer.str.empty() ||
            !members.count(buffer.str + ".npy"))
            throw std::runtime_error(spirula::i18n::format(spirula::i18n::msg::data::checkpoint_payload_missing, {buffer.as_string()}));
    }
}

} // namespace ckpt
