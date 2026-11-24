# Audio

El cliente usa SDL2_mixer.

## Música de inicio

Para reproducir música apenas se abre el cliente, copiá el track con alguno de estos nombres:

`assets/Audio/Music/startup.ogg`

También acepta `startup.mp3` o `startup.wav`; si hay más de uno, prioriza OGG, luego MP3 y luego WAV.

La música se reproduce en loop y usa `audio.music_volume` de `config/game.toml` como volumen inicial.
El volumen puede modificarse en tiempo de ejecución desde Settings.

## Efectos

Los efectos se reproducen mediante `AudioManager` y respetan `audio.sound_volume`.
`SoundEffect` centraliza los nombres esperados para evitar rutas repetidas por el cliente.

El efecto de UI ya existente es:

- `selector_click.wav`: botones, flechas y demás interacciones de interfaz.

## Catálogo de gameplay

Los siguientes nombres son contratos estables del cliente. Cada acción ya conectada llama al `SoundEffect` correspondiente. Para cambiar un sonido, reemplazá el WAV conservando exactamente el nombre del archivo.

- `select_slot.wav`: cambiar el slot activo del inventario.
- `tool_use.wav`: herramienta genérica (pico/pala y otras herramientas sin sonido específico).
- `watering_can.wav`: uso de la regadera.
- `plant_crop.wav`: plantar un cultivo.
- `harvest_crop.wav`: cosechar un cultivo.
- `attack.wav`: ataque del jugador.
- `collect_animal_product.wav`: recoger un producto animal.
- `npc_interact.wav`: interactuar con un NPC.
- `chest_open.wav`: interactuar/abrir un cofre.
- `place_decoration.wav`: colocar una decoración.
- `end_day.wav`: confirmación de inicio del fin de día.

También quedan reservados para las pantallas que todavía no disparan esas acciones:

- `gift.wav`: ofrecer/confirmar un regalo.
- `donate.wav`: donar un ítem o dinero al centro comunitario.

Todos estos WAV se incluyen inicialmente como placeholders silenciosos válidos. Podés reemplazarlos uno por uno sin recompilar ni modificar C++.

Ejemplo interno:

```cpp
audioManager.playSound(SoundEffect::ATTACK);
```

El volumen se controla con `sound_volume` y con el slider de efectos de sonido de Settings.
