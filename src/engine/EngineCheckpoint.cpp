// Engine checkpoint save.
//   * splat.ply -- inference artifact (filtered, dequantized Gaussians).
//   * state.tar -- resume payload: a zero-dep ustar of state.json + one flat
//     typed .npy per saved pool buffer, selected by SaveClass metadata:
//       full_dump=false -> Always slots (appearance/inference params)
//       full_dump=true  -> Always + Resume (world raw + all optimizer state)
//     The dump is metadata-driven (DevicePool::saved) so it can never fall out
//     of sync with the buffer set, and it copies device->host in chunks with no
//     extra device memory.

#include "engine/Engine.h"
#include "engine/EngineInternal.h"
#include "engine/EngineState.h"

#include "checkpoint/SplatPly.h"
#include "checkpoint/DatasetIdentity.h"
#include "core/CheckpointIO.h"
#include "external/npy.hpp"
#include "data/Json.h"
#include "i18n/catalog/Data.h"
#include <algorithm>
#include <cstring>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>


namespace {

namespace fs = std::filesystem;

static void _ckpt_mkdir(const fs::path& p) {
    std::error_code ec;
    fs::create_directories(p, ec);
    if (ec) throw std::runtime_error("create_directories failed: " + p.string() + " (" + ec.message() + ")");
}

// D->H copy into a freshly sized host buffer.
template<typename T>
static std::vector<T> _ckpt_d2h(const T* d_ptr, size_t n) {
    std::vector<T> host(n);
    if (n > 0 && d_ptr != nullptr) {
        backend::memcpy_sync(host.data(), d_ptr, n * sizeof(T), backend::MemcpyKind::DeviceToHost);
    }
    return host;
}

// Save a device-side buffer of `numel` elements as a .npy with the given shape.
template<typename Scalar>
static void _ckpt_save_npy(const fs::path& path, const Scalar* d_ptr, size_t numel,
                           const npy::shape_t& shape) {
    if (d_ptr == nullptr || numel == 0) return;
    auto host = _ckpt_d2h<Scalar>(d_ptr, numel);
    npy::npy_data_ptr<Scalar> data{host.data(), shape, false};
    npy::write_npy(path.string(), data);
}

template<typename T>
static npy::shape_t _ckpt_shape_5d(const DeviceTensor5D<T>& t) {
    return {
        (unsigned long)t.template size<0>(),
        (unsigned long)t.template size<1>(),
        (unsigned long)t.template size<2>(),
        (unsigned long)t.template size<3>(),
        (unsigned long)t.template size<4>(),
    };
}

// Runtime + validation manifest embedded in state.tar. JSON. Holds only what
// the loader needs that config.json cannot supply (cur_num_splats, active SH
// bands, allocated appearance dims) plus fields to fail-fast on a config /
// checkpoint mismatch. Deliberately NOT a config duplicate.
static std::string _build_state_json(EngineState& s, int step, bool full) {
    std::ostringstream j;
    auto b = [](bool v) { return v ? 1 : 0; };
    j << "{\n";
    j << "  \"format_version\": 1,\n";
    j << "  \"full_resume\": " << b(full) << ",\n";
    if (!s.dataset_identity_json.empty())
        j << "  \"dataset_identity\": " << s.dataset_identity_json << ",\n";
    j << "  \"corrections\": " << s.correction_manifest_json << ",\n";
    j << "  \"quant_codec\": \"joint_u_log_sqrt_g2_v1\",\n";
    j << "  \"quant_block_size\": 256,\n";
    j << "  \"quant_eps\": 1e-15,\n";
    j << "  \"step\": " << step << ",\n";
    j << "  \"primitive\": \"" << s.primitive << "\",\n";
    j << "  \"cur_num_splats\": " << s.cur_num_splats << ",\n";
    j << "  \"max_num_splats\": " << s.max_num_splats << ",\n";
    j << "  \"num_sh\": " << s.num_sh << ",\n";
    j << "  \"sh_degree\": " << s.sh_degree << ",\n";
    j << "  \"sb_lobes\": " << s.sb_lobes << ",\n";
    j << "  \"packed\": " << b(s.packed) << ",\n";
    j << "  \"sh_optim_bits\": " << s.optim.sh_optim_bits << ",\n";
    j << "  \"sh_value_bits\": " << s.world.sh_value_bits << ",\n";
    j << "  \"non_sh_optim_bits\": " << s.optim.non_sh_optim_bits << ",\n";
    // Reflects the ACTUAL allocated optimizer-state layout (FPBO vs regular).
    // The loader sets this before _ensure_optim_state so the restore targets
    // match the saved slot set.
    j << "  \"use_fused_proj_bwd_optim\": " << b(s.optim.fused_state_active) << ",\n";
    j << "  \"use_per_splat_bias_correction\": "
      << b(s.optim.use_per_splat_bias_correction) << ",\n";
    j << "  \"camera\": {\"num\": " << s.camera.num
      << ", \"width\": " << s.camera.width
      << ", \"height\": " << s.camera.height
      << ", \"model\": \"" << s.camera.model_str << "\"},\n";
    // Bilagrid channels. `type`/`C` only exist on the RGB struct, so they are
    // passed in explicitly (nullptr for depth/normal) to keep the lambda generic.
    auto emit_bg = [&](const char* key, auto& bg, const std::string* type, int C) {
        j << "  \"" << key << "\": {\"enabled\": " << b(bg.enabled);
        if (bg.enabled) {
            if (type) j << ", \"type\": \"" << *type << "\", \"C\": " << C;
            j << ", \"L\": " << bg.grids.template size<1>()
              << ", \"H\": " << bg.grids.template size<2>()
              << ", \"W\": " << bg.grids.template size<3>()
              << ", \"optim_bits\": " << bg.optim_bits
              << ", \"value_bits\": " << bg.value_bits
              << ", \"use_adagrad\": " << b(bg.use_adagrad);
        }
        j << "},\n";
    };
    emit_bg("bilagrid_rgb",    s.bilagrid_rgb,    &s.bilagrid_rgb.type, s.bilagrid_rgb.C);
    emit_bg("bilagrid_depth",  s.bilagrid_depth,  nullptr, 0);
    emit_bg("bilagrid_normal", s.bilagrid_normal, nullptr, 0);
    j << "  \"ppisp\": {\"enabled\": " << b(s.ppisp.enabled);
    if (s.ppisp.enabled)
        j << ", \"param_type\": \"" << s.ppisp.param_type << "\""
          << ", \"num_params\": " << s.ppisp.num_params
          << ", \"use_adagrad\": " << b(s.ppisp.use_adagrad);
    j << "}\n}\n";
    return j.str();
}

// --- Minimal extractors for our own flat state.json (top-level keys only,
//     which are unique, so a first-match find is sufficient). ---
static bool _json_find(const std::string& s, const std::string& key, size_t& vpos) {
    std::string pat = "\"" + key + "\"";
    size_t k = s.find(pat);
    if (k == std::string::npos) return false;
    size_t c = s.find(':', k + pat.size());
    if (c == std::string::npos) return false;
    vpos = c + 1;
    while (vpos < s.size() &&
           (s[vpos] == ' ' || s[vpos] == '\t' || s[vpos] == '\n' || s[vpos] == '\r'))
        ++vpos;
    return true;
}
static int64_t _json_int(const std::string& s, const std::string& key, int64_t def) {
    size_t v;
    if (!_json_find(s, key, v)) return def;
    return (int64_t)std::strtoll(s.c_str() + v, nullptr, 10);
}
static std::string _json_str(const std::string& s, const std::string& key) {
    size_t v;
    if (!_json_find(s, key, v) || s[v] != '"') return "";
    size_t e = s.find('"', v + 1);
    return (e == std::string::npos) ? "" : s.substr(v + 1, e - v - 1);
}

static void _ckpt_restore_payload(std::istream& in, const ckpt::NpyInfo& info,
                                  void* ptr, size_t nbytes, std::vector<char>& stage,
                                  bool verify) {
    ckpt::read_into_device(in, info.data_offset, ptr, nbytes, stage);
    if (!verify) return;
    if (!in) throw std::runtime_error("appearance checkpoint: truncated payload");
    constexpr size_t CHUNK = 16u << 20;
    const size_t chunk = std::min(nbytes, CHUNK);
    stage.resize(2 * chunk);
    in.clear();
    in.seekg((std::streamoff)info.data_offset);
    for (size_t off = 0; off < nbytes; off += chunk) {
        const size_t n = std::min(chunk, nbytes - off);
        in.read(stage.data(), (std::streamsize)n);
        if (!in) throw std::runtime_error("appearance checkpoint: truncated verification payload");
        backend::memcpy_sync(stage.data() + chunk, (const char*)ptr + off, n,
                             backend::MemcpyKind::DeviceToHost);
        if (std::memcmp(stage.data(), stage.data() + chunk, n) != 0)
            throw std::runtime_error("appearance checkpoint: restored bytes differ from archive");
    }
}

} // anon namespace


