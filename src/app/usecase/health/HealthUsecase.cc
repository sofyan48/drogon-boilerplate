#include "HealthUsecase.h"
#include <trantor/utils/Date.h>

namespace usecase {

HealthUsecase::HealthUsecase(
    std::shared_ptr<package::Logger> logger,
    std::shared_ptr<config::MessageLoader> msgLoader
) : logger_(logger), msgLoader_(msgLoader) {
}

appctx::Response HealthUsecase::checkHealth() {
    appctx::Response resp{
        .name = "SUCCESS",
        .message = "OK"
    };
    resp.autoLoad();
    return resp;
}

} // namespace usecase
