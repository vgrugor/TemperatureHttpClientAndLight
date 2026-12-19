#include "presentation/api/LightApiController.h"

namespace {

constexpr size_t RESPONSE_BUFFER_SIZE = 160;  // longest state is ~130 bytes
constexpr int HTTP_OK = 200;
constexpr int HTTP_BAD_REQUEST = 400;
constexpr int HTTP_INTERNAL_ERROR = 500;
const char* JSON_CONTENT_TYPE = "application/json";

}  // namespace

LightApiController::LightApiController(
    LightManagerService& lightManagerService,
    WsDataTransformer& wsDataTransformer,
    WebSocket& webSocket
) : lightManagerService(lightManagerService),
    wsDataTransformer(wsDataTransformer),
    webSocket(webSocket)
{}

void LightApiController::registerRoutes(AsyncWebServer& server) {
    server.on("/api/state", HTTP_GET, [this](AsyncWebServerRequest* request) {
        this->handleState(request);
    });

    server.on("/api/light", HTTP_POST, [this](AsyncWebServerRequest* request) {
        this->handleLight(request);
    });

    server.on("/api/timer", HTTP_POST, [this](AsyncWebServerRequest* request) {
        this->handleTimer(request);
    });
}

void LightApiController::handleState(AsyncWebServerRequest* request) {
    this->sendState(request);
}

void LightApiController::handleLight(AsyncWebServerRequest* request) {
    LightApiProtocol::LightCommand command;
    LightApiProtocol::Error error = LightApiProtocol::parseLightCommand(
        findParam(request, "zone"),
        findParam(request, "level"),
        command
    );

    if (error != LightApiProtocol::Error::NONE) {
        this->sendError(request, error);

        return;
    }

    this->applyLightCommand(command);
    this->webSocket.notifyClients();
    this->sendState(request);
}

void LightApiController::handleTimer(AsyncWebServerRequest* request) {
    int minutes;
    LightApiProtocol::Error error = LightApiProtocol::parseTimerMinutes(
        findParam(request, "minutes"),
        minutes
    );

    if (error != LightApiProtocol::Error::NONE) {
        this->sendError(request, error);

        return;
    }

    if (minutes == 0) {
        this->lightManagerService.cancelTimer();
    } else {
        this->lightManagerService.changeTimerMinute(minutes);
    }

    this->webSocket.notifyClients();
    this->sendState(request);
}

void LightApiController::applyLightCommand(const LightApiProtocol::LightCommand& command) {
    switch (command.zone) {
        case LightApiProtocol::Zone::ALL:
            this->lightManagerService.changeAllLedMatrixLevel(command.levelPercent);
            break;
        case LightApiProtocol::Zone::FRONT:
            this->lightManagerService.changeFrontLedMatrixLevel(command.levelPercent);
            break;
        case LightApiProtocol::Zone::MIDDLE:
            this->lightManagerService.changeMiddleLedMatrixLevel(command.levelPercent);
            break;
        case LightApiProtocol::Zone::BACK:
            this->lightManagerService.changeBackLedMatrixLevel(command.levelPercent);
            break;
    }
}

void LightApiController::sendState(AsyncWebServerRequest* request) {
    LightApiProtocol::State state = {
        this->wsDataTransformer.getFrontLedMatrixLevel(),
        this->wsDataTransformer.getMiddleLedMatrixLevel(),
        this->wsDataTransformer.getBackLedMatrixLevel(),
        false,
        0,
        this->wsDataTransformer.getTemperature(),
    };
    state.timerActive = this->lightManagerService.getTimerRemainingMs(state.timerRemainingMs);

    char body[RESPONSE_BUFFER_SIZE];
    if (LightApiProtocol::formatState(state, body, sizeof(body)) == 0) {
        request->send(HTTP_INTERNAL_ERROR);

        return;
    }

    request->send(HTTP_OK, JSON_CONTENT_TYPE, body);
}

void LightApiController::sendError(AsyncWebServerRequest* request, LightApiProtocol::Error error) {
    char body[RESPONSE_BUFFER_SIZE];
    LightApiProtocol::formatError(error, body, sizeof(body));

    request->send(HTTP_BAD_REQUEST, JSON_CONTENT_TYPE, body);
}

const char* LightApiController::findParam(AsyncWebServerRequest* request, const char* name) {
    const bool FROM_QUERY = false;
    const bool FROM_FORM_BODY = true;

    for (bool source : {FROM_QUERY, FROM_FORM_BODY}) {
        if (request->hasParam(name, source)) {
            return request->getParam(name, source)->value().c_str();
        }
    }

    return nullptr;
}
