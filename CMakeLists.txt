cmake_minimum_required(VERSION 3.21)
project(ViceGarageBoats CXX RC)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
  message(FATAL_ERROR "ViceGarageBoats is x64 only (configure with -A x64)")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_definitions(NOMINMAX WIN32_LEAN_AND_MEAN _CRT_SECURE_NO_WARNINGS)
# Static CRT: the game folder can hold its own vcruntime140.dll / msvcp140.dll,
# which a /MD build would pick up instead of the system ones.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

add_library(ViceGarageBoats SHARED
  src/main.cpp src/entry.cpp src/host.cpp
  src/marina.cpp src/dock.cpp src/shop.cpp src/shop.rc src/script_file.cpp src/hoes.cpp src/bring.cpp src/crew.cpp src/haul.cpp src/delivery.cpp src/fuel.cpp src/fuel_rules.cpp src/tables.cpp src/hooks.cpp src/owned.cpp src/gifts.cpp src/listing.cpp src/names.cpp src/icons.cpp src/blips.cpp
  src/pictures.cpp src/pictures.rc src/signs.cpp src/signs.rc src/wrap.cpp src/wrap.rc src/carried.cpp src/paint.cpp src/made.cpp src/moor.cpp src/sky.cpp src/upgrades.cpp src/mods.cpp
  src/boat_rules.cpp src/sale.cpp src/lost_rules.cpp src/lost_boats.cpp src/counted.cpp src/looks.cpp src/find.cpp src/where.cpp src/settings.cpp src/property_rules.cpp
  src/menu.cpp src/family.cpp src/words.cpp src/words_table.cpp src/app.rc)
target_include_directories(ViceGarageBoats PRIVATE
  src
  external/vise/include)
set_target_properties(ViceGarageBoats PROPERTIES SUFFIX ".asi")
target_compile_options(ViceGarageBoats PRIVATE /W4 /utf-8 /bigobj)

# cmake --install build --config Release --prefix dist
install(TARGETS ViceGarageBoats RUNTIME DESTINATION .)
