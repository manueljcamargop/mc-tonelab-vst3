<p align="center">
  <img src="assets/don-key-audio-logo.png" alt="Don - Key Audio" width="320" />
</p>

<h1 align="center">MC ToneLab VST3 — By Manuel Camargo</h1>

<p align="center">
  <strong>Plugin VST3 / AU gratuito y de código abierto (GPLv3) para macOS (Universal arm64 + x86_64)</strong><br/>
  Emulador de pedales, preamplificador valvular, cabinas por convolución IR y micrófonos de estudio con <strong>carácter pedagógico</strong>.
</p>

---

## Acerca del proyecto

**MC ToneLab** nace con un doble propósito: ofrecer un rig completo de guitarra eléctrica con sonido profesional y servir como **herramienta pedagógica interactiva**.  
Al pasar el cursor o hacer clic sobre cualquier pedal, amplificador, cabina o micrófono dentro de la interfaz, el panel inferior explica:
1. **Qué hardware clásico está emulando.**
2. **Qué hace técnicamente en la señal de audio (circuito y DSP).**
3. **Consejos prácticos de estudio** para combinar pedales, cabinas y micrófonos.

---

## Cadena de señal y guía pedagógica

```text
Guitarra ──▶ Noise Gate ──▶ Green Screamer (OD) ──▶ Big Fuzz ──▶ Tube Amp ──▶ Analog Chorus ──▶ Tape Echo ──▶ Cabina IR ──▶ Micrófono
```

### 1. Pedales (con fotografía fotorrealista)
| Pedal | Hardware Emulado | ¿Qué hace en tu sonido? |
| :--- | :--- | :--- |
| **Green Screamer** | *Ibanez TS808 Tube Screamer (1979)* | Recorte suave simétrico de diodos con realce en medios (~720 Hz) y corte de subgraves para apretar la respuesta y cortar en la mezcla. |
| **Big Fuzz** | *Electro-Harmonix Big Muff Pi* | Etapas en cascada de saturación de transistores con sustain tipo violín y ecualizador pasivo con recorte de medios (~1 kHz). |
| **Analog Chorus** | *Boss CE-2 Chorus (1979)* | Línea de retardo analógico Bucket-Brigade (BBD) modulada por LFO en estéreo con caída suave de agudos. |
| **Tape Echo** | *Roland RE-201 Space Echo (1974)* | Eco de cinta magnética con saturación cálida, filtro paso-bajos (~3.1 kHz) en la realimentación y modulación *wow/flutter*. |

### 2. Preamplificador Valvular (`Tube Amp`)
- **Clean (US):** Limpio cristalino estilo *Fender Blackface* ideal como plataforma de pedales.
- **Crunch (UK):** Saturación clásica estilo *Marshall Plexi* con armónicos pares e impares.
- **Lead (Hi-Gain):** Doble etapa de ganancia para solos y riffs pesados.

### 3. Cabinas por Convolución IR (`Cabinet IR`)
| Cabina | Hardware Emulado | Carácter Acústico |
| :--- | :--- | :--- |
| **British 4x12 V30** | *Marshall 1960BV 4x12 (Celestion Vintage 30)* | Caja cerrada con pegada en 100 Hz y mordiente agresivo en 2.4 kHz. |
| **American 2x12 Twin** | *Fender Twin Reverb 2x12 (Jensen C12K)* | Trasera abierta (*open-back*), graves redondos, medios suaves y agudos brillantes. |
| **British 2x12 Blue** | *Vox AC30 2x12 (Celestion Alnico Blue)* | Compresión natural de Alnico y brillo tipo campana (*chime*) en 2.9 kHz. |
| **Modern 4x12 G12T** | *Cabina moderna 4x12 (Celestion G12T-75)* | Subgraves profundos, medios recortados y agudos definidos para alta ganancia. |

### 4. Micrófonos y Posicionamiento (`Microphone`)
- **Dynamic 57** (*Shure SM57*): Pico de presencia en ~4.8 kHz y graves controlados.
- **Ribbon 121** (*Royer R-121*): Cinta figura-8 con cuerpo cálido en graves-medios y agudos sedosos.
- **Condenser 414** (*AKG C414*): Respuesta amplia y detallada con aire cristalino.
- **Dynamic 421** (*Sennheiser MD 421*): Cuerpo robusto en 220 Hz y ataque firme en 3.9 kHz.
- **AXIS (Centro ↔ Borde):** Del brillo directo del *dust cap* al tono cálido del borde del cono.
- **DIST (Cerca ↔ Sala):** Del *efecto de proximidad* (refuerzo de graves) al ambiente natural de sala.

---

## Compilación en macOS (Universal Binary `arm64` + `x86_64`)

### Requisitos
- macOS 11.0 o superior
- Xcode Command Line Tools (`xcode-select --install`)
- CMake 3.22+

### Pasos
```bash
git clone https://github.com/manueljcamargop/mc-tonelab-vst3.git
cd mc-tonelab-vst3
cmake -B build -G Xcode -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build build --config Release --parallel
```

Los plugins compilados quedarán en:
- `build/MCToneLab_artefacts/Release/VST3/MC ToneLab.vst3` → copiar a `/Library/Audio/Plug-Ins/VST3/`
- `build/MCToneLab_artefacts/Release/AU/MC ToneLab.component` → copiar a `/Library/Audio/Plug-Ins/Components/`
- `build/MCToneLab_artefacts/Release/Standalone/MC ToneLab.app`

También puedes descargar los binarios compilados automáticamente desde la pestaña **Actions** de este repositorio (workflow `Build macOS VST3 & AU`).

---

## Créditos y Licencia

- **Autor y Diseño:** Manuel Camargo (`By Manuel Camargo`)
- **Identidad Visual:** Don - Key Audio
- **Licencia:** [GNU General Public License v3.0 (GPLv3)](LICENSE) — Software libre y de código abierto.
