#pragma once

// Viewer -- the web viewer: viewer.html (embedded at build time) over HttpServer.
//
//   GET /, /render, /pick, /buffers, /scene, /progress
//   POST /pause-toggle   returns {"paused": bool}
//
// The render path is RenderWorker.h, shared with the native GUI viewport;
// this file adds the HTTP layer and JPEG encode.

#include "data/DatasetParser.h"
#include "app/webviewer/RenderWorker.h"

#include <memory>
#include <string>

class ViewerServer {
public:
    ViewerServer();
    ~ViewerServer();

    // Uploads the POST-split camera table to the engine's viewer cache
    // (engine_viewer_init: frustum annotation + thumbnail slots; thumbnails
    // fill as training batches flow through), then starts the render worker
    // and HTTP threads. Call after engine_setup_data_manager.
    void start(const std::string& host, int port,
               ViewerRenderConfig cfg, ViewerHooks hooks,
               const PostSplitCameras& post);
    void stop();

private:
    struct Impl;
    std::unique_ptr<Impl> _impl;
};
