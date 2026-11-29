cmake_minimum_required(VERSION 3.16)
project(3dGame C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

find_package(Threads REQUIRED)

# Target 1: The application itself
add_executable(3dGame
        src/main.c
        src/platform.c
        src/screen.c
        src/map.c
        src/player.c
        src/menu.c
        src/render.c
)

if(MSVC)
    target_compile_options(3dGame PRIVATE /W4 /WX)
else()
    target_compile_options(3dGame PRIVATE
            -Wall
            -Wextra
            -Wpedantic
            -Wshadow
            -Wformat=2
            -Wdouble-promotion
            -Wundef
            -Wnull-dereference
            -Werror
    )
endif()

target_link_libraries(3dGame PRIVATE ${CMAKE_THREAD_LIBS_INIT})

if(UNIX)
    target_compile_definitions(3dGame PRIVATE "_POSIX")
    target_link_libraries(3dGame PRIVATE m)
endif()

# Target 2: Documentation (HTML + automatic PDF generation)
option(AUTO_INSTALL_DOCS_TOOLS "Auto-download Doxygen and LaTeX on Windows if missing" ON)

find_package(Doxygen QUIET OPTIONAL_COMPONENTS dot)

# Auto-download portable Doxygen on Windows if not installed
if(NOT DOXYGEN_FOUND AND WIN32 AND AUTO_INSTALL_DOCS_TOOLS)
    include(FetchContent)
    message(STATUS "Doxygen not found. Downloading portable Doxygen for Windows...")

    FetchContent_Declare(
            doxygen_portable
            URL "https://www.doxygen.nl/files/doxygen-1.18.0.windows.x64.bin.zip"
            URL_HASH SHA256=e84f54cfd49ef06b0b16536056dbec0c496323de28abcce53a4269463de35eaf
    )
    FetchContent_MakeAvailable(doxygen_portable)

    find_program(DOXYGEN_EXECUTABLE
            NAMES doxygen
            PATHS "${doxygen_portable_SOURCE_DIR}" "${doxygen_portable_SOURCE_DIR}/bin"
            NO_DEFAULT_PATH
    )
    find_package(Doxygen OPTIONAL_COMPONENTS dot)
endif()

if(DOXYGEN_FOUND)
    # Output folder and filename for the final PDF
    set(FINAL_PDF_DIR "${CMAKE_CURRENT_SOURCE_DIR}/pdf_docs")
    set(FINAL_PDF_NAME "3dGame_Manual.pdf")

    # General & HTML settings
    set(DOXYGEN_OPTIMIZE_OUTPUT_FOR_C YES)
    set(DOXYGEN_EXTRACT_ALL YES)
    set(DOXYGEN_GENERATE_HTML YES)
    set(DOXYGEN_GENERATE_MAN NO)
    set(DOXYGEN_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/docs")
    set(DOXYGEN_EXCLUDE
            "${CMAKE_CURRENT_SOURCE_DIR}/docs_old"
            "${FINAL_PDF_DIR}"
    )

    # Enable LaTeX for PDF generation (batchmode prevents pdflatex from hanging on errors)
    set(DOXYGEN_GENERATE_LATEX YES)
    set(DOXYGEN_USE_PDFLATEX YES)
    set(DOXYGEN_PDF_HYPERLINKS YES)
    set(DOXYGEN_LATEX_BATCHMODE YES)

    # Multi-page Markdown settings
    set(DOXYGEN_MARKDOWN_SUPPORT YES)
    set(DOXYGEN_TOC_INCLUDE_HEADINGS 3)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/mainpage.md")
        set(DOXYGEN_USE_MDFILE_AS_MAINPAGE "${CMAKE_CURRENT_SOURCE_DIR}/docs/mainpage.md")
    endif()

    # Collect existing input paths (docs_old is intentionally excluded)
    set(DOXYGEN_INPUT_PATHS "${CMAKE_CURRENT_SOURCE_DIR}/src")
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/mainpage.md")
        list(PREPEND DOXYGEN_INPUT_PATHS "${CMAKE_CURRENT_SOURCE_DIR}/docs/mainpage.md")
    endif()
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs")
        list(PREPEND DOXYGEN_INPUT_PATHS "${CMAKE_CURRENT_SOURCE_DIR}/docs")
    endif()

    # Single 'docs' target (excluded from ALL so building 3dGame stays fast)
    doxygen_add_docs(
            docs
            ${DOXYGEN_INPUT_PATHS}
            COMMENT "Generating HTML and LaTeX documentation"
    )

    # Locate or auto-install MiKTeX (pdflatex) on Windows
    set(MIKTEX_SEARCH_PATHS
            "$ENV{LOCALAPPDATA}/Programs/MiKTeX/miktex/bin/x64"
            "C:/Program Files/MiKTeX/miktex/bin/x64"
    )
    find_program(PDFLATEX_EXECUTABLE NAMES pdflatex PATHS ${MIKTEX_SEARCH_PATHS})

    if(NOT PDFLATEX_EXECUTABLE AND WIN32 AND AUTO_INSTALL_DOCS_TOOLS)
        find_program(WINGET_EXECUTABLE winget)
        if(WINGET_EXECUTABLE)
            message(STATUS "pdflatex not found. Installing MiKTeX via winget (this may take a few minutes)...")
            execute_process(
                    COMMAND "${WINGET_EXECUTABLE}" install --id MiKTeX.MiKTeX
                    --accept-package-agreements --accept-source-agreements --silent
                    RESULT_VARIABLE MIKTEX_INSTALL_RESULT
            )
            find_program(PDFLATEX_EXECUTABLE NAMES pdflatex PATHS ${MIKTEX_SEARCH_PATHS})
        endif()
    endif()

    if(PDFLATEX_EXECUTABLE)
        get_filename_component(MIKTEX_BIN_DIR "${PDFLATEX_EXECUTABLE}" DIRECTORY)
        file(TO_NATIVE_PATH "${MIKTEX_BIN_DIR}" MIKTEX_BIN_DIR_NATIVE)

        # Enable automatic on-the-fly LaTeX package installation and refresh filename DB
        find_program(INITEXMF_EXECUTABLE NAMES initexmf PATHS "${MIKTEX_BIN_DIR}" NO_DEFAULT_PATH)
        if(INITEXMF_EXECUTABLE)
            execute_process(
                    COMMAND "${INITEXMF_EXECUTABLE}" --set-config-value [MPM]AutoInstall=1
                    OUTPUT_QUIET ERROR_QUIET
            )
            execute_process(
                    COMMAND "${INITEXMF_EXECUTABLE}" --update-fndb
                    OUTPUT_QUIET ERROR_QUIET
            )
        endif()

        # Automatically compile and copy the PDF right after 'docs' finishes
        if(WIN32)
            add_custom_command(TARGET docs POST_BUILD
                    COMMAND ${CMAKE_COMMAND} -E make_directory "${FINAL_PDF_DIR}"
                    COMMAND ${CMAKE_COMMAND} -E env
                    "PATH=${MIKTEX_BIN_DIR_NATIVE};$ENV{PATH}"
                    "LATEX_COUNT=3"
                    cmd /c make.bat
                    COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${DOXYGEN_OUTPUT_DIRECTORY}/latex/refman.pdf"
                    "${FINAL_PDF_DIR}/${FINAL_PDF_NAME}"
                    WORKING_DIRECTORY "${DOXYGEN_OUTPUT_DIRECTORY}/latex"
                    VERBATIM
                    COMMENT "Compiling PDF and saving to ${FINAL_PDF_DIR}/${FINAL_PDF_NAME}"
            )
        else()
            add_custom_command(TARGET docs POST_BUILD
                    COMMAND ${CMAKE_COMMAND} -E make_directory "${FINAL_PDF_DIR}"
                    COMMAND make
                    COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${DOXYGEN_OUTPUT_DIRECTORY}/latex/refman.pdf"
                    "${FINAL_PDF_DIR}/${FINAL_PDF_NAME}"
                    WORKING_DIRECTORY "${DOXYGEN_OUTPUT_DIRECTORY}/latex"
                    VERBATIM
                    COMMENT "Compiling PDF and saving to ${FINAL_PDF_DIR}/${FINAL_PDF_NAME}"
            )
        endif()
    else()
        message(STATUS "pdflatex not found; 'docs' will generate HTML only.")
    endif()
else()
    message(STATUS "Doxygen not found; 'docs' target will not be available.")
endif()