void engine_set_dataset_identity(const std::string& identity_json) {
    const auto identity = json_parse(identity_json);
    if (!identity.is_object()) throw std::runtime_error("Dataset identity must be an object");
    engine().dataset_identity_json = ckpt::canonical_json(identity);
}

void engine_set_correction_manifest(const std::string& manifest_json) {
    const auto manifest = json_parse(manifest_json);
    if (!manifest.is_object()) throw std::runtime_error("Correction manifest must be an object");
    engine().correction_manifest_json = ckpt::canonical_json(manifest);
}

void engine_save_correction_summary(const std::string& output_dir) {
    if (!engine().observation_blur.enabled && !engine().pose.enabled) return;
    const auto summary = engine_correction_summary();
    if (summary.sigma.empty() && summary.pose_steps.empty()) return;
    JsonWriter w;
    w.object().field("indexing", "canonical_post_camera")
        .field("sigma_units", "loaded_observation_pixels");
    if (!summary.sigma.empty()) {
        w.key("sigma").array();
        for (float x : summary.sigma) w.value(x);
        w.end().key("blur_steps").array();
        for (int32_t x : summary.blur_steps) w.value((int)x);
        w.end();
    }
    if (!summary.pose_steps.empty()) {
        w.key("pose_steps").array();
        for (int32_t x : summary.pose_steps) w.value((int)x);
        w.end().key("refined_viewmats").array();
        for (float x : summary.refined_viewmats) w.value(x);
        w.end();
    }
    w.end();
    const auto path = fs::path(output_dir) / "correction_summary.json";
    std::ofstream file(path);
    if (!(file << w.str()))
        throw std::runtime_error(spirula::i18n::format(
            spirula::i18n::msg::data::file_unwritable, {path.string()}));
}

