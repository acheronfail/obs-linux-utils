cmake_minimum_required(VERSION 3.24)
project(obs-browser-source-retry VERSION 0.1.0 LANGUAGES CXX)

find_package(libobs CONFIG REQUIRED)
if(libobs_VERSION VERSION_LESS 33)
    message(FATAL_ERROR "Browser Source Retry requires OBS Studio 33 or later (found ${libobs_VERSION}).")
endif()
find_package(obs-frontend-api CONFIG REQUIRED)
find_package(Qt6 CONFIG REQUIRED COMPONENTS Network)

add_library(${PROJECT_NAME} MODULE browser-source-retry.cpp)
target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_17)
target_link_libraries(${PROJECT_NAME} PRIVATE OBS::libobs OBS::obs-frontend-api Qt6::Network)
set_target_properties(${PROJECT_NAME} PROPERTIES
    PREFIX ""
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN YES
)

if(APPLE)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        BUNDLE TRUE
        BUNDLE_EXTENSION plugin
        MACOSX_BUNDLE_GUI_IDENTIFIER com.acheronfail.obs-browser-source-retry
        MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
        MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION}
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/Info.plist.in"
        BUILD_WITH_INSTALL_RPATH TRUE
        INSTALL_RPATH "@executable_path/../Frameworks"
    )
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND /usr/bin/codesign --force --sign - "$<TARGET_BUNDLE_DIR:${PROJECT_NAME}>"
        VERBATIM
    )
    install(TARGETS ${PROJECT_NAME} LIBRARY DESTINATION .)
else()
    set_target_properties(${PROJECT_NAME} PROPERTIES SKIP_BUILD_RPATH TRUE)
    install(TARGETS ${PROJECT_NAME}
        LIBRARY DESTINATION ${PROJECT_NAME}
        RUNTIME DESTINATION ${PROJECT_NAME}
    )
endif()
