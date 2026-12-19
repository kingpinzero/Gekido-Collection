cmake_minimum_required(VERSION 3.20)
project(GekidoAdvanceRecomp VERSION 0.0.1 LANGUAGES C CXX)
set(GBARECOMP_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/gbarecomp" CACHE PATH "Shared engine")
include("${GBARECOMP_ROOT}/cmake/GbaGame.cmake")

# Windows exe icon (original Gekido Collection artwork, assets/gekido_advance.ico)
set(GEKIDO_ICON_RC "")
if(WIN32)
    enable_language(RC)
    set(GEKIDO_ICON_RC "${CMAKE_CURRENT_BINARY_DIR}/gekido_icon.rc")
    file(WRITE "${GEKIDO_ICON_RC}" "1 ICON \"${CMAKE_CURRENT_SOURCE_DIR}/assets/gekido_advance.ico\"\n")
endif()

gbarecomp_add_game(GekidoAdvanceRecomp
    CONFIG game.toml DEBUG_PORT 19891 WINDOW_TITLE "Gekido Advance"
    SOURCES src/main.cpp ${GEKIDO_ICON_RC})
