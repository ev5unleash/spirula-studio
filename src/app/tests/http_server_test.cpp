// http_server -- the viewer's HttpServer (app/webviewer/HttpServer.h) with a
// connection open that never sends, as a browser's spare connection does: other
// requests are still served, and stop() returns and closes it. Also which
// Host, Origin and method it answers, and that its port cannot be shared.

#include "app/webviewer/HttpServer.h"
#include "config/TrainConfig.h"

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <future>
#include <stdexcept>
#include <string>
#include <thread>

namespace {

int g_port = 0;

// Exits rather than throws: unwinding past a blocked stop() would hang.
void require(bool ok, const char* what) {
    if (ok) return;
    std::fprintf(stderr, "FAIL: %s\n", what);
    std::fflush(stderr);
    std::_Exit(1);
}

int g_failures = 0;

void expect(bool ok, const char* what) {
    if (ok) return;
    std::fprintf(stderr, "FAIL: %s\n", what);
    g_failures++;
}

#ifdef _WIN32
using Socket = SOCKET;
void close_socket(Socket fd) { closesocket(fd); }
#else
using Socket = int;
void close_socket(Socket fd) { close(fd); }
#endif

Socket dial() {
    Socket fd = socket(AF_INET, SOCK_STREAM, 0);
#ifdef _WIN32
    require(fd != INVALID_SOCKET, "socket() failed");
    const DWORD timeout_ms = 5000;
    require(setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO,
                       reinterpret_cast<const char*>(&timeout_ms), sizeof timeout_ms) == 0,
            "setsockopt() failed");
#else
    require(fd >= 0, "socket() failed");
    const timeval timeout{5, 0};
    require(setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof timeout) == 0,
            "setsockopt() failed");
#endif
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons((uint16_t)g_port);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);
    require(connect(fd, reinterpret_cast<const sockaddr*>(&addr), sizeof addr) == 0,
            "connect() failed");
    return fd;
}

// The reply to a request sent as `first`, then `rest` 200 ms later.
std::string get(const std::string& first, const std::string& rest = "") {
    Socket fd = dial();
    send(fd, first.data(), static_cast<int>(first.size()), 0);
    if (!rest.empty()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        send(fd, rest.data(), static_cast<int>(rest.size()), 0);
    }
    std::string reply;
    char buf[4096];
    for (auto n = recv(fd, buf, sizeof buf, 0); n > 0; n = recv(fd, buf, sizeof buf, 0))
        reply.append(buf, static_cast<size_t>(n));
    close_socket(fd);
    return reply;
}

bool has(const std::string& s, const char* part) { return s.find(part) != std::string::npos; }

// The status code of one request carrying these header lines.
int status(const std::string& request_line, const std::string& headers) {
    const std::string reply = get(request_line + " HTTP/1.1\r\n" + headers + "\r\n");
    expect(!has(reply, "Access-Control-Allow-Origin"), "a reply allows other origins");
    expect(has(reply, "X-Frame-Options: DENY"), "a reply may be framed");
    return reply.size() > 12 ? std::atoi(reply.c_str() + 9) : 0;
}

void start_on_free_port(HttpServer& server, const std::string& host) {
    for (g_port = 47000; g_port < 47100; g_port++) {
        try {
            server.start(host, g_port);
            return;
        } catch (const std::exception&) {
        }
    }
    require(false, "no free port in 47000-47099");
}

