#pragma once
#include "crow.h"
#include "crow/middlewares/cors.h"
#include "middleware/auth_middleware.h"

using MediFindApp = crow::App<crow::CORSHandler, AuthMiddleware>;
