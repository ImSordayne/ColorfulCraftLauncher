add_library(UI STATIC
    mainWindow.cpp
    Sidebar.cpp
    Gauge.cpp
)

target_link_libraries(UI PUBLIC
    Qt6::Core
    Qt6::Widgets
    Qt6::SvgWidgets
    GameManager
)
