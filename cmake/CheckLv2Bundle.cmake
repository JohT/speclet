# Fails if the LV2 bundle is missing, incomplete or declares a different plug-in URI.
# Usage: cmake -DBUNDLE=<path to .lv2 folder> -P cmake/CheckLv2Bundle.cmake

# Hosts store the URI in sessions, so it must never change.
set(PLUGIN_URI "https://github.com/JohT/speclet/plugins/Speclet")

foreach(file manifest.ttl dsp.ttl ui.ttl)
    if(NOT EXISTS "${BUNDLE}/${file}")
        message(FATAL_ERROR "LV2 bundle: missing ${BUNDLE}/${file}")
    endif()
endforeach()

file(READ "${BUNDLE}/manifest.ttl" MANIFEST)
string(REPLACE "\r" "" MANIFEST "${MANIFEST}") # Windows line endings

string(FIND "${MANIFEST}" "<${PLUGIN_URI}>\n\ta lv2:Plugin" URI_POSITION)
if(URI_POSITION EQUAL -1)
    message(FATAL_ERROR "LV2 bundle: manifest.ttl doesn't declare the plug-in <${PLUGIN_URI}>")
endif()

# The library name depends on the platform, so take it from the manifest.
if(NOT MANIFEST MATCHES "lv2:binary <([^>]+)>")
    message(FATAL_ERROR "LV2 bundle: manifest.ttl doesn't declare a plug-in library")
endif()
if(NOT EXISTS "${BUNDLE}/${CMAKE_MATCH_1}")
    message(FATAL_ERROR "LV2 bundle: missing library ${BUNDLE}/${CMAKE_MATCH_1}")
endif()

message(STATUS "LV2 bundle is complete: ${BUNDLE}")
