# Audio

El cliente usa SDL2_mixer.

## Música de inicio

Para reproducir música apenas se abre el cliente, copiá el track con alguno de estos nombres:

`assets/Audio/Music/startup.ogg`

También acepta `startup.mp3` o `startup.wav`; si hay más de uno, prioriza OGG, luego MP3 y luego WAV.

La música se reproduce en loop y usa `audio.music_volume` de `config/game.toml` como volumen inicial.
El volumen puede modificarse en tiempo de ejecución desde Settings.

## Efectos

Los próximos efectos se pueden agregar en `assets/Audio/SFX/`. `AudioManager::playSound()` ya permite reproducir un archivo desde esa carpeta y respeta `audio.sound_volume`.
## Efectos de selección de personaje

Para reproducir un efecto al usar las flechas de Peinado, Camisa, Pantalón, Sombrero o Accesorio, colocar un archivo WAV válido en:

`assets/Audio/SFX/selector_click.wav`

El volumen se controla con `sound_volume` y con el slider de efectos de sonido de Settings.

