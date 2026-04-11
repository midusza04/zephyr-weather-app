cmake_minimum_required(VERSION 3.20.0)

list(APPEND ZEPHYR_EXTRA_MODULES
	${CMAKE_CURRENT_SOURCE_DIR}/modules/weather_sensors
)

find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(weather_station)

target_include_directories(app PRIVATE 
	${CMAKE_CURRENT_SOURCE_DIR}/lib/publisher
	${CMAKE_CURRENT_SOURCE_DIR}/lib/offline_buffer
)

target_sources(app PRIVATE 
	src/main.c
	lib/publisher/publisher.c
	lib/offline_buffer/offline_buffer.c
	
)
