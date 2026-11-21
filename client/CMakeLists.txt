target_include_directories(taller_client PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_sources(taller_client
    PRIVATE
    main.cpp
    network/ClientProtocol.cpp
    network/ClientProtocol.h
    network/NetworkClient.cpp
    network/NetworkClient.h
    network/ServerConnection.cpp
    network/ServerConnection.h
    network/ServerMessage.h
    ui/screens/game/InGameScreen.cpp
    ui/screens/game/InGameScreen.h
    ui/screens/game/GameView.h
    ui/screens/game/GameView.cpp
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
    ui/screens/game/MapRenderer.cpp
    ui/screens/game/MapRenderer.h
    ui/screens/joinGame/CharacterCreationScreen.h
    ui/screens/joinGame/CharacterCreationScreen.cpp
    ui/screens/joinGame/CharacterConfig.h
    ui/screens/joinGame/ValueSelectorWidget.h
    ui/screens/joinGame/ValueSelectorWidget.cpp
    ui/screens/game/Camera.h
    ui/screens/game/TextureCache.cpp
    ui/screens/game/TextureCache.h
    ui/screens/game/PlayerRenderer.cpp
    ui/screens/game/PlayerRenderer.h
    ui/screens/game/EntityRenderer.cpp
    ui/screens/game/EntityRenderer.h
    character/CharacterRenderer.h
    character/CharacterRenderer.cpp

    # Clases Qt del editor que el cliente reutiliza para dibujar el mundo (no van en taller_common:
    # el servidor y los tests no usan Qt).
    ${CMAKE_SOURCE_DIR}/editor/view/Tileset.cpp
    ${CMAKE_SOURCE_DIR}/editor/view/TileAtlas.cpp
    ${CMAKE_SOURCE_DIR}/editor/view/SpriteImages.cpp
)