void engine_save_checkpoint(
    std::string output_dir,
    bool full_dump,
    int step
) {
    EngineState& s = engine();

    fs::path out_root(output_dir);
    _ckpt_mkdir(out_root);

    backend::device_synchronize();

    const int64_t N = s.cur_num_splats;
    const int K = s.num_sh;

    // --- D->H copy world splat tensors at s.cur_num_splats ---
    auto h_means        = _ckpt_d2h<float3>(s.world.means.data_ptr(),        (size_t)N);
    auto h_quats        = _ckpt_d2h<float4>(s.world.quats.data_ptr(),        (size_t)N);
    auto h_scales       = _ckpt_d2h<float3>(s.world.scales.data_ptr(),       (size_t)N);
    auto h_opacities    = _ckpt_d2h<float >(s.world.opacities.data_ptr(),    (size_t)N);
    auto h_features_dc  = _ckpt_d2h<float3>(s.world.features_dc.data_ptr(),  (size_t)N);
    // features_sh is stored [max_N, K] contiguous; copying first N rows = N*K float3.
    // When sh_value_bits != 32 the canonical store is the packed buffer
    // (`features_sh_quant{8,16}{,_fpbo}`); decode it on the host into the
    // PLY row directly so we don't pay the ~N*K*12B fp32 staging allocation.
    // The packed copy is ~N*3*K bytes (8-bit) or 2x (16-bit), much smaller
    // than the fp32 staging would be.
    const bool quant_sh_value = (K > 0) && s.world.sh_value_quantize_enabled();
    const int  sh_value_bits  = s.world.sh_value_bits;

    std::vector<float3> h_features_sh;            // fp32 path only
    std::vector<uint8_t> h_value_packed;          // quant path only
    std::vector<float2>  h_value_bounds;          // quant path only
    ShQuantAddr sh_addr{256, 0, 3 * (int64_t)K};  // quant path: cell-block vs fpbo
    if (K > 0 && !quant_sh_value) {
        h_features_sh = _ckpt_d2h<float3>(s.world.features_sh.data_ptr(), (size_t)(N * K));
    } else if (quant_sh_value) {
        // Pick the populated layout. FPBO (per-splat-block) takes precedence
        // since that's what `_ensure_optim_state` allocates when FPBO is on.
        bool fpbo_layout = false;
        const uint8_t* dev_packed = nullptr;
        const float2*  dev_bounds = nullptr;
        int64_t        dev_n_bounds = 0;
        if (sh_value_bits == 8) {
            if (s.world.features_sh_quant8_fpbo.initialized()) {
                dev_packed = s.world.features_sh_quant8_fpbo.packed.data_ptr();
                dev_bounds = s.world.features_sh_quant8_fpbo.bounds.data_ptr();
                dev_n_bounds = s.world.features_sh_quant8_fpbo.n_bounds;
                fpbo_layout = true;
            } else if (s.world.features_sh_quant8.initialized()) {
                dev_packed = s.world.features_sh_quant8.packed.data_ptr();
                dev_bounds = s.world.features_sh_quant8.bounds.data_ptr();
                dev_n_bounds = s.world.features_sh_quant8.n_bounds;
            }
        } else /* sh_value_bits == 16 */ {
            if (s.world.features_sh_quant16_fpbo.initialized()) {
                dev_packed = s.world.features_sh_quant16_fpbo.packed.data_ptr();
                dev_bounds = s.world.features_sh_quant16_fpbo.bounds.data_ptr();
                dev_n_bounds = s.world.features_sh_quant16_fpbo.n_bounds;
                fpbo_layout = true;
            } else if (s.world.features_sh_quant16.initialized()) {
                dev_packed = s.world.features_sh_quant16.packed.data_ptr();
                dev_bounds = s.world.features_sh_quant16.bounds.data_ptr();
                dev_n_bounds = s.world.features_sh_quant16.n_bounds;
            }
        }
        if (dev_packed != nullptr && dev_bounds != nullptr) {
            // Copy only the bytes needed for the first N splats (skip the
            // tail of the over-allocated max_N buffer).
            const int64_t cells_needed =
                fpbo_layout ? sh_fpbo_cells(N, (uint32_t)K) : (int64_t)N * 3 * K;
            const int bytes_per_cell = (sh_value_bits == 8) ? 1 : 2;
            h_value_packed.resize((size_t)(cells_needed * bytes_per_cell));
            backend::memcpy_sync(h_value_packed.data(), dev_packed,
                       (size_t)(cells_needed * bytes_per_cell),
                       backend::MemcpyKind::DeviceToHost);
            sh_addr = sh_quant_addr((uint32_t)K, fpbo_layout ? 0 : 256);
            int64_t n_bounds_needed;
            if (fpbo_layout) {
                n_bounds_needed = (N + 255) / 256;
            } else {
                n_bounds_needed = (cells_needed + 255) / 256;
            }
            // Don't run off the allocated bounds array.
            n_bounds_needed = std::min(n_bounds_needed, dev_n_bounds);
            h_value_bounds.resize((size_t)n_bounds_needed);
            backend::memcpy_sync(h_value_bounds.data(), dev_bounds,
                       (size_t)n_bounds_needed * sizeof(float2),
                       backend::MemcpyKind::DeviceToHost);
        }
    }

    // Decode one SH cell value on the host. Inlined into the PLY write loop
    // below; safe no-op (returns 0) if quant buffers weren't populated.
    auto decode_sh = [&](int64_t splat_i, int j, int ch) -> float {
        if (h_value_packed.empty() || h_value_bounds.empty()) return 0.0f;
        const int64_t cell = sh_addr.cell(sh_addr.base(splat_i), 3 * j + ch);
        const int64_t b_idx = cell / sh_addr.bounds_stride;
        if (b_idx >= (int64_t)h_value_bounds.size()) return 0.0f;
        const float2 mm = h_value_bounds[(size_t)b_idx];
        if (sh_value_bits == 8) {
            const uint8_t q = h_value_packed[(size_t)cell];
            return mm.x + (mm.y - mm.x) * ((float)q * (1.0f / 255.0f));
        } else {
            const uint16_t* p16 = reinterpret_cast<const uint16_t*>(h_value_packed.data());
            const uint16_t q = p16[(size_t)cell];
            return mm.x + (mm.y - mm.x) * ((float)q * (1.0f / 65535.0f));
        }
    };

    // --- Filter mask: NaN/Inf + low-opacity (logit < logit(1/255) ~= -5.5373)
    // + dead scale (densify recycles those, but it stops before the run ends)
    const float OPA_MIN = -5.5373f;
    const float SCALE_MIN = -40.0f;  // == kDeadLogScale, shaders/densify.slang
    auto fin1 = [](float v) { return std::isfinite(v); };
    auto fin3 = [&](const float3& v) { return fin1(v.x) && fin1(v.y) && fin1(v.z); };
    auto fin4 = [&](const float4& v) { return fin1(v.x) && fin1(v.y) && fin1(v.z) && fin1(v.w); };

    std::vector<char> keep((size_t)N, 1);
    int64_t kept = 0, nan_dropped = 0, lowopa_dropped = 0, deadscale_dropped = 0;
    for (int64_t i = 0; i < N; i++) {
        bool ok = fin3(h_means[i]) && fin4(h_quats[i]) && fin3(h_scales[i])
                  && fin1(h_opacities[i]) && fin3(h_features_dc[i]);
        // Quant-decoded SH values are finite by construction (byte to fp32
        // linear interp from finite bounds), so skip the NaN check on that
        // path. The fp32 path still validates each coef.
        if (ok && K > 0 && !quant_sh_value) {
            for (int j = 0; j < K; j++) {
                if (!fin3(h_features_sh[i*K + j])) { ok = false; break; }
            }
        }
        if (!ok) { keep[i] = 0; nan_dropped++; continue; }
        if (h_opacities[i] < OPA_MIN) { keep[i] = 0; lowopa_dropped++; continue; }
        const float3& sc = h_scales[i];
        if (std::max(std::max(sc.x, sc.y), sc.z) <= SCALE_MIN) {
            keep[i] = 0; deadscale_dropped++; continue;
        }
        kept++;
    }

    // --- PLY (binary little-endian), checkpoint/SplatPly.h's layout ---
    ColorBasis basis{0, s.sb_lobes};
    while (ColorBasis::sh_coeffs_of(basis.sh_degree + 1) <= K - basis.sb_coeffs())
        basis.sh_degree++;
    if (basis.coeffs() != K)
        throw std::runtime_error("engine_save_checkpoint: " + std::to_string(K) +
                                 " colour coefficients are no whole SH degree "
                                 "plus " + std::to_string(s.sb_lobes) + " lobes");
    const int vertex_floats = spirula::splat_ply_row_floats(basis);
    fs::path ply_path = out_root / "splat.ply";
    {
        std::ofstream ply(ply_path, std::ios::binary);
        if (!ply) throw std::runtime_error("Failed to open PLY for write: " + ply_path.string());
        ply << spirula::splat_ply_header(kept, basis);

        // Buffer multiple rows per write for throughput.
        constexpr int ROWS_PER_FLUSH = 1024;
        std::vector<float> buf((size_t)vertex_floats * ROWS_PER_FLUSH);
        int rows_in_buf = 0;
        std::vector<float> rest_row((size_t)std::max(K, 1) * 3);
        auto flush = [&]() {
            if (rows_in_buf == 0) return;
            ply.write(reinterpret_cast<const char*>(buf.data()),
                      (std::streamsize)rows_in_buf * vertex_floats * sizeof(float));
            rows_in_buf = 0;
        };
        for (int64_t i = 0; i < N; i++) {
            if (!keep[i]) continue;
            float* row = buf.data() + (size_t)rows_in_buf * vertex_floats;
            int p = 0;
            row[p++] = h_means[i].x; row[p++] = h_means[i].y; row[p++] = h_means[i].z;
            row[p++] = 0.f; row[p++] = 0.f; row[p++] = 0.f;  // nx, ny, nz
            row[p++] = h_features_dc[i].x; row[p++] = h_features_dc[i].y; row[p++] = h_features_dc[i].z;
            if (K > 0) {
                const float* rest = rest_row.data();
                if (quant_sh_value) {
                    for (int j = 0; j < K; j++)
                        for (int ch = 0; ch < 3; ch++)
                            rest_row[(size_t)(j * 3 + ch)] = decode_sh(i, j, ch);
                } else {
                    rest = &h_features_sh[(size_t)(i * K)].x;
                }
                spirula::splat_ply_put_rest(rest, basis, row + p);
                p += 3 * K;
            }
            row[p++] = h_opacities[i];
            row[p++] = h_scales[i].x; row[p++] = h_scales[i].y; row[p++] = h_scales[i].z;
            row[p++] = h_quats[i].x; row[p++] = h_quats[i].y; row[p++] = h_quats[i].z; row[p++] = h_quats[i].w;
            rows_in_buf++;
            if (rows_in_buf == ROWS_PER_FLUSH) flush();
        }
        flush();
    }

    // --- state.tar: metadata-driven resume payload (see file header) ---------
    // Which buffers to serialize: Always (base) or Always+Resume (full resume).
    const SaveClass save_min = full_dump ? SaveClass::Resume : SaveClass::Always;

    std::ofstream tar((out_root / "state.tar").string(), std::ios::binary);
    if (!tar)
        throw std::runtime_error("Failed to open state.tar for write: "
                                 + (out_root / "state.tar").string());

    // state.json -- runtime + validation manifest (config lives in config.json).
    {
        std::string sj = _build_state_json(s, step, full_dump);
        ckpt::tar_write_bytes(tar, "state.json", sj.data(), sj.size());
    }

    // One flat typed .npy per saved pool slot. Chunked D->H copy through a small
    // reusable host buffer -- bounded host RAM, ZERO extra device memory.
    std::vector<char> host_stage;
    for (const auto& sl : DevicePool::global().saved(save_min)) {
        ckpt::tar_write_npy_device(tar, sl.name + ".npy",
                                   sl.ptr, sl.nbytes, sl.dtype_tag, host_stage);
    }
    ckpt::tar_finish(tar);
    engine_save_correction_summary(output_dir);
}


