set(LIVESUB_ROOT ${CMAKE_CURRENT_SOURCE_DIR})
set(LIVESUB_THIRD_PARTY ${LIVESUB_ROOT}/third_party)

add_library(sqlite3 STATIC
  ${LIVESUB_THIRD_PARTY}/sqlite-amalgamation-3500400/sqlite3.c
)
target_include_directories(sqlite3 PUBLIC ${LIVESUB_THIRD_PARTY}/sqlite-amalgamation-3500400)
if(WIN32)
  target_compile_definitions(sqlite3 PRIVATE SQLITE_OS_WIN=1)
endif()

set(LIVESUB_INCLUDE_DIRS
  ${LIVESUB_ROOT}/include
  ${LIVESUB_ROOT}/include/core
  ${LIVESUB_ROOT}/include/engine
  ${LIVESUB_ROOT}/include/providers
  ${LIVESUB_ROOT}/include/openmode
  ${LIVESUB_ROOT}/include/review
  ${LIVESUB_ROOT}/include/server
  ${LIVESUB_ROOT}/include/ui
  ${LIVESUB_THIRD_PARTY}
  ${LIVESUB_THIRD_PARTY}/sqlite-amalgamation-3500400
)

set(LIVESUB_CORE_SOURCES
  src/core/AppPaths.cpp
  src/core/SettingsStore.cpp
  src/core/KeyStore.cpp
  src/core/CacheStore.cpp
  src/core/HttpClient.cpp
  src/core/JsonUtil.cpp
  src/core/LanguageStore.cpp
)

set(LIVESUB_PROVIDER_SOURCES
  src/providers/ProviderHub.cpp
  src/providers/ProviderDemo.cpp
  src/providers/ProviderLocal.cpp
  src/providers/ProviderCloud.cpp
  src/providers/ProviderModels.cpp
)

set(LIVESUB_SOURCES
  src/app/Main.cpp
  ${LIVESUB_CORE_SOURCES}
  ${LIVESUB_PROVIDER_SOURCES}
  src/openmode/OpenModePipeline.cpp
  src/engine/Engine.cpp
  src/server/LocalServer.cpp
  src/review/TraceLog.cpp
  src/ui/TuiApp.cpp
  src/ui/TuiConsole.cpp
  src/ui/GuiWidgets.cpp
  src/ui/GuiApp.cpp
  src/ui/AudioCapture.cpp
  src/ui/OverlayWindow.cpp
)
if(WIN32)
  list(APPEND LIVESUB_SOURCES resources/LiveSub.rc)
endif()

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(LiveSub ${LIVESUB_SOURCES})
target_include_directories(LiveSub PRIVATE ${LIVESUB_INCLUDE_DIRS})
target_link_libraries(LiveSub PRIVATE sqlite3 Qt6::Widgets)
if(WIN32)
  target_link_libraries(LiveSub PRIVATE ws2_32 winhttp crypt32 ole32 uuid gdi32 user32 dwmapi comctl32 shell32)
  target_compile_definitions(LiveSub PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN LIVESUB_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
  add_custom_command(TARGET LiveSub POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CMAKE_CURRENT_SOURCE_DIR}/resources/LiveSub.ico
            $<TARGET_FILE_DIR:LiveSub>/LiveSub.ico
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/resources/providers
            $<TARGET_FILE_DIR:LiveSub>/providers
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/locales
            $<TARGET_FILE_DIR:LiveSub>/locales)
  add_custom_target(LiveSubProviderResources ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/resources/providers
            $<TARGET_FILE_DIR:LiveSub>/providers
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/locales
            $<TARGET_FILE_DIR:LiveSub>/locales
    COMMENT "Copy provider icons and language packs")
  add_dependencies(LiveSubProviderResources LiveSub)
endif()

add_executable(LiveSubTests
  tests/TestMain.cpp
  ${LIVESUB_CORE_SOURCES}
  ${LIVESUB_PROVIDER_SOURCES}
  src/engine/Engine.cpp
  src/openmode/OpenModePipeline.cpp
  src/review/TraceLog.cpp
)
target_include_directories(LiveSubTests PRIVATE ${LIVESUB_INCLUDE_DIRS})
target_link_libraries(LiveSubTests PRIVATE sqlite3)
if(WIN32)
  target_link_libraries(LiveSubTests PRIVATE ws2_32 winhttp crypt32 ole32 uuid)
  target_compile_definitions(LiveSubTests PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN LIVESUB_TEST_MODE=1 LIVESUB_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
endif()
target_compile_definitions(LiveSubTests PRIVATE LIVESUB_TEST_MODE=1 LIVESUB_SOURCE_DIR="${CMAKE_SOURCE_DIR}")

enable_testing()
add_test(NAME LiveSubTests COMMAND LiveSubTests)
