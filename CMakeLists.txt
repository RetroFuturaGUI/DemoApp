# >>> Roux: project. Rewritten on every Generate. Change Project.bechaml Instead!!1!
cmake_minimum_required(VERSION 3.16)
project("DemoApp" VERSION 0.1.0)
include("${CMAKE_CURRENT_SOURCE_DIR}/source/generated/Project.cmake")
# <<< Roux

message(STATUS "-- RetroFuturaGUI DemoApp CMake Configuration")
#set(CMAKE_TOOLCHAIN_FILE "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake" CACHE STRING "")
message(STATUS "CMAKE_TOOLCHAIN_FILE: ${CMAKE_TOOLCHAIN_FILE}")

if(NOT DEFINED TARGETPLATFORM)
    if(ANDROID)
        set(TARGETPLATFORM "${ANDROID_ABI}-android" CACHE STRING "Target platform for the build")
    elseif(WIN32)
        set(TARGETPLATFORM "x64-Windows" CACHE STRING "Target platform for the build")
    elseif(NINTENDO_GAMECUBE)
        set(TARGETPLATFORM "ppc-GameCube" CACHE STRING "Target platform for the build")
    else()
        set(TARGETPLATFORM "x64-Linux" CACHE STRING "Target platform for the build")
    endif()
endif()

message(STATUS "-- Target Platform: ${TARGETPLATFORM}")

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Before the targets on purpose: add_compile_options only reaches targets created after it.
# /utf-8 reads sources and writes narrow literals as UTF-8 - and it's what makes std::print hand
# text to the console as Unicode, instead of raw bytes the console decodes with the wrong code page.
if(MSVC)
    add_compile_options(/utf-8)
endif()

# >>> Roux: target. Rewritten on every Generate. The files come from source/code/ and source/generated/
if(ANDROID)
    # Android loads the app as a library: libDemoApp.so, which the APK holds (assets region). A binding's
    # host loads it by the name it has on the desktop: libDemoAppNative.so
    add_library("DemoApp" SHARED ${ROUX_SOURCES})

    if(ROUX_DYNLIB)
        set_target_properties("DemoApp" PROPERTIES OUTPUT_NAME "DemoAppNative")
    endif()
elseif(ROUX_DYNLIB)
    add_library("DemoApp" SHARED ${ROUX_SOURCES})
    set_target_properties("DemoApp" PROPERTIES OUTPUT_NAME "DemoAppNative")
