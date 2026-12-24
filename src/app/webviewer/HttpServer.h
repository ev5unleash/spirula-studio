#pragma once

// HttpServer -- minimal dependency-free HTTP/1.0 server for the CLI viewer.
//
// Deliberately tiny: one method per route, serial requests on one background
// thread (the viewer protocol is polling + latest-wins, so serialization is
// part of the contract), Connection: close per request. Handlers run on the
// server thread; anything slow (rendering) hands off and waits.

#include <atomic>
#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <thread>
#include <utility>
#include <vector>

struct HttpRequest {
    std::string method;                          // "GET"
    std::string path;                            // "/render" (percent-decoded)
    std::map<std::string, std::string> query;    // decoded key -> value

    std::string get(const std::string& key, const std::string& def = "") const {
        auto it = query.find(key);
        return it == query.end() ? def : it->second;
    }
    double get_double(const std::string& key, double def) const;
    int    get_int(const std::string& key, int def) const;
    bool   get_bool(const std::string& key, bool def) const;
};

struct HttpResponse {
    int status = 200;
    std::string content_type = "text/plain";
    std::vector<uint8_t> body;

    static HttpResponse text(int status, const std::string& s,
                             const std::string& type = "text/plain") {
        HttpResponse r;
        r.status = status;
        r.content_type = type;
        r.body.assign(s.begin(), s.end());
        return r;
    }
    static HttpResponse json(const std::string& s) {
        return text(200, s, "application/json");
    }
};

class HttpServer {
public:
    using Handler = std::function<HttpResponse(const HttpRequest&)>;

    struct Route {
        Handler handler;
        std::string method;
    };

    // Exact-path routes; unmatched paths get a 404, another method a 405.
    void route(const std::string& path, Handler h, const std::string& method = "GET") {
        _routes[path] = {std::move(h), method};
    }

    // Bind + start the accept loop on a background thread. Throws on bind
    // failure (port in use etc.). A loopback bind answers loopback Hosts only.
    void start(const std::string& host, int port);
    void stop();

    ~HttpServer() { stop(); }

private:
    void serve_loop();
    std::map<std::string, Route> _routes;
    bool _loopback = false;
    std::atomic<bool> _running{false};
    std::thread _thread;
    intptr_t _listen_fd = -1;
};

// 403 unless the request's token= matches; an empty token refuses nothing.
inline HttpServer::Handler token_guard(std::string token, HttpServer::Handler h) {
    return [token = std::move(token), h = std::move(h)](const HttpRequest& r) {
        if (!token.empty() && r.get("token") != token)
            return HttpResponse::text(403, R"({"ok":false,"error":"bad or missing token="})",
                                      "application/json");
        return h(r);
    };
}
