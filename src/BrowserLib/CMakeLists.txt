# TODO: Figure out how to build BrowserLib

#project(BrowserLib)
#
#add_library(${PROJECT_NAME} SHARED "")
#target_sources(${PROJECT_NAME} PRIVATE
#    Src/BrowserLib.cpp
#    Include/BrowserLib.h
#)
#
#target_compile_definitions(${PROJECT_NAME} PRIVATE -DBROWSERLIB_EXPORTS)
#
#target_include_directories(${PROJECT_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/Include)
#
#add_library(Sexy::BrowserLib ALIAS BrowserLib)

project(BrowserLib)

add_library(${PROJECT_NAME} INTERFACE "")
target_sources(${PROJECT_NAME} PRIVATE
    Include/BrowserLib.h
)

target_include_directories(${PROJECT_NAME} INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/Include)

add_library(Sexy::BrowserLib ALIAS BrowserLib)