else()
    add_executable("DemoApp" ${ROUX_SOURCES})
    #<!--
    # MSVC only: sets the process codepage to UTF-8 so narrow paths work - see app.manifest.
    # Linux needs nothing; paths there are raw bytes the kernel never transcodes.
    if(MSVC)
        target_sources("DemoApp" PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/app.manifest")
    endif()
    #-->

    # The program's manifest asks Windows for administrator rights. MSVC's linker writes it into the manifest it
    # makes; GCC and Clang get a manifest of their own, as a resource
    if(WIN32 AND ROUX_REQUIRE_ADMINISTRATOR)
        if(MSVC)
            target_link_options("DemoApp" PRIVATE "/MANIFESTUAC:level='requireAdministrator'")
        else()
            enable_language(RC)
            set(ROUX_ADMINISTRATOR_MANIFEST "${CMAKE_CURRENT_BINARY_DIR}/RequireAdministrator.manifest")
            file(GENERATE OUTPUT "${ROUX_ADMINISTRATOR_MANIFEST}" CONTENT
"<?xml version='1.0' encoding='UTF-8' standalone='yes'?>
<assembly xmlns='urn:schemas-microsoft-com:asm.v1' manifestVersion='1.0'>
  <trustInfo xmlns='urn:schemas-microsoft-com:asm.v3'>
    <security>
      <requestedPrivileges>
        <requestedExecutionLevel level='requireAdministrator' uiAccess='false'/>
      </requestedPrivileges>
    </security>
  </trustInfo>
</assembly>
")
            # 1 24: the program's own manifest (resource type RT_MANIFEST)
            file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/RequireAdministrator.rc" CONTENT "1 24 \"${ROUX_ADMINISTRATOR_MANIFEST}\"\n")
            target_sources("DemoApp" PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/RequireAdministrator.rc")
        endif()
    endif()

    # The GameCube starts a .dol, made from the .elf after every link. Dolphin runs either
    if(NINTENDO_GAMECUBE)
        ogc_create_dol("DemoApp")

        # A disc starts with a small program that loads the app. Roux puts both on the .iso after the build (roux disc)
        include("${CMAKE_CURRENT_SOURCE_DIR}/RetroFuturaGUI/cmake/Apploader.cmake")
        rfg_add_apploader("DemoApp")
    endif()
endif()

target_include_directories("DemoApp" PRIVATE ${ROUX_INCLUDE_DIRECTORIES})
target_compile_options("DemoApp" PRIVATE ${ROUX_COMPILE_OPTIONS})
# <<< Roux

string(TOLOWER "${TARGETPLATFORM}" TARGETPLATFORM_LOWER)

if(TARGETPLATFORM_LOWER STREQUAL "x64-linux")
    target_compile_definitions(DemoApp PRIVATE TARGET_PLATFORM_LINUX)
elseif(TARGETPLATFORM_LOWER STREQUAL "x64-windows")
    target_compile_definitions(DemoApp PRIVATE
        TARGET_PLATFORM_WINDOWS
        WIN32 _WIN32 _WIN64
        UNICODE _UNICODE
        $<$<CONFIG:Debug>:_DEBUG>
        $<$<CONFIG:Release>:NDEBUG>
    )
elseif(ANDROID)
    target_compile_definitions(DemoApp PRIVATE TARGET_PLATFORM_ANDROID)
elseif(NINTENDO_GAMECUBE)
    target_compile_definitions(DemoApp PRIVATE TARGET_PLATFORM_GAMECUBE)
else()
    message(WARNING "Unknown TARGETPLATFORM '${TARGETPLATFORM}'. clangd will not get platform-specific defines.")
endif()

# >>> Roux: library. Rewritten on every Generate.
# The same flags reach RetroFuturaGUI and what it builds, which set none of their own
add_compile_options(${ROUX_COMPILE_OPTIONS})
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/RetroFuturaGUI")
target_link_libraries("DemoApp" PRIVATE "RetroFuturaGUI")
# <<< Roux

# >>> Roux: assets. Rewritten on every Generate. The asset folders are listed in Project.bechaml.
# A console's files are built into its program or lie beside it. <AssetPlace> in Project.bechaml decides
if(NINTENDO_GAMECUBE)
    include("${CMAKE_CURRENT_SOURCE_DIR}/RetroFuturaGUI/cmake/EmbedAssets.cmake")
    rfg_embed_assets("DemoApp" ${ROUX_EMBEDDED_ASSETS})

    include("${CMAKE_CURRENT_SOURCE_DIR}/RetroFuturaGUI/cmake/BesideAssets.cmake")
    rfg_place_assets("DemoApp" "com.retrofuturagui.demoapp" "0.1.0" ${ROUX_BESIDE_ASSETS})
else()
    # Copied on every build, after the program, so a changed asset or shader arrives even when the program isn't rebuilt.
    # Next to the program, or on Android into the folder the APK's assets are packed from
    if(ANDROID)
        set(ROUX_ASSETS_FOLDER "${CMAKE_BINARY_DIR}/apk/assets")
    else()
        set(ROUX_ASSETS_FOLDER "$<TARGET_FILE_DIR:DemoApp>")
    endif()

    if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.26)
        set(ROUX_COPY_DIRECTORY copy_directory_if_different)
    else()
        set(ROUX_COPY_DIRECTORY copy_directory)
    endif()

    add_custom_target("DemoAppAssets" ALL
        COMMAND ${CMAKE_COMMAND} -E ${ROUX_COPY_DIRECTORY}
            "${CMAKE_CURRENT_SOURCE_DIR}/RetroFuturaGUI/source/Shaders/ShaderSource"
            "${ROUX_ASSETS_FOLDER}/ShaderSource"
        COMMAND ${CMAKE_COMMAND} -E ${ROUX_COPY_DIRECTORY}
            "${CMAKE_CURRENT_SOURCE_DIR}/RetroFuturaGUI/Resources"
            "${ROUX_ASSETS_FOLDER}/Resources"
        COMMAND ${CMAKE_COMMAND} -E ${ROUX_COPY_DIRECTORY}
            "${CMAKE_CURRENT_SOURCE_DIR}/Resources"
            "${ROUX_ASSETS_FOLDER}/Assets"
        VERBATIM
    )
    add_dependencies("DemoAppAssets" "DemoApp")
endif()

# Android: the library and the assets packed into a signed APK, and a target that installs and starts it
if(ANDROID)
    include("${CMAKE_CURRENT_SOURCE_DIR}/RetroFuturaGUI/cmake/AndroidPackage.cmake")
    set(ROUX_APK_DEPENDS "DemoAppAssets")
    set(ROUX_APK_LIBRARIES "")

    # A binding's host goes in too: CPython and the scripts, or the host's own library built for Android
    if(ROUX_DYNLIB AND LANG)
        include("${CMAKE_CURRENT_SOURCE_DIR}/RetroFuturaGUI/cmake/AndroidHost.cmake")
        rfg_android_host("DemoApp" LANGUAGE "${LANG}" CODE "${CMAKE_CURRENT_SOURCE_DIR}/source/code" ASSETS "${ROUX_ASSETS_FOLDER}" NAME "DemoAppHost")
        list(APPEND ROUX_APK_DEPENDS ${RFG_ANDROID_HOST_TARGET})
        list(APPEND ROUX_APK_LIBRARIES ${RFG_ANDROID_HOST_LIBRARIES})
    endif()

    rfg_add_apk("DemoApp" ASSETS "${ROUX_ASSETS_FOLDER}" DEPENDS ${ROUX_APK_DEPENDS} LIBRARIES ${ROUX_APK_LIBRARIES} IDENTIFIER "com.retrofuturagui.demoapp" LABEL "DemoApp" VERSION "0.1.0")
endif()
# <<< Roux

# The desktop's binding hosts, built after the library. Android packs its host into the APK instead (Roux's assets region)
if(ANDROID)
    # Nothing here
elseif(LANG MATCHES "CSharp")
    add_custom_command(TARGET DemoApp
        COMMAND ${CMAKE_COMMAND} -E copy
        "${CMAKE_CURRENT_SOURCE_DIR}/RetroFuturaGUI/Resources/Bindings/RetroFuturaGuiBinding.cs"
        "${CMAKE_CURRENT_SOURCE_DIR}/source/code/CSharpProject/RetroFuturaGuiBinding.cs"
        COMMENT "Copying binding file"
    )

    add_custom_command(TARGET DemoApp POST_BUILD
        COMMAND dotnet build "${CMAKE_CURRENT_SOURCE_DIR}/source/code/CSharpProject/DemoApp.csproj" --configuration Debug
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/source/code/CSharpProject"
        COMMENT "Building C# project after DLL..."
    )

    add_custom_command(TARGET DemoApp POST_BUILD
        COMMAND ${CMAKE_COMMAND}
                -DSOURCE_DIR="$<TARGET_FILE_DIR:DemoApp>" #where the library and the decoder helper land, with any generator
                -DDEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}/source/code/CSharpProject/bin/${CMAKE_BUILD_TYPE}/net8.0"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/copy_script.cmake"
        COMMENT "Copying build output (including subfolders) to C# directory..."
    )
