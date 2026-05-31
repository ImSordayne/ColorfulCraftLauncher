set(CCL_Src 
    main.cpp
    settings.cpp
)

if(WIN32)
    set(CCL_Src ${CCL_Src} 
        Info.rc
    )
endif()
if(WIN32)
    set(logoSvg $logoSvg$)
elseif(UNIX)
    set(logoSvg ../Resources/Icon/Logo-noBackground.svg)
endif()

add_executable(ColorfulCraftLauncher
    ${CCL_Src} 
)

target_link_libraries(ColorfulCraftLauncher PRIVATE
    Util
    UI
)