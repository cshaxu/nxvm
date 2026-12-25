#include "product/composition.h"
#include "app-mynes/product/version_interface.h"

int main(int argc, char **argv)
{
    app_mynes_product_startup_config config;

    if (!app_mynes_product_config_parse((lib_i32)argc, argv, &config)) return 2;
    return (int)app_mynes_product_composition_run(&config, __DATE__ " " __TIME__);
}
