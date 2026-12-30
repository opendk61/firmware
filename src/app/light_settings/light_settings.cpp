#include "light_settings.h"
#include <initializer_list>
#include "device/panel/panel.h"

using namespace device;

const LightSettings::Values &LightSettings::get() const { return values; }

void LightSettings::set(const Values &new_values) {
    for (float value : {new_values.bare, new_values.buttons})
        if (!(value >= 0 && value <= 1)) return;
    values = new_values;
    apply();
}

void LightSettings::apply() const {
    panel::set_dimming(panel::BARE_LED, values.bare);
    panel::set_dimming(panel::BUTTON_LED, values.buttons);
}
