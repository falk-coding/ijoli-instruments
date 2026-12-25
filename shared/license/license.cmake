# Kontrollen av licensnycklar (Ed25519, Monocypher 4 – CC0/BSD). Länkas av alla maskiner och deras testprogram.
add_library(ijoli_license STATIC ${CMAKE_CURRENT_LIST_DIR}/monocypher.c)
set_target_properties(ijoli_license PROPERTIES POSITION_INDEPENDENT_CODE ON C_VISIBILITY_PRESET hidden)
