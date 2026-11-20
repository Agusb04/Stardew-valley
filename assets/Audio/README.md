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

## Catálogo de gameplay preparado

Estos nombres quedan reservados para las acciones de gameplay que el servidor ya implementa o tiene avanzadas. Los archivos WAV pueden incorporarse cuando se conecte la vista jugable y el input del cliente:

- `select_slot.wav`: cambiar el slot activo del inventario.
- `tool_use.wav`: uso genérico de una herramienta.
- `watering_can.wav`: uso específico de la regadera.
- `plant_crop.wav`: plantar un cultivo.
- `harvest_crop.wav`: cosechar un cultivo.
- `attack.wav`: ataque del jugador.
- `collect_animal_product.wav`: recoger un producto animal.
- `gift.wav`: ofrecer/confirmar un regalo.
- `donate.wav`: donar un ítem o dinero al centro comunitario.
- `end_day.wav`: comenzar/cerrar el fin de día.

No se incluyen WAV vacíos ni placeholders: si un archivo todavía no existe, `AudioManager` informa la ruta faltante y el cliente continúa funcionando.

Ejemplo de uso futuro:

```cpp
 audioManager.playSound(SoundEffect::ATTACK);
```

El volumen se controla con `sound_volume` y con el slider de efectos de sonido de Settings.