bool can_start(const std::string& host) {
    HttpServer second;
    second.route("/ping", [](const HttpRequest&) { return HttpResponse::text(200, ""); });
    try {
        second.start(host, g_port);
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

}  // namespace

int main() {
#ifndef _WIN32
    std::signal(SIGPIPE, SIG_IGN);   // one case sends after the server has closed
#endif
    int toggles = 0;
    auto routes = [&](HttpServer& server) {
        server.route("/ping", [](const HttpRequest& r) {
            return HttpResponse::text(200, "pong " + r.get("n"));
        });
        server.route("/", [](const HttpRequest&) { return HttpResponse::text(200, "page"); });
        server.route("/act", token_guard("secret", [](const HttpRequest&) {
            return HttpResponse::text(200, "acted");
        }));
        server.route("/toggle", [&toggles](const HttpRequest&) {
            toggles++;
            return HttpResponse::text(200, "toggled");
        }, "POST");
    };

    expect(TrainConfig{}.viewer_host == "127.0.0.1", "the default bind is not loopback");
    HttpServer server;
    routes(server);
    start_on_free_port(server, TrainConfig{}.viewer_host);
    const std::string local = "Host: 127.0.0.1\r\n";

    Socket idle = dial();
    require(has(get("GET /ping?n=1 HTTP/1.1\r\n" + local + "\r\n"), "pong 1"),
            "a request behind an idle connection was not served");
    require(has(get("GET /ping?n=2 HTTP/1.1\r\n", local + "\r\n"), "pong 2"),
            "a request head split across two sends was not served");
    expect(status("GET /missing", local) == 404, "an unknown path was not a 404");

    expect(status("GET /ping", "Host: localhost:9999\r\n") == 200, "a forwarded port was refused");
    expect(status("GET /ping", "host: [::1]:7007\r\n") == 200, "[::1] was refused");
    expect(status("GET /ping", "Host: example.com\r\n") == 403, "a foreign Host was served");
    expect(status("GET /ping", "Host: 127.0.0.1.example.com\r\n") == 403,
           "a Host that only starts like loopback was served");
    expect(status("GET /ping", "") == 403, "a request with no Host was served");

    const std::string named = "Host: localhost:7007\r\n";
    expect(status("GET /ping", named + "Origin: http://localhost:7007\r\n") == 200,
           "the page's own Origin was refused");
    expect(status("GET /ping", named + "Origin: http://example.com\r\n") == 403,
           "a foreign Origin was served");
    expect(status("GET /ping", named + "Origin: http://localhost:8000\r\n") == 403,
           "another port's Origin was served");
    expect(status("GET /ping", named + "Origin: null\r\n") == 403, "a null Origin was served");

    expect(status("GET /toggle", local) == 405, "GET on a POST-only route was not a 405");
    expect(toggles == 0, "GET ran a POST-only route");
    expect(status("POST /toggle", local) == 200 && toggles == 1, "POST did not run the route");
    expect(status("POST /toggle", named + "Origin: http://example.com\r\n") == 403 &&
               toggles == 1,
           "a foreign page ran a POST route");

    // A browser can leave Origin off a cross-site GET; Sec-Fetch-Site still says.
    const auto from = [&](const char* site) { return local + "Sec-Fetch-Site: " + site + "\r\n"; };
    expect(status("GET /ping", from("same-origin")) == 200, "the page's own fetch was refused");
    expect(status("GET /ping", from("none")) == 200, "a typed address was refused");
    expect(status("GET /ping", from("cross-site")) == 403, "a cross-site GET was served");
    expect(status("GET /ping", from("same-site")) == 403, "another port's GET was served");
    const std::string dest = "Sec-Fetch-Dest: ";
    expect(status("GET /", from("cross-site") + dest + "document\r\n") == 200,
           "a link to the page was refused");
    expect(status("GET /", from("cross-site") + dest + "iframe\r\n") == 403,
           "another site framed the page");
    expect(status("POST /toggle", from("cross-site")) == 403 &&
               status("POST /", from("cross-site")) == 403 && toggles == 1,
           "a cross-site POST was served");

    expect(status("GET /ping", local + "Origin:\r\n") == 403, "an empty Origin was served");
    expect(status("GET /ping", local + "Host: example.com\r\n") == 403,
           "a repeated Host was served");
    const std::string own = "Origin: http://127.0.0.1\r\n";
    expect(status("GET /ping", local + own + "Origin: http://example.com\r\n") == 403,
           "a repeated Origin was served");
    expect(status("GET /ping", "\r\n" + local) == 403, "a Host after the headers counted");
    expect(status("GET /ping", local + "\r\nOrigin: http://example.com\r\n") == 200,
           "an Origin after the headers counted");

    expect(!can_start("127.0.0.1"), "a second server bound the same port");

    // The terminator follows later: a server without the cap would answer it.
    const std::string huge = "GET /ping?n=3 HTTP/1.1\r\n" + local + "X: " + std::string(70000, 'a');
    expect(!has(get(huge, "\r\n\r\n"), "pong"), "a head past 65536 bytes was answered");

    expect(status("GET /act", local) == 403, "a request with no token was served");
    expect(status("GET /act?token=wrong", local) == 403, "a wrong token was served");
    expect(status("GET /act?token=secret", local) == 200, "the right token was refused");

    auto stopped = std::async(std::launch::async, [&] { server.stop(); });
    require(stopped.wait_for(std::chrono::seconds(2)) == std::future_status::ready,
            "stop() blocked on an idle connection");
    char c;
    require(recv(idle, &c, 1, 0) == 0, "stop() left the idle connection open");
    close_socket(idle);

    HttpServer open;
    routes(open);
    start_on_free_port(open, "0.0.0.0");
    const std::string lan = "Host: box.lan:7007\r\n";
    expect(status("GET /ping", lan) == 200, "an open bind refused another computer's Host");
    expect(status("GET /ping", lan + "Origin: http://box.lan:7007\r\n") == 200,
           "an open bind refused its own page");
    expect(status("GET /ping", lan + "Origin: http://example.com\r\n") == 403,
           "an open bind served a foreign Origin");
    expect(status("GET /ping", "Host:\r\n") == 403, "an open bind served an empty Host");
    expect(!can_start("0.0.0.0"), "a second server bound the same open port");
    open.stop();

    if (g_failures) return 1;
    std::printf("http_server_test: OK\n");
    return 0;
}
