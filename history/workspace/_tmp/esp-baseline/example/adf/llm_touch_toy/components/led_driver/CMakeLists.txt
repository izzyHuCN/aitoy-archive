set(requires "led_strip")

idf_component_register(SRC_DIRS "."
                    INCLUDE_DIRS "include"
                    REQUIRES ${requires})