// Requires a configured full-resume skeleton; see docs/training-resume.md.
int engine_load_checkpoint(std::string input_dir, bool restore_projective_depth) {
    EngineState& s = engine();

    fs::path tarpath = fs::path(input_dir) / "state.tar";
    std::ifstream in(tarpath.string(), std::ios::binary);
    if (!in)
        throw std::runtime_error("engine_load_checkpoint: cannot open " + tarpath.string());

    auto members = ckpt::tar_index(in);
    std::string sj;
    for (auto& m : members)
        if (m.name == "state.json") { sj = ckpt::tar_read_member(in, m); break; }
    if (sj.empty())
        throw std::runtime_error("engine_load_checkpoint: state.json missing in "
                                 + tarpath.string());
    auto state = json_parse(sj);
    std::set<std::string> member_names;
    for (const auto& member : members) member_names.insert(member.name);
    // An empty manifest is a genuine feature-off checkpoint. New corrections
    // start at their initialized zero state; enabled manifests remain strict.
    if (const auto* saved = state.find("corrections");
        saved && saved->is_object() && saved->obj.empty()) {
        for (const auto& member : members)
            if (member.name.rfind("eng.blur.", 0) == 0 || member.name.rfind("eng.pose.", 0) == 0)
                throw std::runtime_error("Feature-off checkpoint contains correction tensors");
        state.obj.erase(std::remove_if(state.obj.begin(), state.obj.end(),
            [](const auto& item) { return item.first == "corrections"; }), state.obj.end());
    }
    ckpt::validate_dataset_identity(state, s.dataset_identity_json, s.correction_manifest_json,
                                    member_names);
    ckpt::validate_correction_payloads(state, member_names);

    const int     step          = (int)_json_int(sj, "step", 0);
    const int64_t cur_n         = _json_int(sj, "cur_num_splats", 0);
    const int64_t max_n         = _json_int(sj, "max_num_splats", 0);
    const int     num_sh        = (int)_json_int(sj, "num_sh", 0);
    const int     sh_degree     = (int)_json_int(sj, "sh_degree", 0);
    const int     sb_lobes      = (int)_json_int(sj, "sb_lobes", 0);
    const int     packed        = (int)_json_int(sj, "packed", 0);
    const int     sh_opt_bits   = (int)_json_int(sj, "sh_optim_bits", 32);
    const int     sh_val_bits   = (int)_json_int(sj, "sh_value_bits", 32);
    const int     non_sh_bits   = (int)_json_int(sj, "non_sh_optim_bits", 32);
    const int     bias          = (int)_json_int(sj, "use_per_splat_bias_correction", 0);
    const int     fused         = (int)_json_int(sj, "use_fused_proj_bwd_optim", 0);
    const std::string primitive = _json_str(sj, "primitive");

    // Capacity must match the skeleton, or per-slot byte counts won't line up.
    if (s.max_num_splats != 0 && s.max_num_splats != max_n)
        throw std::runtime_error(
            "engine_load_checkpoint: max_num_splats mismatch (engine "
            + std::to_string(s.max_num_splats) + " vs checkpoint "
            + std::to_string(max_n) + ")");

    // Install runtime scalars + optimizer layout from the checkpoint.
    s.cur_num_splats = cur_n;
    s.max_num_splats = max_n;
    DevicePool::global().set_splat_counts(cur_n, max_n);
    if (s.num_sh != 0 && (s.num_sh != num_sh || s.sb_lobes != sb_lobes))
        throw std::runtime_error(
            "engine_load_checkpoint: colour row mismatch (engine " +
            std::to_string(s.num_sh) + " coefficients, " +
            std::to_string(s.sb_lobes) + " lobes vs checkpoint " +
            std::to_string(num_sh) + ", " + std::to_string(sb_lobes) + ")");
    s.num_sh         = num_sh;
    s.sh_degree      = sh_degree;
    s.sb_lobes       = sb_lobes;
    s.packed         = (packed != 0);
    if (!primitive.empty()) s.primitive = primitive;
    s.optim.use_per_splat_bias_correction = (bias != 0);
    s.optim.use_fused_proj_bwd_optim      = (fused != 0);

    // Force-allocate optimizer + appearance-optimizer state so the restore
    // targets exist. No training step; no-ops for absent components.
    engine_ensure_optim_state(sh_opt_bits, sh_val_bits, non_sh_bits, bias != 0);
    _ensure_bilagrid_optim_state();
    _ensure_ppisp_optim_state();
    _ensure_bg_sh_optim_state();

    // Restore each saved .npy into its pool slot by name.
    std::vector<char> host_stage;
    int restored = 0;
    if (!restore_projective_depth) engine_clear_projective_depth();
    for (auto& m : members) {
        const std::string& fn = m.name;
        if (fn.size() < 4 || fn.compare(fn.size() - 4, 4, ".npy") != 0) continue;
        std::string base = fn.substr(0, fn.size() - 4);

        PoolSlot slot; uint32_t sub;
        if (!parse_saved_name(base, slot, sub))
            throw std::runtime_error("engine_load_checkpoint: unknown slot '" + base + "'");

        if (!restore_projective_depth &&
            (slot == PoolSlot::EngProjectiveState || slot == PoolSlot::EngProjectiveInformation)) continue;
        if (slot == PoolSlot::EngProjectiveState)
            s.projective_state.resize(slot,s.max_num_splats);
        if (slot == PoolSlot::EngProjectiveInformation)
            s.projective_information.resize(slot,s.max_num_splats);

        void*  ptr    = nullptr;
        size_t nbytes = 0;
        if (!DevicePool::global().lookup(slot, sub, ptr, nbytes))
            throw std::runtime_error(
                "engine_load_checkpoint: target slot not allocated for '" + base
                + "' (config/checkpoint mismatch?)");

        auto info = ckpt::npy_locate(in, m.data_offset, m.size);
        if (info.data_bytes != nbytes)
            throw std::runtime_error(
                "engine_load_checkpoint: size mismatch for '" + base + "': checkpoint "
                + std::to_string(info.data_bytes) + " vs slot " + std::to_string(nbytes));

        _ckpt_restore_payload(in, info, ptr, nbytes, host_stage, false);
        ++restored;
    }

    backend::device_synchronize();
    engine_pose_refresh();
    return step;
}

