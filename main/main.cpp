// main/main.cpp
#include "composition_root.hpp"
#include "esp_err.h"

extern "C" void app_main(void)
{
    static CompositionRoot root;
    ESP_ERROR_CHECK(root.init());
    ESP_ERROR_CHECK(root.start());
}
