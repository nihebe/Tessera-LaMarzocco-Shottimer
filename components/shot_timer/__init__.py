"""Shot timer: the ESPHome side. The start of the shot and the switch are entities of plugin.yaml;
smart_display.register_plugin() reads the rest from the manifest and translations/ beside this folder."""
import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import smart_display, switch, text_sensor
from esphome.const import CONF_ID

DEPENDENCIES = ["smart_display"]

CONF_START = "start"
CONF_WAKE = "wake"

shot_timer_ns = cg.esphome_ns.namespace("shot_timer")
ShotTimer = shot_timer_ns.class_("ShotTimer", cg.Component)

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(ShotTimer),
        cv.Required(CONF_START): cv.use_id(text_sensor.TextSensor),
        cv.Required(CONF_WAKE): cv.use_id(switch.Switch),
    }
).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await smart_display.register_plugin(var, __file__)
    cg.add(var.set_start(await cg.get_variable(config[CONF_START])))
    cg.add(var.set_wake(await cg.get_variable(config[CONF_WAKE])))