int engine_load_appearance_checkpoint(const std::string& input_dir) {
    const EngineState& s = engine();
    const fs::path tarpath = fs::path(input_dir) / "state.tar";
    std::ifstream in(tarpath.string(), std::ios::binary);
    if (!in) throw std::runtime_error("appearance checkpoint: cannot open " + tarpath.string());
    in.seekg(0, std::ios::end);
    const auto archive_end = in.tellg();
    const auto members = ckpt::tar_index(in);
    const ckpt::TarMember* state_member = nullptr;
    for (const auto& m : members) {
        if (m.data_offset > (uint64_t)archive_end ||
            m.size > (uint64_t)archive_end - m.data_offset)
            throw std::runtime_error("appearance checkpoint: truncated archive member");
        if (m.name == "state.json") {
            if (state_member) throw std::runtime_error("appearance checkpoint: duplicate state.json");
            state_member = &m;
        }
    }
    if (!state_member) throw std::runtime_error("appearance checkpoint: missing state.json");
    const JsonValue saved = json_parse(ckpt::tar_read_member(in, *state_member));
    const JsonValue active = json_parse(_build_state_json(engine(), 0, false));
    const auto* version = saved.find("format_version");
    if (!version || version->as_int(-1) != 1)
        throw std::runtime_error("appearance checkpoint: unsupported format_version");
    auto match_field = [](const JsonValue& a, const JsonValue& b, const char* key) {
        const auto* x = a.find(key);
        const auto* y = b.find(key);
        if (!x || !y || x->type != y->type ||
            (x->type == JsonValue::Type::Number && x->num != y->num) ||
            (x->type == JsonValue::Type::String && x->str != y->str))
            throw std::runtime_error(std::string("appearance checkpoint: metadata mismatch: ") + key);
    };
    if ((s.bilagrid_rgb.enabled && s.bilagrid_rgb.value_bits != 32) ||
        (s.bilagrid_normal.enabled && s.bilagrid_normal.value_bits != 32))
        for (const char* key : {"quant_codec", "quant_block_size", "quant_eps"})
            match_field(saved, active, key);
    std::vector<std::string> expected;
    if (s.color_space.splat_enabled) expected.emplace_back("color_space.splat_matrix");
    auto grid = [&](const char* key, const auto& bg, const char* prefix, bool rgb) {
        const auto* a = saved.find(key);
        const auto* b = active.find(key);
        if (!a || !b) throw std::runtime_error("appearance checkpoint: missing grid metadata");
        match_field(*a, *b, "enabled");
        if (!bg.enabled) return;
        for (const char* f : {"L", "H", "W", "value_bits"}) match_field(*a, *b, f);
        if (rgb) for (const char* f : {"type", "C"}) match_field(*a, *b, f);
        if (bg.value_bits == 32) expected.emplace_back(std::string(prefix) + ".grids");
        else {
            expected.emplace_back(std::string(prefix) + ".grids_q.q");
            expected.emplace_back(std::string(prefix) + ".grids_q.qb");
        }
    };
    grid("bilagrid_rgb", s.bilagrid_rgb, "eng.bg.rgb", true);
    grid("bilagrid_normal", s.bilagrid_normal, "eng.bg.normal", false);
    const auto* depth = saved.find("bilagrid_depth");
    const auto* depth_enabled = depth ? depth->find("enabled") : nullptr;
    if (!depth_enabled || depth_enabled->as_int(-1) != 0 || s.bilagrid_depth.enabled)
        throw std::runtime_error("appearance checkpoint: depth appearance is outside this API");
    const auto* pp = saved.find("ppisp");
    const auto* current_pp = active.find("ppisp");
    if (!pp || !current_pp) throw std::runtime_error("appearance checkpoint: missing PPISP metadata");
    match_field(*pp, *current_pp, "enabled");
    if (s.ppisp.enabled) {
        match_field(*pp, *current_pp, "param_type");
        match_field(*pp, *current_pp, "num_params");
        expected.emplace_back("eng.ppisp.params");
    }

    struct Payload {
        void* ptr;
        size_t nbytes;
        ckpt::NpyInfo info;
    };
    std::vector<Payload> payloads;
    const auto allocated = DevicePool::global().saved(SaveClass::Always);
    std::vector<bool> found(expected.size(), false);
    for (const auto& m : members) {
        if (m.name == "state.json") continue;
        if (m.name.size() < 4 || m.name.compare(m.name.size() - 4, 4, ".npy") != 0)
            throw std::runtime_error("appearance checkpoint: unexpected member " + m.name);
        const std::string base = m.name.substr(0, m.name.size() - 4);
        const auto it = std::find(expected.begin(), expected.end(), base);
        if (it == expected.end())
            throw std::runtime_error("appearance checkpoint: disallowed payload " + base);
        const size_t index = (size_t)(it - expected.begin());
        if (found[index]) throw std::runtime_error("appearance checkpoint: duplicate payload " + base);
        found[index] = true;
        PoolSlot slot;
        uint32_t sub;
        void* ptr = nullptr;
        size_t nbytes = 0;
        if (!parse_saved_name(base, slot, sub) ||
            !DevicePool::global().lookup(slot, sub, ptr, nbytes))
            throw std::runtime_error("appearance checkpoint: target not allocated: " + base);
        const auto target = std::find_if(allocated.begin(), allocated.end(),
            [&](const auto& item) { return item.name == base; });
        if (target == allocated.end())
            throw std::runtime_error("appearance checkpoint: target is not an appearance value");
        const auto dtype = npy_scalar_descr((NpyScalar)target->dtype_tag);
        const std::string expected_header = ckpt::npy_header(dtype.first, nbytes / dtype.second);
        if (m.size != expected_header.size() + nbytes)
            throw std::runtime_error("appearance checkpoint: payload layout mismatch: " + base);
        std::string header(expected_header.size(), '\0');
        in.clear();
        in.seekg((std::streamoff)m.data_offset);
        in.read(header.data(), (std::streamsize)header.size());
        if (!in || header != expected_header)
            throw std::runtime_error("appearance checkpoint: noncanonical flat NPY header: " + base);
        const auto info = ckpt::npy_locate(in, m.data_offset, m.size);
        if (!in || info.descr != dtype.first || info.data_bytes != nbytes ||
            info.data_offset != m.data_offset + expected_header.size())
            throw std::runtime_error("appearance checkpoint: payload layout mismatch: " + base);
        payloads.push_back({ptr, nbytes, info});
    }
    if (payloads.size() != expected.size())
        throw std::runtime_error("appearance checkpoint: missing expected appearance payload");
    backend::device_synchronize();
    std::vector<char> stage;
    for (const auto& p : payloads)
        _ckpt_restore_payload(in, p.info, p.ptr, p.nbytes, stage, true);
    backend::device_synchronize();
    return (int)payloads.size();
}
