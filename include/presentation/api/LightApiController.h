#ifndef PRESENTATION_API_LIGHT_API_CONTROLLER_H
#define PRESENTATION_API_LIGHT_API_CONTROLLER_H

#include <ESPAsyncWebServer.h>

#include "application/LightManagerService.h"
#include "application/WSDataTransformer.h"
#include "infrastructure/web/WebSocket.h"
#include "presentation/api/LightApiProtocol.h"

// HTTP API for other devices (e.g. the HomeVoice assistant):
//   GET  /api/state
//   POST /api/light?zone=all|front|middle|back&level=0..100
//   POST /api/timer?minutes=0..240   (0 cancels)
// Parameters may come in the query string or a form body. See README "Interfaces".
class LightApiController {
    public:
        LightApiController(
            LightManagerService& lightManagerService,
            WsDataTransformer& wsDataTransformer,
            WebSocket& webSocket
        );
        void registerRoutes(AsyncWebServer& server);

    private:
        LightManagerService& lightManagerService;
        WsDataTransformer& wsDataTransformer;
        WebSocket& webSocket;

        void handleState(AsyncWebServerRequest* request);
        void handleLight(AsyncWebServerRequest* request);
        void handleTimer(AsyncWebServerRequest* request);
        void applyLightCommand(const LightApiProtocol::LightCommand& command);
        void sendState(AsyncWebServerRequest* request);
        void sendError(AsyncWebServerRequest* request, LightApiProtocol::Error error);
        static const char* findParam(AsyncWebServerRequest* request, const char* name);
};

#endif  // PRESENTATION_API_LIGHT_API_CONTROLLER_H
