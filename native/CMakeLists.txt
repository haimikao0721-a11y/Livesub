set(LIVESUB_ROOT ${CMAKE_CURRENT_SOURCE_DIR})
set(LIVESUB_THIRD_PARTY ${LIVESUB_ROOT}/third_party)

add_library(sqlite3 STATIC
  ${LIVESUB_THIRD_PARTY}/sqlite-amalgamation-3500400/sqlite3.c
)
target_include_directories(sqlite3 PUBLIC ${LIVESUB_THIRD_PARTY}/sqlite-amalgamation-3500400)
if(WIN32)
  target_compile_definitions(sqlite3 PRIVATE SQLITE_OS_WIN=1)
endif()

set(LIVESUB_SOURCES
  src/Main.cpp
  src/AppPaths.cpp
  src/SettingsStore.cpp
  src/KeyStore.cpp
  src/CacheStore.cpp
  src/HttpClient.cpp
  src/JsonUtil.cpp
  src/Providers.cpp
  src/OpenModePipeline.cpp
  src/Engine.cpp
  src/LocalServer.cpp
  src/TraceLog.cpp
  src/TuiApp.cpp
  src/AudioCapture.cpp
  src/OverlayWindow.cpp
)

add_executable(LiveSub ${LIVESUB_SOURCES})
target_include_directories(LiveSub PRIVATE
  ${LIVESUB_ROOT}/include
  ${LIVESUB_THIRD_PARTY}
  ${LIVESUB_THIRD_PARTY}/sqlite-amalgamation-3500400
)
target_link_libraries(LiveSub PRIVATE sqlite3)
if(WIN32)
  target_link_libraries(LiveSub PRIVATE ws2_32 winhttp crypt32 ole32 uuid gdi32 user32 dwmapi)
  target_compile_definitions(LiveSub PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN LIVESUB_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
endif()

add_executable(LiveSubTests
  tests/TestMain.cpp
  src/AppPaths.cpp
  src/SettingsStore.cpp
  src/KeyStore.cpp
  src/CacheStore.cpp
  src/JsonUtil.cpp
  src/Engine.cpp
  src/Providers.cpp
  src/OpenModePipeline.cpp
  src/HttpClient.cpp
  src/TraceLog.cpp
)
target_include_directories(LiveSubTests PRIVATE
  ${LIVESUB_ROOT}/include
  ${LIVESUB_THIRD_PARTY}
  ${LIVESUB_THIRD_PARTY}/sqlite-amalgamation-3500400
)
target_link_libraries(LiveSubTests PRIVATE sqlite3)
if(WIN32)
  target_link_libraries(LiveSubTests PRIVATE ws2_32 winhttp crypt32 ole32 uuid)
  target_compile_definitions(LiveSubTests PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN LIVESUB_TEST_MODE=1 LIVESUB_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
endif()
target_compile_definitions(LiveSubTests PRIVATE LIVESUB_TEST_MODE=1 LIVESUB_SOURCE_DIR="${CMAKE_SOURCE_DIR}")

enable_testing()
add_test(NAME LiveSubTests COMMAND LiveSubTests)
