target_include_directories(taller_client PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_sources(taller_client
    PRIVATE
    # main
    main.cpp

    # audio (SDL_mixer)
    audio/AmbientMusicSelector.cpp
    audio/AmbientMusicSelector.h
    audio/AudioCatalog.cpp
    audio/AudioCatalog.h
    audio/AudioDevice.cpp
    audio/AudioDevice.h
    audio/AudioManager.cpp
    audio/AudioManager.h
    audio/AudioResourceCache.cpp
    audio/AudioResourceCache.h
    audio/AudioTypes.h

    # network (protocolo e hilos, sin Qt)
    network/ClientProtocol.cpp
    network/ClientProtocol.h
    network/NetworkClient.cpp
    network/NetworkClient.h
    network/ServerMessage.h

    # settings (persistencia)
    settings/AudioPreferences.cpp
    settings/AudioPreferences.h
    settings/ClientSettings.h

    # game (logica pura, sin Qt)
    game/ClientState.cpp
    game/ClientState.h
    game/GameIntents.h
    game/InteractionResolver.h
    game/ItemRules.h
    game/PlayerRules.h
    game/SavedAppearance.h

    # render (SDL puro)
    render/Camera.h
    render/EntityRenderer.cpp
    render/EntityRenderer.h
    render/HudSprite.cpp
    render/HudSprite.h
    render/MapRenderer.cpp
    render/MapRenderer.h
    render/PlayerRenderer.cpp
    render/PlayerRenderer.h
    render/RenderContext.cpp
    render/RenderContext.h
    render/SDL2pp.h
    render/SceneRenderer.cpp
    render/SceneRenderer.h
    render/TextureCache.cpp
    render/TextureCache.h
    render/character/CharacterConfig.h
    render/character/CharacterRenderer.cpp
    render/character/CharacterRenderer.h
    render/sprites/CropSprite.h
    render/sprites/DecorationSprite.h
    render/sprites/DragPayload.h
    render/sprites/HotbarIcon.h
    render/sprites/ItemIcon.h
    render/sprites/ItemSpriteCatalog.h
    render/sprites/OreSprite.h
    render/sprites/SpriteAnchor.h

    # ui/screens (pantallas del QStackedWidget)
    ui/screens/BaseScreen.cpp
    ui/screens/BaseScreen.h
    ui/screens/MainWindow.cpp
    ui/screens/MainWindow.h
    ui/screens/connect/ConnectScreen.cpp
    ui/screens/connect/ConnectScreen.h
    ui/screens/createGame/CharacterCreationScreen.cpp
    ui/screens/createGame/CharacterCreationScreen.h
    ui/screens/game/InGameScreen.cpp
    ui/screens/game/InGameScreen.h
    ui/screens/lobby/LobbyScreen.cpp
    ui/screens/lobby/LobbyScreen.h
    ui/screens/menu/MainMenuScreen.cpp
    ui/screens/menu/MainMenuScreen.h
    ui/screens/resume/ResumeGameScreen.cpp
    ui/screens/resume/ResumeGameScreen.h
    ui/screens/settings/SettingsScreen.cpp
    ui/screens/settings/SettingsScreen.h
    ui/screens/victory/VictoryScreen.cpp
    ui/screens/victory/VictoryScreen.h

    # ui/controllers (coordinacion)
    ui/controllers/GameplayCommandRouter.cpp
    ui/controllers/GameplayCommandRouter.h
    ui/controllers/LobbyResponseHandler.cpp
    ui/controllers/LobbyResponseHandler.h
    ui/controllers/OverlayController.cpp
    ui/controllers/OverlayController.h
    ui/controllers/ServerConnection.cpp
    ui/controllers/ServerConnection.h

    # ui/game (UI de la partida)
    ui/game/GameView.cpp
    ui/game/GameView.h
    ui/game/GameWorldQueries.cpp
    ui/game/GameWorldQueries.h
    ui/game/HotbarWidget.cpp
    ui/game/HotbarWidget.h
    ui/game/overlays/ChatOverlay.cpp
    ui/game/overlays/ChatOverlay.h
    ui/game/overlays/CheatPanel.cpp
    ui/game/overlays/CheatPanel.h
    ui/game/overlays/ChestOverlay.cpp
    ui/game/overlays/ChestOverlay.h
    ui/game/overlays/CommunityOverlay.cpp
    ui/game/overlays/CommunityOverlay.h
    ui/game/overlays/DayCycleOverlays.cpp
    ui/game/overlays/DayCycleOverlays.h
    ui/game/overlays/DeathOverlay.cpp
    ui/game/overlays/DeathOverlay.h
    ui/game/overlays/GameOverlays.h
    ui/game/overlays/GamePopup.cpp
    ui/game/overlays/GamePopup.h
    ui/game/overlays/GiftOverlays.cpp
    ui/game/overlays/GiftOverlays.h
    ui/game/overlays/MapOverlay.cpp
    ui/game/overlays/MapOverlay.h
    ui/game/overlays/MenuOverlay.cpp
    ui/game/overlays/MenuOverlay.h
    ui/game/overlays/MerchantShopOverlay.cpp
    ui/game/overlays/MerchantShopOverlay.h
    ui/game/overlays/OverlayUtils.cpp
    ui/game/overlays/OverlayUtils.h

    # ui/widgets (reutilizables)
    ui/widgets/CycleControl.cpp
    ui/widgets/CycleControl.h
    ui/widgets/GiftToast.h
    ui/widgets/LobbyPopup.cpp
    ui/widgets/LobbyPopup.h
    ui/widgets/ParchmentPanel.cpp
    ui/widgets/ParchmentPanel.h
    ui/widgets/PixelText.cpp
    ui/widgets/PixelText.h
    ui/widgets/SpriteButton.cpp
    ui/widgets/SpriteButton.h
    ui/widgets/SpriteLineEdit.cpp
    ui/widgets/SpriteLineEdit.h
    ui/widgets/SpriteUtils.h
    ui/widgets/StyledControls.cpp
    ui/widgets/StyledControls.h
    ui/widgets/UiTheme.h
    ui/widgets/UiToast.cpp
    ui/widgets/UiToast.h
    ui/widgets/ValueSelectorWidget.cpp
    ui/widgets/ValueSelectorWidget.h
    ui/widgets/WoodPanel.cpp
    ui/widgets/WoodPanel.h

    # Clases Qt del editor que el cliente reutiliza para dibujar el mundo
    # (no van en taller_common: ese target no linkea Qt).
    ${CMAKE_SOURCE_DIR}/editor/view/Tileset.cpp
    ${CMAKE_SOURCE_DIR}/editor/view/TileAtlas.cpp
    ${CMAKE_SOURCE_DIR}/editor/view/SpriteImages.cpp
)