elseif(
LANG MATCHES "Rust")
        add_custom_command(TARGET DemoApp
        COMMAND ${CMAKE_COMMAND} -E copy
        "${CMAKE_CURRENT_SOURCE_DIR}/RetroFuturaGUI/Resources/Bindings/RetroFuturaGuiBinding.rs"
        "${CMAKE_CURRENT_SOURCE_DIR}/source/code/RustProject/src/RetroFuturaGuiBinding.rs"
        COMMENT "Copying binding file"
    )

    add_custom_command(TARGET DemoApp POST_BUILD
        COMMAND cargo build --manifest-path "${CMAKE_CURRENT_SOURCE_DIR}/source/code/RustProject/Cargo.toml"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/source/code/RustProject"
        COMMENT "Building Rust project after DLL..."
)
elseif(LANG MATCHES "Python")
    add_custom_command(TARGET DemoApp POST_BUILD
        COMMAND ${CMAKE_COMMAND}
                -DSOURCE_DIR="$<TARGET_FILE_DIR:DemoApp>" #where the library and the decoder helper land, with any generator
                -DDEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}/source/code/Python"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/copy_script.cmake"
        COMMENT "Copying build output (including subfolders) to Python directory..."

        COMMAND ${CMAKE_COMMAND} -E copy
        "${CMAKE_CURRENT_SOURCE_DIR}/RetroFuturaGUI/Resources/Bindings/RetroFuturaGuiBinding.py"
        "${CMAKE_CURRENT_SOURCE_DIR}/source/code/Python/RetroFuturaGuiBinding.py"
    )
elseif(LANG MATCHES "Goose")
    # goose compiles GooseProject to C, built into the DemoAppHost program beside the library. Start that to run the app
    include("${CMAKE_CURRENT_SOURCE_DIR}/RetroFuturaGUI/cmake/GooseHost.cmake")
    rfg_goose_host("DemoApp" CODE "${CMAKE_CURRENT_SOURCE_DIR}/source/code" NAME "DemoAppHost")
endif()

# Rumble readback: commented out, so the rumble read is disabled in DemoApp. Its DLL injection can trip antivirus, so the
# module stays out of the shipped app. To bring it back, uncomment this block (and the readback code in ControllerScene and
# its .bechaml panel, then regenerate). Windows only; it builds its helpers beside the app.
# if(WIN32 AND NOT ANDROID)
#     option(DEMOAPP_RUMBLE_READBACK "Build the RumbleReadback module and show it in ControllerScene" ON)
#
#     if(DEMOAPP_RUMBLE_READBACK)
#         add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/RumbleReadback")
#         target_link_libraries("DemoApp" PRIVATE "RumbleReadback")
#         target_compile_definitions("DemoApp" PRIVATE DEMOAPP_RUMBLE_READBACK=1)
#     endif()
# endif()