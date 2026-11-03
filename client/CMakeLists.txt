target_include_directories(taller_client PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_sources(taller_client
    PRIVATE
    main.cpp
    ui/screens/MainWindow.cpp
    ui/screens/MainWindow.h
    ui/screens/BaseScreen.cpp
    ui/screens/BaseScreen.h
    ui/screens/menu/MainMenuScreen.cpp
    ui/screens/menu/MainMenuScreen.h
    ui/screens/settings/SettingsScreen.h
    ui/screens/settings/SettingsScreen.cpp
    ui/screens/buttons/SpriteButton.cpp
    ui/screens/buttons/SpriteButton.h
    ui/screens/lobby/LobbyScreen.h
    ui/screens/lobby/LobbyScreen.cpp
    ui/utils/SpriteUtils.h
)
