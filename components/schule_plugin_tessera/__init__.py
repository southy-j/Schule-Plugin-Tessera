"""Schule-Plugin-Tessera: the timetable from a Wochenplan JSON sensor.

The plan attribute is a list of lesson objects. A tile attribute keeps texts and
numbers only, so the screen reads the sensor itself through the text sensors in
plugin.yaml. register_plugin() takes the id, version and the screen's texts from
the manifest and translations/ beside this folder.
"""

import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import smart_display, text_sensor
from esphome.const import CONF_ID

DEPENDENCIES = ["smart_display"]

CONF_WEEK = "week"
CONF_PLAN = "plan"
CONF_SCHEDULE = "schedule"

schule_ns = cg.esphome_ns.namespace("schule_plugin_tessera")
SchulePluginTessera = schule_ns.class_("SchulePluginTessera", cg.Component)

CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(SchulePluginTessera),
        cv.Required(CONF_WEEK): cv.use_id(text_sensor.TextSensor),
        cv.Required(CONF_PLAN): cv.use_id(text_sensor.TextSensor),
        cv.Required(CONF_SCHEDULE): cv.entity_id,
    }
).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await smart_display.register_plugin(var, __file__)
    cg.add(var.set_week(await cg.get_variable(config[CONF_WEEK])))
    cg.add(var.set_plan(await cg.get_variable(config[CONF_PLAN])))
    cg.add(var.set_schedule(config[CONF_SCHEDULE]))
