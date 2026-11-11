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
    ui/utils/SpriteLineEdit.h
    ui/utils/SpriteLineEdit.cpp
    ui/screens/joinGame/CharacterCreationScreen.h
    ui/screens/joinGame/CharacterCreationScreen.cpp
    ui/screens/joinGame/CharacterConfig.h
    ui/screens/joinGame/ValueSelectorWidget.h
    ui/screens/joinGame/ValueSelectorWidget.cpp
    character/CharacterRenderer.h
    character/CharacterRenderer.cpp
)
