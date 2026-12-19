#include "presentation/WebServer.h"

WebServer::WebServer(
    WebSocket& webSocket, 
    FileSystem& fileSystem,
    LightApiController& lightApiController
) : server(80), 
    webSocket(webSocket), 
    fileSystem(fileSystem),
    lightApiController(lightApiController)
{}

void WebServer::begin() {
    server.addHandler(webSocket.getWebSocketObject());

    // Before serveStatic so /api/* never falls through to the filesystem.
    lightApiController.registerRoutes(server);

    server.serveStatic("/", LittleFS, "/");

    server.on("/", HTTP_HEAD, [this](AsyncWebServerRequest* request) {
       request->send(200);
    });

    server.on("/", HTTP_GET, [this](AsyncWebServerRequest* request) {
        this->handleRoot(request);
    });

    server.begin();
}

void WebServer::handleRoot(AsyncWebServerRequest* request) {
    request->send(LittleFS, "/index.html", "text/html");
}

void WebServer::handleClient() {}
